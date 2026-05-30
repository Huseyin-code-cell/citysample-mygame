#include "MyGame/Npc/Combat/CombatNPCCharacter.h"

#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/GASPCharacterMovementComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "GroomComponent.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Crime/CrimeTypes.h"
#include "MyGame/Npc/Combat/CombatNPCController.h"
#include "MyGame/Npc/Combat/CombatNPCRoleProfileDataAsset.h"
#include "MyGame/Npc/Combat/CombatNPCStatusWidget.h"
#include "MyGame/Npc/NPCOutfitComponent.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"
#include "MyGame/Npc/MassGASPCrowdHeadAnimInstance.h"
#include "MyGame/Npc/MassGASPCrowdRetargetAnimInstance.h"
#include "MyGame/Npc/MassGASPNPCCharacter.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "MyGame/Weapon/Components/WeaponFireComponent.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Types/TagTypes.h"
#include "UObject/SoftObjectPath.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace
{
	constexpr TCHAR DefaultCombatStatusWidgetPackagePath[] = TEXT("/Game/GAME/Widget/WBP_CombatNPCStatusIndicator");
	constexpr TCHAR DefaultCombatStatusWidgetGeneratedClassPath[] = TEXT("/Game/GAME/Widget/WBP_CombatNPCStatusIndicator.WBP_CombatNPCStatusIndicator_C");

	UClass* ResolveDefaultCombatStatusWidgetClass()
	{
		static TWeakObjectPtr<UClass> CachedWidgetClass;
		if (CachedWidgetClass.IsValid())
		{
			return CachedWidgetClass.Get();
		}

		if (!FPackageName::DoesPackageExist(DefaultCombatStatusWidgetPackagePath))
		{
			return nullptr;
		}

		const FSoftClassPath WidgetClassPath(DefaultCombatStatusWidgetGeneratedClassPath);
		UClass* LoadedWidgetClass = WidgetClassPath.TryLoadClass<UUserWidget>();
		CachedWidgetClass = LoadedWidgetClass;
		return LoadedWidgetClass;
	}

	bool ShouldCaptureVisualComponent(const UMeshComponent* MeshComponent, const bool bIncludeHiddenComponents)
	{
		return MeshComponent &&
			MeshComponent->GetOwner() &&
			(bIncludeHiddenComponents || MeshComponent->IsVisible());
	}

	FString FormatCombatDeathBool(const bool bValue)
	{
		return bValue ? TEXT("1") : TEXT("0");
	}

	FString FormatCombatSkeletalDebugState(const USkeletalMeshComponent* MeshComponent)
	{
		if (!MeshComponent)
		{
			return TEXT("component=None");
		}

		const UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance();
		return FString(TEXT("component=")) + GetNameSafe(MeshComponent) +
			TEXT(" mesh=") + GetNameSafe(MeshComponent->GetSkeletalMeshAsset()) +
			TEXT(" animClass=") + GetNameSafe(AnimInstance ? AnimInstance->GetClass() : nullptr) +
			TEXT(" animInstance=") + GetNameSafe(AnimInstance) +
			TEXT(" leader=") + GetNameSafe(MeshComponent->LeaderPoseComponent.Get()) +
			TEXT(" visible=") + FormatCombatDeathBool(MeshComponent->IsVisible()) +
			TEXT(" tick=") + FormatCombatDeathBool(MeshComponent->IsComponentTickEnabled()) +
			TEXT(" collision=") + FString::FromInt(static_cast<int32>(MeshComponent->GetCollisionEnabled())) +
			TEXT(" simPhysics=") + FormatCombatDeathBool(MeshComponent->IsSimulatingPhysics()) +
			TEXT(" updateRateOpt=") + FormatCombatDeathBool(MeshComponent->bEnableUpdateRateOptimizations);
	}

	void AppendPoliceDismountDeathVisualLog(const UObject* WorldContextObject, const FString& Message)
	{
#if !UE_BUILD_SHIPPING
		const FString LogDir = FPaths::ProjectSavedDir() / TEXT("AI");
		IFileManager::Get().MakeDirectory(*LogDir, true);

		const AActor* ContextActor = Cast<AActor>(WorldContextObject);
		const AActor* OwnerActor = ContextActor ? ContextActor : (WorldContextObject ? WorldContextObject->GetTypedOuter<AActor>() : nullptr);
		const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
		const FString Line = FString::Printf(
			TEXT("[%s] worldTime=%.3f actor=%s class=%s %s%s"),
			*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
			World ? World->GetTimeSeconds() : 0.0f,
			*GetNameSafe(OwnerActor),
			OwnerActor ? *GetNameSafe(OwnerActor->GetClass()) : TEXT("None"),
			*Message,
			LINE_TERMINATOR);

		const FString DeathVisualLogFilePath = LogDir / TEXT("PoliceDismountDeathVisual.log");
		FFileHelper::SaveStringToFile(
			Line,
			*DeathVisualLogFilePath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
			&IFileManager::Get(),
			FILEWRITE_Append);
#else
		(void)WorldContextObject;
		(void)Message;
#endif
	}

	void SnapshotMeshMaterials(const UMeshComponent* SourceMeshComponent, TArray<TObjectPtr<UMaterialInterface>>& OutMaterials)
	{
		OutMaterials.Reset();
		if (!SourceMeshComponent)
		{
			return;
		}

		const int32 MaterialCount = SourceMeshComponent->GetNumMaterials();
		OutMaterials.Reserve(MaterialCount);
		for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
		{
			OutMaterials.Add(SourceMeshComponent->GetMaterial(MaterialIndex));
		}
	}

	void ApplySnapshotMaterials(UMeshComponent* TargetMeshComponent, const TArray<TObjectPtr<UMaterialInterface>>& Materials)
	{
		if (!TargetMeshComponent)
		{
			return;
		}

		for (int32 MaterialIndex = 0; MaterialIndex < Materials.Num(); ++MaterialIndex)
		{
			TargetMeshComponent->SetMaterial(MaterialIndex, Materials[MaterialIndex].Get());
		}
	}

	bool IsFaceVisualComponentName(const FName ComponentName)
	{
		const FString ComponentNameString = ComponentName.ToString();
		return ComponentNameString.Contains(TEXT("Head"), ESearchCase::IgnoreCase) ||
			ComponentNameString.Contains(TEXT("Face"), ESearchCase::IgnoreCase);
	}

	FTransform ResolveVisualRelativeTransform(
		const USceneComponent* SourceComponent,
		const FTransform& SourceActorTransform,
		const TSet<FName>& CapturedComponentNames,
		FName& OutAttachParentComponentName)
	{
		OutAttachParentComponentName = NAME_None;
		if (!SourceComponent)
		{
			return FTransform::Identity;
		}

		if (const USceneComponent* AttachParent = SourceComponent->GetAttachParent())
		{
			const FName ParentName = AttachParent->GetFName();
			if (CapturedComponentNames.Contains(ParentName))
			{
				OutAttachParentComponentName = ParentName;
				return SourceComponent->GetRelativeTransform();
			}
		}

		return SourceComponent->GetComponentTransform().GetRelativeTransform(SourceActorTransform);
	}

	AActor* ResolveCombatDamageSourceActor(AController* EventInstigator, AActor* DamageCauser)
	{
		if (IsValid(EventInstigator))
		{
			if (APawn* InstigatorPawn = EventInstigator->GetPawn())
			{
				return InstigatorPawn;
			}
		}

		AActor* CurrentActor = DamageCauser;
		for (int32 Depth = 0; IsValid(CurrentActor) && Depth < 8; ++Depth)
		{
			if (APawn* InstigatorPawn = CurrentActor->GetInstigator())
			{
				return InstigatorPawn;
			}

			if (AActor* OwnerActor = CurrentActor->GetOwner(); IsValid(OwnerActor) && OwnerActor != CurrentActor)
			{
				CurrentActor = OwnerActor;
				continue;
			}

			return CurrentActor;
		}

		return nullptr;
	}

	bool IsPlayerControlledCombatThreatSource(const UObject* WorldContextObject, const AActor* SourceActor)
	{
		if (!IsValid(SourceActor))
		{
			return false;
		}

		if (const APawn* SourcePawn = Cast<APawn>(SourceActor))
		{
			if (SourcePawn->IsPlayerControlled())
			{
				return true;
			}
		}

		if (const AController* SourceController = SourceActor->GetInstigatorController())
		{
			if (SourceController->IsPlayerController())
			{
				return true;
			}
		}

		if (const APawn* InstigatorPawn = SourceActor->GetInstigator())
		{
			if (InstigatorPawn->IsPlayerControlled())
			{
				return true;
			}
		}

		if (const APawn* OwnerPawn = Cast<APawn>(SourceActor->GetOwner()))
		{
			if (OwnerPawn->IsPlayerControlled())
			{
				return true;
			}
		}

		const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0);
		return IsValid(PlayerPawn) &&
			(SourceActor == PlayerPawn ||
			 SourceActor->GetInstigator() == PlayerPawn ||
			 SourceActor->GetOwner() == PlayerPawn);
	}

	bool IsPlayerControlledVehicleCrimeOwner(const AActor* SourceActor)
	{
		const ACitySampleVehicleBase* SourceVehicle = Cast<ACitySampleVehicleBase>(SourceActor);
		return SourceVehicle && SourceVehicle->IsPossessedByPlayer();
	}

	FVector ResolveCombatThreatLocation(const ACombatNPCCharacter& Character, const FDamageEvent& DamageEvent, const AActor* DamageCauser)
	{
		FVector ThreatLocation = Character.GetActorLocation();
		if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
		{
			const FPointDamageEvent* PointDamageEvent = static_cast<const FPointDamageEvent*>(&DamageEvent);
			if (PointDamageEvent)
			{
				ThreatLocation = PointDamageEvent->HitInfo.ImpactPoint;
			}
		}
		else if (DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
		{
			const FRadialDamageEvent* RadialDamageEvent = static_cast<const FRadialDamageEvent*>(&DamageEvent);
			if (RadialDamageEvent)
			{
				ThreatLocation = RadialDamageEvent->Origin;
			}
		}
		else if (IsValid(DamageCauser))
		{
			ThreatLocation = DamageCauser->GetActorLocation();
		}

		return ThreatLocation;
	}

	double GLastCombatPoliceDismountCommandVoiceTimeSeconds = -1000.0;
	double GCombatPoliceDismountCommandVoiceLockedUntilTimeSeconds = -1000.0;
	TWeakObjectPtr<UAudioComponent> GCombatPoliceDismountCommandVoiceAudioComponent;
	TWeakObjectPtr<ACombatNPCCharacter> GCombatPoliceDismountCommandVoiceOwner;
	TWeakObjectPtr<USoundBase> GLastCombatPoliceDismountCommandVoiceSound;

	float CombatPoliceRandomDelay(const float MinSeconds, const float MaxSeconds)
	{
		const float ClampedMin = FMath::Max(0.0f, MinSeconds);
		const float ClampedMax = FMath::Max(ClampedMin, MaxSeconds);
		return FMath::FRandRange(ClampedMin, ClampedMax);
	}

	float CombatPoliceGetGlobalVoiceHoldSeconds(const float CurrentTimeSeconds)
	{
		double BusyUntilSeconds = GCombatPoliceDismountCommandVoiceLockedUntilTimeSeconds;
		if (GCombatPoliceDismountCommandVoiceAudioComponent.IsValid())
		{
			if (GCombatPoliceDismountCommandVoiceAudioComponent->IsPlaying())
			{
				BusyUntilSeconds = FMath::Max(BusyUntilSeconds, static_cast<double>(CurrentTimeSeconds) + 0.25);
			}
			else
			{
				GCombatPoliceDismountCommandVoiceAudioComponent.Reset();
				GCombatPoliceDismountCommandVoiceOwner.Reset();
			}
		}

		return CurrentTimeSeconds < BusyUntilSeconds
			? static_cast<float>(BusyUntilSeconds - CurrentTimeSeconds)
			: 0.0f;
	}

	float CombatPoliceGetSoundDurationOrFallback(USoundBase* Sound, const float FallbackSeconds)
	{
		if (!Sound)
		{
			return FallbackSeconds;
		}

		const float Duration = Sound->GetDuration();
		if (!FMath::IsFinite(Duration) || Duration <= 0.0f || Duration > 60.0f)
		{
			return FallbackSeconds;
		}

		return Duration;
	}

	void AppendCombatPoliceDismountVoiceLog(const FString& Line)
	{
		if (PoliceRuntimeValidationLogging::IsEnabled())
		{
			PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("police_v2_dismount.log"), Line);
			return;
		}

#if !UE_BUILD_SHIPPING
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("police_v2_dismount.log"), Line);
#else
		(void)Line;
#endif
	}
}

ACombatNPCCharacter::ACombatNPCCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AIControllerClass = ACombatNPCController::StaticClass();
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	VisualHandoffRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("VisualHandoffRoot"));
	VisualHandoffRootComponent->SetupAttachment(GetRootComponent());
	OutfitComponent = CreateDefaultSubobject<UNPCOutfitComponent>(TEXT("OutfitComponent"));
	CombatStatusWidgetClass = UCombatNPCStatusWidget::StaticClass();
	if (UClass* DefaultStatusWidgetClass = ResolveDefaultCombatStatusWidgetClass())
	{
		CombatStatusWidgetClass = DefaultStatusWidgetClass;
	}
	CombatStatusWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("CombatStatusWidget"));
	CombatStatusWidgetComponent->SetupAttachment(GetRootComponent());
	CombatStatusWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	CombatStatusWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ApplyCombatStatusWidgetSettings();
	ConfigureDeathHandling(false, false, false);
}

void ACombatNPCCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCombatStatusWidgetSettings();
	RefreshCombatStatusIndicator();
}

void ACombatNPCCharacter::BeginPlay()
{
	Super::BeginPlay();
	bDeathDespawnScheduled = false;
	ConfigureDeathHandling(false, false, false);

	if (bApplyPendingVisualHandoffOnBeginPlay && bHasPendingVisualHandoff)
	{
		ApplyVisualHandoff(PendingVisualHandoffData);
		bHasPendingVisualHandoff = false;
	}

	ApplyCombatAISettingsToController();
	ApplyPendingWeaponDrawnWarning();
	RefreshCombatStatusIndicator();

	if (bDisableInheritedCameraComponents)
	{
		if (CameraBoom)
		{
			CameraBoom->Deactivate();
			CameraBoom->SetComponentTickEnabled(false);
			CameraBoom->bAutoActivate = false;
			CameraBoom->TargetArmLength = 0.0f;
		}

		if (FollowCamera)
		{
			FollowCamera->Deactivate();
			FollowCamera->SetActive(false);
			FollowCamera->SetComponentTickEnabled(false);
			FollowCamera->bAutoActivate = false;
		}
	}

	if (bAutoEquipCombatWeaponOnBeginPlay)
	{
		EquipCombatWeapon();
	}

	ApplyPendingWeaponDrawnWarning();
}

void ACombatNPCCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	ApplyCombatAISettingsToController();
	ApplyPendingWeaponDrawnWarning();
	RefreshCombatStatusIndicator();
}

void ACombatNPCCharacter::StartPoliceDismountCommandVoiceLines(
	AActor* VoiceTarget,
	const TArray<TSoftObjectPtr<USoundBase>>& VoiceLineSounds,
	const bool bEnabled,
	const float InitialMinDelaySeconds,
	const float InitialMaxDelaySeconds,
	const float RepeatMinDelaySeconds,
	const float RepeatMaxDelaySeconds,
	const float GlobalMinGapSeconds,
	const float MaxAudibleDistance,
	const float VolumeMultiplier,
	const float PitchMultiplier,
	const float CurrentTimeSeconds)
{
	StopPoliceDismountCommandVoiceLine(TEXT("Restart"));

	const float ResolvedTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : CurrentTimeSeconds;
	PoliceDismountCommandVoiceLineSounds = VoiceLineSounds;
	PoliceDismountCommandVoiceTarget = VoiceTarget;
	PoliceDismountCommandInitialMinDelaySeconds = FMath::Max(0.0f, InitialMinDelaySeconds);
	PoliceDismountCommandInitialMaxDelaySeconds = FMath::Max(PoliceDismountCommandInitialMinDelaySeconds, InitialMaxDelaySeconds);
	PoliceDismountCommandRepeatMinDelaySeconds = FMath::Max(0.0f, RepeatMinDelaySeconds);
	PoliceDismountCommandRepeatMaxDelaySeconds = FMath::Max(PoliceDismountCommandRepeatMinDelaySeconds, RepeatMaxDelaySeconds);
	PoliceDismountCommandGlobalMinGapSeconds = FMath::Max(0.0f, GlobalMinGapSeconds);
	PoliceDismountCommandMaxAudibleDistance = FMath::Max(0.0f, MaxAudibleDistance);
	PoliceDismountCommandVolumeMultiplier = FMath::Max(0.0f, VolumeMultiplier);
	PoliceDismountCommandPitchMultiplier = FMath::Max(0.01f, PitchMultiplier);
	bPoliceDismountCommandVoiceLinesEnabled = bEnabled && PoliceDismountCommandVoiceLineSounds.Num() > 0 && !IsDead();

	if (!bPoliceDismountCommandVoiceLinesEnabled)
	{
		NextPoliceDismountCommandVoiceLineTimeSeconds = -1.0f;
		AppendCombatPoliceDismountVoiceLog(FString::Printf(
			TEXT("VOICE_COMMAND_ARM_SKIP time=%.3f officer=%s target=%s enabled=%d dead=%d soundCount=%d owner=Officer"),
			ResolvedTimeSeconds,
			*GetNameSafe(this),
			*GetNameSafe(VoiceTarget),
			bEnabled ? 1 : 0,
			IsDead() ? 1 : 0,
			PoliceDismountCommandVoiceLineSounds.Num()));
		return;
	}

	ScheduleNextPoliceDismountCommandVoiceLine(ResolvedTimeSeconds, true);
	AppendCombatPoliceDismountVoiceLog(FString::Printf(
		TEXT("VOICE_COMMAND_ARM time=%.3f officer=%s target=%s soundCount=%d next=%.3f owner=Officer"),
		ResolvedTimeSeconds,
		*GetNameSafe(this),
		*GetNameSafe(VoiceTarget),
		PoliceDismountCommandVoiceLineSounds.Num(),
		NextPoliceDismountCommandVoiceLineTimeSeconds));
}

void ACombatNPCCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsDead())
	{
		HandleCombatDeathState();
		return;
	}
	bCombatDeathCleanupApplied = false;

	UpdatePoliceDismountCommandVoiceLines(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);

	if (bPassivePoliceCleanupLocomotionActive && !HasCombatTarget())
	{
		ApplyPassivePoliceCleanupLocomotion(DeltaSeconds);
	}

	UpdateCombatFacing(DeltaSeconds);
}

void ACombatNPCCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	StopCombatFire();
	StopPoliceDismountCommandVoiceLine(TEXT("EndPlay"));

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SemiAutoFireReleaseTimerHandle);
		World->GetTimerManager().ClearTimer(DeathDespawnTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

float ACombatNPCCharacter::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	const bool bWasDeadBeforeDamage = IsDead();
	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (AppliedDamage <= 0.0f)
	{
		return AppliedDamage;
	}

	const FVector ThreatLocation = ResolveCombatThreatLocation(*this, DamageEvent, DamageCauser);
	AActor* ResolvedThreatActor = ResolveCombatDamageSourceActor(EventInstigator, DamageCauser);

	if (!bWasDeadBeforeDamage &&
		IsLawEnforcement() &&
		IsValid(ResolvedThreatActor) &&
		ResolvedThreatActor != this &&
		IsPlayerControlledCombatThreatSource(this, ResolvedThreatActor) &&
		!IsPlayerControlledVehicleCrimeOwner(ResolvedThreatActor))
	{
		if (UWorld* World = GetWorld())
		{
			if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
			{
				const bool bFatalCrime = IsDead();
				FCrimeEvent CrimeEvent;
				CrimeEvent.Type = bFatalCrime ? ECrimeEventType::PoliceKilled : ECrimeEventType::PoliceHit;
				CrimeEvent.InstigatorActor = ResolvedThreatActor;
				CrimeEvent.VictimActor = this;
				CrimeEvent.Location = ThreatLocation;
				CrimeEvent.Severity = bFatalCrime ? 18.0f : 12.0f;
				CrimeEvent.TimeSeconds = World->GetTimeSeconds();
				CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);
			}
		}
	}

	if (IsDead())
	{
		AppendPoliceDismountDeathVisualLog(
			this,
			FString::Printf(
				TEXT("DAMAGE_FATAL damage=%.2f applied=%.2f wasDeadBefore=%s instigator=%s causer=%s law=%s visualApplied=%s outfitApplied=%s driverMesh={%s}"),
				DamageAmount,
				AppliedDamage,
				bWasDeadBeforeDamage ? TEXT("1") : TEXT("0"),
				*GetNameSafe(EventInstigator),
				*GetNameSafe(DamageCauser),
				IsLawEnforcement() ? TEXT("1") : TEXT("0"),
				bVisualHandoffApplied ? TEXT("1") : TEXT("0"),
				(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0"),
				*FormatCombatSkeletalDebugState(GetMesh())));
		HandleCombatDeathState();
		ScheduleDeathDespawn();
		return AppliedDamage;
	}

	if (ACombatNPCController* CombatController = Cast<ACombatNPCController>(GetController()))
	{
		CombatController->AuthorizeCombatFire(ResolvedThreatActor, ThreatLocation, TEXT("DamageTaken"));
		CombatController->RequestForcedLightCoverFromDamage(ThreatLocation, DamageCauser);
	}

	return AppliedDamage;
}

void ACombatNPCCharacter::UpdatePoliceDismountCommandVoiceLines(const float CurrentTimeSeconds)
{
	if (!bPoliceDismountCommandVoiceLinesEnabled)
	{
		return;
	}

	AActor* VoiceTarget = PoliceDismountCommandVoiceTarget.Get();
	if (!VoiceTarget)
	{
		VoiceTarget = GetCombatTarget();
		if (VoiceTarget)
		{
			PoliceDismountCommandVoiceTarget = VoiceTarget;
		}
	}

	if (IsDead())
	{
		StopPoliceDismountCommandVoiceLine(TEXT("OfficerDead"));
		return;
	}

	if (PoliceDismountCommandVoiceLineSounds.Num() == 0)
	{
		StopPoliceDismountCommandVoiceLine(TEXT("NoSounds"));
		return;
	}

	if (PoliceDismountCommandVoiceLineAudioComponent.IsValid())
	{
		if (PoliceDismountCommandVoiceLineAudioComponent->IsPlaying())
		{
			return;
		}
		PoliceDismountCommandVoiceLineAudioComponent.Reset();
	}

	if (!IsPoliceDismountCommandVoiceAudioRelevant())
	{
		return;
	}

	if (NextPoliceDismountCommandVoiceLineTimeSeconds < 0.0f)
	{
		ScheduleNextPoliceDismountCommandVoiceLine(CurrentTimeSeconds, true);
	}

	if (CurrentTimeSeconds < NextPoliceDismountCommandVoiceLineTimeSeconds)
	{
		return;
	}

	const float RemainingGlobalHoldSeconds = FMath::Max(
		CombatPoliceGetGlobalVoiceHoldSeconds(CurrentTimeSeconds),
		PoliceDismountCommandGlobalMinGapSeconds -
			static_cast<float>(CurrentTimeSeconds - GLastCombatPoliceDismountCommandVoiceTimeSeconds));
	if (RemainingGlobalHoldSeconds > 0.0f)
	{
		NextPoliceDismountCommandVoiceLineTimeSeconds =
			CurrentTimeSeconds + RemainingGlobalHoldSeconds + CombatPoliceRandomDelay(0.05f, 0.20f);
		return;
	}

	USoundBase* CommandSound = ResolveRandomPoliceDismountCommandVoiceLine();
	if (!CommandSound)
	{
		AppendCombatPoliceDismountVoiceLog(FString::Printf(
			TEXT("VOICE_COMMAND_SKIP time=%.3f officer=%s target=%s reason=NoSoundResolved soundCount=%d owner=Officer"),
			CurrentTimeSeconds,
			*GetNameSafe(this),
			*GetNameSafe(VoiceTarget),
			PoliceDismountCommandVoiceLineSounds.Num()));
		ScheduleNextPoliceDismountCommandVoiceLine(CurrentTimeSeconds, false);
		return;
	}

	UAudioComponent* VoiceAudioComponent = nullptr;
	if (USceneComponent* AttachComponent = GetRootComponent())
	{
		VoiceAudioComponent = UGameplayStatics::SpawnSoundAttached(
			CommandSound,
			AttachComponent,
			NAME_None,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			true,
			PoliceDismountCommandVolumeMultiplier,
			PoliceDismountCommandPitchMultiplier,
			0.0f,
			nullptr,
			nullptr,
			true);
	}
	else
	{
		VoiceAudioComponent = UGameplayStatics::SpawnSoundAtLocation(
			this,
			CommandSound,
			GetActorLocation(),
			FRotator::ZeroRotator,
			PoliceDismountCommandVolumeMultiplier,
			PoliceDismountCommandPitchMultiplier,
			0.0f,
			nullptr,
			nullptr,
			true);
	}

	if (!VoiceAudioComponent)
	{
		AppendCombatPoliceDismountVoiceLog(FString::Printf(
			TEXT("VOICE_COMMAND_SKIP time=%.3f officer=%s target=%s reason=SpawnAudioFailed sound=%s owner=Officer"),
			CurrentTimeSeconds,
			*GetNameSafe(this),
			*GetNameSafe(VoiceTarget),
			*GetNameSafe(CommandSound)));
		ScheduleNextPoliceDismountCommandVoiceLine(CurrentTimeSeconds, false);
		return;
	}

	const float SoundDurationSeconds = CombatPoliceGetSoundDurationOrFallback(CommandSound, 2.5f);
	const float GlobalLockedUntilSeconds =
		CurrentTimeSeconds + SoundDurationSeconds + FMath::Max(0.0f, PoliceDismountCommandGlobalMinGapSeconds);
	PoliceDismountCommandVoiceLineAudioComponent = VoiceAudioComponent;
	GLastCombatPoliceDismountCommandVoiceTimeSeconds = CurrentTimeSeconds;
	GCombatPoliceDismountCommandVoiceLockedUntilTimeSeconds = GlobalLockedUntilSeconds;
	GCombatPoliceDismountCommandVoiceAudioComponent = VoiceAudioComponent;
	GCombatPoliceDismountCommandVoiceOwner = this;
	GLastCombatPoliceDismountCommandVoiceSound = CommandSound;
	ScheduleNextPoliceDismountCommandVoiceLine(GlobalLockedUntilSeconds, false);

	AppendCombatPoliceDismountVoiceLog(FString::Printf(
		TEXT("VOICE_COMMAND_PLAY time=%.3f officer=%s target=%s sound=%s duration=%.2f attached=%d owner=Officer globalUntil=%.3f next=%.3f"),
		CurrentTimeSeconds,
		*GetNameSafe(this),
		*GetNameSafe(VoiceTarget),
		*GetNameSafe(CommandSound),
		SoundDurationSeconds,
		GetRootComponent() ? 1 : 0,
		GlobalLockedUntilSeconds,
		NextPoliceDismountCommandVoiceLineTimeSeconds));
}

void ACombatNPCCharacter::ScheduleNextPoliceDismountCommandVoiceLine(const float CurrentTimeSeconds, const bool bInitial)
{
	const float MinDelay = bInitial ? PoliceDismountCommandInitialMinDelaySeconds : PoliceDismountCommandRepeatMinDelaySeconds;
	const float MaxDelay = bInitial ? PoliceDismountCommandInitialMaxDelaySeconds : PoliceDismountCommandRepeatMaxDelaySeconds;
	NextPoliceDismountCommandVoiceLineTimeSeconds = CurrentTimeSeconds + CombatPoliceRandomDelay(MinDelay, MaxDelay);
}

void ACombatNPCCharacter::StopPoliceDismountCommandVoice(const FName Reason)
{
	StopPoliceDismountCommandVoiceLine(Reason);
}

void ACombatNPCCharacter::StopPoliceDismountCommandVoiceLine(const FName Reason)
{
	UAudioComponent* const StoppedVoiceAudioComponent = PoliceDismountCommandVoiceLineAudioComponent.Get();
	const bool bStoppedGlobalVoice =
		StoppedVoiceAudioComponent &&
		GCombatPoliceDismountCommandVoiceAudioComponent.Get() == StoppedVoiceAudioComponent &&
		StoppedVoiceAudioComponent->IsPlaying();
	const bool bHadActiveState =
		bPoliceDismountCommandVoiceLinesEnabled ||
		NextPoliceDismountCommandVoiceLineTimeSeconds >= 0.0f ||
		PoliceDismountCommandVoiceLineAudioComponent.IsValid();

	if (PoliceDismountCommandVoiceLineAudioComponent.IsValid())
	{
		PoliceDismountCommandVoiceLineAudioComponent->Stop();
	}
	PoliceDismountCommandVoiceLineAudioComponent.Reset();
	if (GCombatPoliceDismountCommandVoiceOwner.Get() == this ||
		(StoppedVoiceAudioComponent && GCombatPoliceDismountCommandVoiceAudioComponent.Get() == StoppedVoiceAudioComponent))
	{
		GCombatPoliceDismountCommandVoiceAudioComponent.Reset();
		GCombatPoliceDismountCommandVoiceOwner.Reset();
		if (bStoppedGlobalVoice)
		{
			const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			GCombatPoliceDismountCommandVoiceLockedUntilTimeSeconds = FMath::Max(
				GCombatPoliceDismountCommandVoiceLockedUntilTimeSeconds,
				static_cast<double>(CurrentTimeSeconds + FMath::Max(0.0f, PoliceDismountCommandGlobalMinGapSeconds)));
		}
	}
	PoliceDismountCommandVoiceTarget.Reset();
	PoliceDismountCommandVoiceLineSounds.Reset();
	bPoliceDismountCommandVoiceLinesEnabled = false;
	NextPoliceDismountCommandVoiceLineTimeSeconds = -1.0f;

	if (bHadActiveState)
	{
		AppendCombatPoliceDismountVoiceLog(FString::Printf(
			TEXT("VOICE_COMMAND_STOP time=%.3f officer=%s reason=%s owner=Officer"),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
			*GetNameSafe(this),
			*Reason.ToString()));
	}
}

USoundBase* ACombatNPCCharacter::ResolveRandomPoliceDismountCommandVoiceLine() const
{
	if (PoliceDismountCommandVoiceLineSounds.Num() == 0)
	{
		return nullptr;
	}

	const int32 StartIndex = FMath::RandRange(0, PoliceDismountCommandVoiceLineSounds.Num() - 1);
	USoundBase* FirstLoadedSound = nullptr;
	for (int32 Offset = 0; Offset < PoliceDismountCommandVoiceLineSounds.Num(); ++Offset)
	{
		const int32 SoundIndex = (StartIndex + Offset) % PoliceDismountCommandVoiceLineSounds.Num();
		const TSoftObjectPtr<USoundBase>& SoundAsset = PoliceDismountCommandVoiceLineSounds[SoundIndex];
		if (SoundAsset.IsNull())
		{
			continue;
		}

		if (USoundBase* LoadedSound = SoundAsset.LoadSynchronous())
		{
			if (!FirstLoadedSound)
			{
				FirstLoadedSound = LoadedSound;
			}

			if (PoliceDismountCommandVoiceLineSounds.Num() <= 1 ||
				LoadedSound != GLastCombatPoliceDismountCommandVoiceSound.Get())
			{
				return LoadedSound;
			}
		}
	}

	return FirstLoadedSound;
}

bool ACombatNPCCharacter::IsPoliceDismountCommandVoiceAudioRelevant() const
{
	if (PoliceDismountCommandMaxAudibleDistance <= 0.0f)
	{
		return true;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return true;
	}

	return FVector::DistSquared(GetActorLocation(), PlayerPawn->GetActorLocation()) <=
		FMath::Square(PoliceDismountCommandMaxAudibleDistance);
}

void ACombatNPCCharacter::ScheduleDeathDespawn()
{
	if (bDeathDespawnScheduled)
	{
		return;
	}

	bDeathDespawnScheduled = true;
	DetachFromControllerPendingDestroy();
	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_DESPAWN_SCHEDULE delay=%.2f controllerAfterDetach=%s visualApplied=%s outfitApplied=%s"),
			DeathDespawnDelaySeconds,
			*GetNameSafe(GetController()),
			bVisualHandoffApplied ? TEXT("1") : TEXT("0"),
			(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0")));

	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	World->GetTimerManager().ClearTimer(DeathDespawnTimerHandle);
	if (DeathDespawnDelaySeconds <= 0.0f)
	{
		HandleDeathDespawn();
		return;
	}

	World->GetTimerManager().SetTimer(
		DeathDespawnTimerHandle,
		this,
		&ThisClass::HandleDeathDespawn,
		DeathDespawnDelaySeconds,
		false);
}

void ACombatNPCCharacter::HandleDeathDespawn()
{
	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_DESPAWN_NOW visualApplied=%s outfitApplied=%s driverMesh={%s}"),
			bVisualHandoffApplied ? TEXT("1") : TEXT("0"),
			(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0"),
			*FormatCombatSkeletalDebugState(GetMesh())));
	Destroy();
}

void ACombatNPCCharacter::RetireMassSourceAfterCombatReplacementEnded()
{
	AMassGASPNPCCharacter* SourceMassActor = VisualHandoffSourceMassActor.Get();
	if (IsValid(SourceMassActor))
	{
		SourceMassActor->RetireSourceAfterCombatReplacementEnded();
	}

	VisualHandoffSourceMassActor = nullptr;
}

void ACombatNPCCharacter::SetCombatTarget(AActor* NewTarget)
{
	if (IsDead())
	{
		NewTarget = nullptr;
	}

	if (CombatTargetActor.Get() == NewTarget)
	{
		if (IsValid(NewTarget))
		{
			EquipCombatWeapon();
			SetWeaponAimIntentActive(true);
		}
		return;
	}

	CombatTargetActor = NewTarget;
	bCombatDeathCleanupApplied = false;

	if (IsValid(NewTarget))
	{
		bPassivePoliceCleanupLocomotionActive = false;
		SetRotationMode(RotationTags::Aim);
		SetDesiredGait(GaitTags::Run);
		ApplyCombatFacingMovementLock(true);
		EquipCombatWeapon();
		SetWeaponAimIntentActive(true);
	}
	else
	{
		SetWeaponAimIntentActive(false);
		SetRotationMode(RotationTags::OrientToMovement);
		ApplyCombatFacingMovementLock(false);
		SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
		StopCombatFire();
	}
}

void ACombatNPCCharacter::ClearCombatTarget()
{
	SetCombatTarget(nullptr);
}

AActor* ACombatNPCCharacter::GetCombatTarget() const
{
	return CombatTargetActor.Get();
}

bool ACombatNPCCharacter::HasCombatTarget() const
{
	return !IsDead() && CombatTargetActor.IsValid();
}

bool ACombatNPCCharacter::EquipCombatWeapon()
{
	if (IsDead())
	{
		return false;
	}

	if (!WeaponInventoryComponent || !WeaponStateComponent)
	{
		return false;
	}

	const EWeaponState ResolvedCombatWeaponState = GetResolvedCombatWeaponState();

	if (!SelectWeaponSlotForCombat())
	{
		return false;
	}

	if (WeaponStateComponent->GetCurrentWeaponState() != ResolvedCombatWeaponState)
	{
		WeaponStateComponent->RequestWeaponState(ResolvedCombatWeaponState);
	}

	const bool bEquipped =
		WeaponInventoryComponent->GetActiveWeaponState() == ResolvedCombatWeaponState ||
		WeaponStateComponent->GetCurrentWeaponState() == ResolvedCombatWeaponState;
	if (bEquipped)
	{
		RefreshWeaponOverlayAndPresentationState();
	}
	return bEquipped;
}

bool ACombatNPCCharacter::StartCombatFire()
{
	if (IsDead())
	{
		return false;
	}

	if (!WeaponFireComponent || !EquipCombatWeapon())
	{
		return false;
	}

	SetWeaponAimIntentActive(true);

	if (WeaponFireComponent->IsReloading())
	{
		return false;
	}

	if (WeaponInventoryComponent && WeaponInventoryComponent->GetActiveMagazineAmmo() <= 0)
	{
		TryReloadCombatWeapon();
		return false;
	}

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(SemiAutoFireReleaseTimerHandle);
	}

	WeaponFireComponent->SetForceAutomaticFireInput(IsCombatWeaponAutomatic());
	WeaponFireComponent->StartFireInput();

	if (!IsCombatWeaponAutomatic() && World)
	{
		World->GetTimerManager().SetTimer(
			SemiAutoFireReleaseTimerHandle,
			this,
			&ThisClass::ReleaseSemiAutoCombatFire,
			FMath::Max(0.0f, SemiAutoFireReleaseDelay),
			false);
	}

	return true;
}

void ACombatNPCCharacter::StopCombatFire()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SemiAutoFireReleaseTimerHandle);
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StopFireInput();
	}

}

void ACombatNPCCharacter::EnterPassivePoliceCleanupPresentation(const FName Reason)
{
	(void)Reason;
	StopCombatFire();
	ClearCombatTarget();
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	SetWeaponAimIntentActive(false);
	SetRotationMode(RotationTags::OrientToMovement);
	SetDesiredGait(GaitTags::Walk);
	SetGait(GaitTags::Walk);
	ApplyCombatFacingMovementLock(false);
}

void ACombatNPCCharacter::UpdatePassivePoliceCleanupLocomotion(
	const FVector MoveTarget,
	const bool bHasMoveTarget,
	const float DeltaSeconds)
{
	bPassivePoliceCleanupLocomotionActive = true;
	bPassivePoliceCleanupHasMoveTarget = bHasMoveTarget;
	PassivePoliceCleanupLocomotionTarget = MoveTarget;
	if (const UWorld* World = GetWorld())
	{
		PassivePoliceCleanupLocomotionLastUpdateTime = World->GetTimeSeconds();
	}

	ApplyPassivePoliceCleanupLocomotion(DeltaSeconds);
}

void ACombatNPCCharacter::ApplyPassivePoliceCleanupLocomotion(const float DeltaSeconds)
{
	UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement();
	FVector Velocity2D = CharacterMovementComponent ? CharacterMovementComponent->Velocity : GetVelocity();
	Velocity2D.Z = 0.0f;

	if (const UWorld* World = GetWorld())
	{
		if (World->TimeSince(PassivePoliceCleanupLocomotionLastUpdateTime) > 0.35f)
		{
			bPassivePoliceCleanupLocomotionActive = false;
			return;
		}
	}

	FVector DesiredDirection = Velocity2D.GetSafeNormal();
	if (DesiredDirection.IsNearlyZero() && bPassivePoliceCleanupHasMoveTarget)
	{
		DesiredDirection = PassivePoliceCleanupLocomotionTarget - GetActorLocation();
		DesiredDirection.Z = 0.0f;
		DesiredDirection.Normalize();
	}

	const bool bHasMeaningfulVelocity = Velocity2D.SizeSquared() > FMath::Square(8.0f);
	const bool bHasPendingMove =
		bPassivePoliceCleanupHasMoveTarget &&
		FVector::DistSquared2D(GetActorLocation(), PassivePoliceCleanupLocomotionTarget) > FMath::Square(80.0f);

	if (!bHasMeaningfulVelocity && !bHasPendingMove)
	{
		SetReplicatedAcceleration(FVector::ZeroVector);
		SetMovementState(MovementStateTags::Idle);
		return;
	}

	SetRotationMode(RotationTags::OrientToMovement);
	SetDesiredGait(GaitTags::Walk);
	SetGait(GaitTags::Walk);
	ApplyCombatFacingMovementLock(false);
	SetMovementState(MovementStateTags::Moving);

	if (!DesiredDirection.IsNearlyZero())
	{
		const float SyntheticAccelerationMagnitude = CharacterMovementComponent
			? FMath::Max(300.0f, CharacterMovementComponent->GetMaxAcceleration())
			: 600.0f;
		SetReplicatedAcceleration(DesiredDirection * SyntheticAccelerationMagnitude);

		const FRotator DesiredRotation(0.0f, DesiredDirection.Rotation().Yaw, 0.0f);
		const FRotator NewRotation = FMath::RInterpConstantTo(
			GetActorRotation(),
			DesiredRotation,
			FMath::Max(DeltaSeconds, 0.0f),
			540.0f);
		SetActorRotation(NewRotation);
	}
}

void ACombatNPCCharacter::BeginWeaponDrawnWarning(
	AActor* WarningTarget,
	const float StandDownSeconds,
	const bool bReturnToMassOnStandDown)
{
	if (!IsValid(WarningTarget) || IsDead())
	{
		bPendingWeaponDrawnWarning = false;
		PendingWarningTargetActor = nullptr;
		return;
	}

	PendingWarningTargetActor = WarningTarget;
	PendingWarningStandDownSeconds = FMath::Max(0.0f, StandDownSeconds);
	bPendingWeaponDrawnWarning = true;
	bPendingWarningReturnToMass = bReturnToMassOnStandDown;
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Ready);
	ApplyPendingWeaponDrawnWarning();
}

bool ACombatNPCCharacter::AuthorizeCombatFire(AActor* NewTarget, FVector ThreatLocation, FName Reason)
{
	if (ACombatNPCController* CombatController = Cast<ACombatNPCController>(GetController()))
	{
		const bool bAuthorized = CombatController->AuthorizeCombatFire(NewTarget, ThreatLocation, Reason);
		if (bAuthorized)
		{
			SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hostile);
		}
		return bAuthorized;
	}

	return false;
}

bool ACombatNPCCharacter::RequestWarningStandDown(FName Reason)
{
	if (ACombatNPCController* CombatController = Cast<ACombatNPCController>(GetController()))
	{
		return CombatController->RequestWarningStandDown(Reason);
	}

	return false;
}

bool ACombatNPCCharacter::ReturnToMassAfterWarningStandDown()
{
	return ReturnToMassAfterCombatDisengage();
}

bool ACombatNPCCharacter::CanReturnToMassAfterCombat() const
{
	return bReturnToMassAfterCombat && !IsDead() && IsValid(VisualHandoffSourceMassActor.Get());
}

bool ACombatNPCCharacter::ShouldEndMassCombatAfterDisengage() const
{
	return bReturnToMassAfterCombat && bVisualHandoffApplied && !IsDead();
}

bool ACombatNPCCharacter::FindMassReturnLocation(FVector& OutReturnLocation) const
{
	OutReturnLocation = FVector::ZeroVector;

	const AMassGASPNPCCharacter* SourceMassActor = VisualHandoffSourceMassActor.Get();
	return CanReturnToMassAfterCombat() &&
		IsValid(SourceMassActor) &&
		SourceMassActor->FindCombatReturnMassLocation(
			GetActorLocation(),
			FMath::Max(100.0f, MassReturnLaneSearchRadius),
			OutReturnLocation);
}

bool ACombatNPCCharacter::ReturnToMassAfterCombatDisengage()
{
	StopCombatFire();
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	ClearCombatTarget();

	AMassGASPNPCCharacter* SourceMassActor = VisualHandoffSourceMassActor.Get();
	const bool bResumedSource =
		IsValid(SourceMassActor) &&
		SourceMassActor->ResumeFromCombatWarningStandDownWithVisualState(GetActorTransform(), PendingVisualHandoffData);
	if (bResumedSource)
	{
		VisualHandoffSourceMassActor = nullptr;
		Destroy();
	}
	return bResumedSource;
}

void ACombatNPCCharacter::DespawnAfterMassReturnFailure()
{
	StopCombatFire();
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	ClearCombatTarget();
	RetireMassSourceAfterCombatReplacementEnded();
	DetachFromControllerPendingDestroy();
	Destroy();
}

void ACombatNPCCharacter::CommitWarningCombatEscalation()
{
	AMassGASPNPCCharacter* SourceMassActor = VisualHandoffSourceMassActor.Get();
	if (!IsValid(SourceMassActor))
	{
		return;
	}

	SourceMassActor->CommitCombatWarningEscalation(this);
}

void ACombatNPCCharacter::SetCombatStatusIndicatorState(const ECombatNPCStatusIndicatorState NewState)
{
	if (CombatStatusIndicatorState == NewState)
	{
		return;
	}

	CombatStatusIndicatorState = NewState;
	RefreshCombatStatusIndicator();
}

bool ACombatNPCCharacter::TryReloadCombatWeapon()
{
	if (!WeaponFireComponent || !WeaponInventoryComponent)
	{
		return false;
	}

	if (!WeaponInventoryComponent->CanReloadActiveWeapon())
	{
		return false;
	}

	WeaponFireComponent->ReloadInput();
	return true;
}

bool ACombatNPCCharacter::IsCombatWeaponAutomatic() const
{
	const UWeaponDefinition* WeaponDefinition = GetCombatWeaponDefinition();
	if (!IsValid(WeaponDefinition))
	{
		return false;
	}

	switch (GetResolvedCombatFireDiscipline())
	{
	case ECombatNPCFireDiscipline::AutomaticBurst:
		return ShouldFireDisciplineOverrideWeaponFireMode() || WeaponDefinition->IsAutomatic();
	case ECombatNPCFireDiscipline::SemiAuto:
	case ECombatNPCFireDiscipline::SingleShot:
		return false;
	case ECombatNPCFireDiscipline::WeaponDefault:
	default:
		return WeaponDefinition->IsAutomatic();
	}
}

ECombatNPCFireDiscipline ACombatNPCCharacter::GetResolvedCombatFireDiscipline() const
{
	return ResolveCombatFireDisciplineFromProfileOrDefault();
}

UWeaponDefinition* ACombatNPCCharacter::GetCombatWeaponDefinition() const
{
	return WeaponInventoryComponent ? WeaponInventoryComponent->GetActiveWeapon() : nullptr;
}

FVector ACombatNPCCharacter::GetCombatAimLocation() const
{
	const AActor* TargetActor = CombatTargetActor.Get();
	if (!IsValid(TargetActor))
	{
		return GetActorLocation();
	}

	if (const APawn* TargetPawn = Cast<APawn>(TargetActor))
	{
		if (const AMyGASPCharacter* MyGASPTarget = Cast<AMyGASPCharacter>(TargetPawn))
		{
			if (MyGASPTarget->IsGameplayRagdolling())
			{
				static const FName SpineBoneName(TEXT("spine_03"));
				static const FName PelvisBoneName(TEXT("pelvis"));
				if (const USkeletalMeshComponent* TargetMesh = MyGASPTarget->GetMesh())
				{
					if (TargetMesh->GetBoneIndex(SpineBoneName) != INDEX_NONE)
					{
						return TargetMesh->GetSocketLocation(SpineBoneName);
					}

					if (TargetMesh->GetBoneIndex(PelvisBoneName) != INDEX_NONE)
					{
						return TargetMesh->GetSocketLocation(PelvisBoneName);
					}

					return TargetMesh->Bounds.Origin;
				}
			}
		}

		return TargetPawn->GetPawnViewLocation();
	}

	return TargetActor->GetActorLocation();
}

FVector ACombatNPCCharacter::GetResolvedCombatFireAimPoint(const FVector& DefaultAimPoint) const
{
	const AActor* TargetActor = CombatTargetActor.Get();
	if (!IsValid(TargetActor))
	{
		return DefaultAimPoint;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn) || TargetActor != PlayerPawn)
	{
		return DefaultAimPoint;
	}

	if (const AMyGASPCharacter* MyGASPTarget = Cast<AMyGASPCharacter>(PlayerPawn))
	{
		if (MyGASPTarget->IsGameplayRagdolling())
		{
			return GetCombatAimLocation();
		}
	}

	const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile();
	const float ResolvedMissShotChance = FMath::Clamp(RoleProfile ? RoleProfile->MissShotChance : MissShotChance, 0.0f, 1.0f);
	if (ResolvedMissShotChance <= 0.0f || FMath::FRand() > ResolvedMissShotChance)
	{
		return DefaultAimPoint;
	}

	const float ResolvedMissLateralOffsetMinCm = FMath::Max(0.0f, RoleProfile ? RoleProfile->MissLateralOffsetMinCm : MissLateralOffsetMinCm);
	const float ResolvedMissLateralOffsetMaxCm = FMath::Max(ResolvedMissLateralOffsetMinCm, RoleProfile ? RoleProfile->MissLateralOffsetMaxCm : MissLateralOffsetMaxCm);
	const float ResolvedMissVerticalOffsetMaxCm = FMath::Max(0.0f, RoleProfile ? RoleProfile->MissVerticalOffsetMaxCm : MissVerticalOffsetMaxCm);

	const FVector AimOrigin = GetActorLocation();
	const FVector ShotDirection = (DefaultAimPoint - AimOrigin).GetSafeNormal();
	if (ShotDirection.IsNearlyZero())
	{
		return DefaultAimPoint;
	}

	FVector RightVector = FVector::CrossProduct(FVector::UpVector, ShotDirection).GetSafeNormal();
	if (RightVector.IsNearlyZero())
	{
		RightVector = GetActorRightVector().GetSafeNormal();
	}

	const float LateralSign = FMath::RandBool() ? 1.0f : -1.0f;
	const float LateralOffsetCm = FMath::FRandRange(ResolvedMissLateralOffsetMinCm, ResolvedMissLateralOffsetMaxCm) * LateralSign;
	const float VerticalOffsetCm = FMath::FRandRange(-ResolvedMissVerticalOffsetMaxCm, ResolvedMissVerticalOffsetMaxCm);

	return DefaultAimPoint + (RightVector * LateralOffsetCm) + (FVector::UpVector * VerticalOffsetCm);
}

void ACombatNPCCharacter::SnapCombatFacingToTarget()
{
	if (!HasCombatTarget())
	{
		return;
	}

	const FVector AimLocation = GetCombatAimLocation();
	const FVector ActorLocation = GetActorLocation();
	const FVector FullToTarget = AimLocation - ActorLocation;
	if (FullToTarget.IsNearlyZero())
	{
		return;
	}

	FVector ToTarget = FullToTarget;
	ToTarget.Z = 0.0f;
	if (ToTarget.IsNearlyZero())
	{
		return;
	}

	const float DesiredYaw = ToTarget.Rotation().Yaw;
	SetActorRotation(FRotator(0.0f, DesiredYaw, 0.0f));

	if (AController* CurrentController = GetController())
	{
		const float TargetPitch = FMath::Clamp(FRotator::NormalizeAxis(FullToTarget.Rotation().Pitch), -89.0f, 89.0f);
		CurrentController->SetControlRotation(FRotator(TargetPitch, DesiredYaw, 0.0f));
	}
}

void ACombatNPCCharacter::ApplyCombatAISettingsToController()
{
	if (ACombatNPCController* CombatController = Cast<ACombatNPCController>(GetController()))
	{
		if (CombatController->GetPawn() != this)
		{
			return;
		}

		const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile();
		FCombatNPCRuntimeSettings RuntimeSettings = {};
		RuntimeSettings.bAutoTargetPlayer = RoleProfile ? RoleProfile->bAutoTargetPlayer : bAutoTargetPlayer;
		RuntimeSettings.FireDiscipline = ResolveCombatFireDisciplineFromProfileOrDefault();
		RuntimeSettings.AttackRange = RoleProfile ? RoleProfile->AttackRange : AttackRange;
		RuntimeSettings.ChaseAcceptanceRadius = RoleProfile ? RoleProfile->ChaseAcceptanceRadius : ChaseAcceptanceRadius;
		RuntimeSettings.LoseTargetDistance = RoleProfile ? RoleProfile->LoseTargetDistance : LoseTargetDistance;
		RuntimeSettings.bChaseVisibleTargetOutsideAttackRange = RoleProfile ? RoleProfile->bChaseVisibleTargetOutsideAttackRange : bChaseVisibleTargetOutsideAttackRange;
		RuntimeSettings.AimDelaySeconds = RoleProfile ? RoleProfile->AimDelaySeconds : AimDelaySeconds;
		RuntimeSettings.SemiAutoShotIntervalSeconds = RoleProfile ? RoleProfile->SemiAutoShotIntervalSeconds : SemiAutoShotIntervalSeconds;
		RuntimeSettings.SemiAutoShotIntervalJitterSeconds = RoleProfile ? RoleProfile->SemiAutoShotIntervalJitterSeconds : SemiAutoShotIntervalJitterSeconds;
		RuntimeSettings.SemiAutoDoubleShotChance = RoleProfile ? RoleProfile->SemiAutoDoubleShotChance : SemiAutoDoubleShotChance;
		RuntimeSettings.SemiAutoDoubleShotDelayMinSeconds = RoleProfile ? RoleProfile->SemiAutoDoubleShotDelayMinSeconds : SemiAutoDoubleShotDelayMinSeconds;
		RuntimeSettings.SemiAutoDoubleShotDelayMaxSeconds = RoleProfile ? RoleProfile->SemiAutoDoubleShotDelayMaxSeconds : SemiAutoDoubleShotDelayMaxSeconds;
		RuntimeSettings.SemiAutoPauseChance = RoleProfile ? RoleProfile->SemiAutoPauseChance : SemiAutoPauseChance;
		RuntimeSettings.SemiAutoPauseExtraDelayMinSeconds = RoleProfile ? RoleProfile->SemiAutoPauseExtraDelayMinSeconds : SemiAutoPauseExtraDelayMinSeconds;
		RuntimeSettings.SemiAutoPauseExtraDelayMaxSeconds = RoleProfile ? RoleProfile->SemiAutoPauseExtraDelayMaxSeconds : SemiAutoPauseExtraDelayMaxSeconds;
		RuntimeSettings.AutomaticFireBurstSeconds = RoleProfile ? RoleProfile->AutomaticFireBurstSeconds : AutomaticFireBurstSeconds;
		RuntimeSettings.AutomaticFireBurstJitterSeconds = RoleProfile ? RoleProfile->AutomaticFireBurstJitterSeconds : AutomaticFireBurstJitterSeconds;
		RuntimeSettings.AutomaticFireCooldownSeconds = RoleProfile ? RoleProfile->AutomaticFireCooldownSeconds : AutomaticFireCooldownSeconds;
		RuntimeSettings.AutomaticFireCooldownJitterSeconds = RoleProfile ? RoleProfile->AutomaticFireCooldownJitterSeconds : AutomaticFireCooldownJitterSeconds;
		RuntimeSettings.MoveRequestIntervalSeconds = RoleProfile ? RoleProfile->MoveRequestIntervalSeconds : MoveRequestIntervalSeconds;
		RuntimeSettings.bInvestigateLostTarget = RoleProfile ? RoleProfile->bInvestigateLostTarget : bInvestigateLostTarget;
		RuntimeSettings.InvestigationDurationSeconds = RoleProfile ? RoleProfile->InvestigationDurationSeconds : InvestigationDurationSeconds;
		RuntimeSettings.InvestigationAcceptanceRadius = RoleProfile ? RoleProfile->InvestigationAcceptanceRadius : InvestigationAcceptanceRadius;
		RuntimeSettings.InvestigationSearchRadius = RoleProfile ? RoleProfile->InvestigationSearchRadius : InvestigationSearchRadius;
		RuntimeSettings.InvestigationMinMoveDistance = RoleProfile ? RoleProfile->InvestigationMinMoveDistance : InvestigationMinMoveDistance;
		RuntimeSettings.InvestigationWaitMinSeconds = RoleProfile ? RoleProfile->InvestigationWaitMinSeconds : InvestigationWaitMinSeconds;
		RuntimeSettings.InvestigationWaitMaxSeconds = RoleProfile ? RoleProfile->InvestigationWaitMaxSeconds : InvestigationWaitMaxSeconds;
		RuntimeSettings.bUseLightCover = RoleProfile ? RoleProfile->bUseLightCover : bUseLightCover;
		RuntimeSettings.LightCoverSearchRadius = RoleProfile ? RoleProfile->LightCoverSearchRadius : LightCoverSearchRadius;
		RuntimeSettings.LightCoverMinMoveDistance = RoleProfile ? RoleProfile->LightCoverMinMoveDistance : LightCoverMinMoveDistance;
		RuntimeSettings.LightCoverExposeDistanceMinCm = RoleProfile ? RoleProfile->LightCoverExposeDistanceMinCm : LightCoverExposeDistanceMinCm;
		RuntimeSettings.LightCoverExposeDistanceMaxCm = RoleProfile ? RoleProfile->LightCoverExposeDistanceMaxCm : LightCoverExposeDistanceMaxCm;
		RuntimeSettings.LightCoverHideDurationMinSeconds = RoleProfile ? RoleProfile->LightCoverHideDurationMinSeconds : LightCoverHideDurationMinSeconds;
		RuntimeSettings.LightCoverHideDurationMaxSeconds = RoleProfile ? RoleProfile->LightCoverHideDurationMaxSeconds : LightCoverHideDurationMaxSeconds;
		RuntimeSettings.LightCoverExposeDurationMinSeconds = RoleProfile ? RoleProfile->LightCoverExposeDurationMinSeconds : LightCoverExposeDurationMinSeconds;
		RuntimeSettings.LightCoverExposeDurationMaxSeconds = RoleProfile ? RoleProfile->LightCoverExposeDurationMaxSeconds : LightCoverExposeDurationMaxSeconds;
		RuntimeSettings.LightCoverReuseCooldownMinSeconds = RoleProfile ? RoleProfile->LightCoverReuseCooldownMinSeconds : LightCoverReuseCooldownMinSeconds;
		RuntimeSettings.LightCoverReuseCooldownMaxSeconds = RoleProfile ? RoleProfile->LightCoverReuseCooldownMaxSeconds : LightCoverReuseCooldownMaxSeconds;
		RuntimeSettings.LightCoverForcedDurationSeconds = RoleProfile ? RoleProfile->LightCoverForcedDurationSeconds : LightCoverForcedDurationSeconds;
		RuntimeSettings.bUseExposedCombatCover = RoleProfile ? RoleProfile->bUseExposedCombatCover : bUseExposedCombatCover;
		RuntimeSettings.ExposedCombatCoverDelayMinSeconds = RoleProfile ? RoleProfile->ExposedCombatCoverDelayMinSeconds : ExposedCombatCoverDelayMinSeconds;
		RuntimeSettings.ExposedCombatCoverDelayMaxSeconds = RoleProfile ? RoleProfile->ExposedCombatCoverDelayMaxSeconds : ExposedCombatCoverDelayMaxSeconds;
		RuntimeSettings.ExposedCombatCoverDurationSeconds = RoleProfile ? RoleProfile->ExposedCombatCoverDurationSeconds : ExposedCombatCoverDurationSeconds;
		RuntimeSettings.bUseProximityRetreat = RoleProfile ? RoleProfile->bUseProximityRetreat : bUseProximityRetreat;
		RuntimeSettings.ProximityRetreatTriggerDistance = RoleProfile ? RoleProfile->ProximityRetreatTriggerDistance : ProximityRetreatTriggerDistance;
		RuntimeSettings.ProximityRetreatMoveDistance = RoleProfile ? RoleProfile->ProximityRetreatMoveDistance : ProximityRetreatMoveDistance;
		RuntimeSettings.ProximityRetreatCooldownSeconds = RoleProfile ? RoleProfile->ProximityRetreatCooldownSeconds : ProximityRetreatCooldownSeconds;
		RuntimeSettings.bProximityRetreatFireWhileMoving = RoleProfile ? RoleProfile->bProximityRetreatFireWhileMoving : bProximityRetreatFireWhileMoving;
		RuntimeSettings.bUseCombatReposition = RoleProfile ? RoleProfile->bUseCombatReposition : bUseCombatReposition;
		RuntimeSettings.CombatRepositionRadius = RoleProfile ? RoleProfile->CombatRepositionRadius : CombatRepositionRadius;
		RuntimeSettings.CombatRepositionMinMoveDistance = RoleProfile ? RoleProfile->CombatRepositionMinMoveDistance : CombatRepositionMinMoveDistance;
		RuntimeSettings.CombatRepositionDelayMinSeconds = RoleProfile ? RoleProfile->CombatRepositionDelayMinSeconds : CombatRepositionDelayMinSeconds;
		RuntimeSettings.CombatRepositionDelayMaxSeconds = RoleProfile ? RoleProfile->CombatRepositionDelayMaxSeconds : CombatRepositionDelayMaxSeconds;
		RuntimeSettings.CombatRepositionPreferredDistanceMin = RoleProfile ? RoleProfile->CombatRepositionPreferredDistanceMin : CombatRepositionPreferredDistanceMin;
		RuntimeSettings.CombatRepositionPreferredDistanceMax = RoleProfile ? RoleProfile->CombatRepositionPreferredDistanceMax : CombatRepositionPreferredDistanceMax;
		RuntimeSettings.CombatRepositionCooldownMinSeconds = RoleProfile ? RoleProfile->CombatRepositionCooldownMinSeconds : CombatRepositionCooldownMinSeconds;
		RuntimeSettings.CombatRepositionCooldownMaxSeconds = RoleProfile ? RoleProfile->CombatRepositionCooldownMaxSeconds : CombatRepositionCooldownMaxSeconds;
		RuntimeSettings.bCombatRepositionCanAdvance = RoleProfile ? RoleProfile->bCombatRepositionCanAdvance : bCombatRepositionCanAdvance;
		RuntimeSettings.bCombatRepositionFireWhileMoving = RoleProfile ? RoleProfile->bCombatRepositionFireWhileMoving : bCombatRepositionFireWhileMoving;
		RuntimeSettings.bUseCombatRepositionGroupSpacing = RoleProfile ? RoleProfile->bUseCombatRepositionGroupSpacing : bUseCombatRepositionGroupSpacing;
		RuntimeSettings.CombatRepositionGroupRadius = RoleProfile ? RoleProfile->CombatRepositionGroupRadius : CombatRepositionGroupRadius;
		RuntimeSettings.CombatRepositionMaxSimultaneousGroupMovers = RoleProfile ? RoleProfile->CombatRepositionMaxSimultaneousGroupMovers : CombatRepositionMaxSimultaneousGroupMovers;
		RuntimeSettings.CombatRepositionGroupRetryMinSeconds = RoleProfile ? RoleProfile->CombatRepositionGroupRetryMinSeconds : CombatRepositionGroupRetryMinSeconds;
		RuntimeSettings.CombatRepositionGroupRetryMaxSeconds = RoleProfile ? RoleProfile->CombatRepositionGroupRetryMaxSeconds : CombatRepositionGroupRetryMaxSeconds;
		RuntimeSettings.bUseCombatRepositionSectorBias = RoleProfile ? RoleProfile->bUseCombatRepositionSectorBias : bUseCombatRepositionSectorBias;
		RuntimeSettings.CombatRepositionFlankAngleMinDegrees = RoleProfile ? RoleProfile->CombatRepositionFlankAngleMinDegrees : CombatRepositionFlankAngleMinDegrees;
		RuntimeSettings.CombatRepositionFlankAngleMaxDegrees = RoleProfile ? RoleProfile->CombatRepositionFlankAngleMaxDegrees : CombatRepositionFlankAngleMaxDegrees;
		RuntimeSettings.CombatRepositionForwardPressureChance = RoleProfile ? RoleProfile->CombatRepositionForwardPressureChance : CombatRepositionForwardPressureChance;
		RuntimeSettings.CombatRepositionSectorCrowdingAngleDegrees = RoleProfile ? RoleProfile->CombatRepositionSectorCrowdingAngleDegrees : CombatRepositionSectorCrowdingAngleDegrees;
		RuntimeSettings.CombatRepositionSectorCrowdingPenalty = RoleProfile ? RoleProfile->CombatRepositionSectorCrowdingPenalty : CombatRepositionSectorCrowdingPenalty;
		RuntimeSettings.bUseSuppressionSupport = RoleProfile ? RoleProfile->bUseSuppressionSupport : bUseSuppressionSupport;
		RuntimeSettings.SuppressionSupportRadius = RoleProfile ? RoleProfile->SuppressionSupportRadius : SuppressionSupportRadius;
		RuntimeSettings.SuppressionMaxSupporters = RoleProfile ? RoleProfile->SuppressionMaxSupporters : SuppressionMaxSupporters;
		RuntimeSettings.SuppressionDurationSeconds = RoleProfile ? RoleProfile->SuppressionDurationSeconds : SuppressionDurationSeconds;
		RuntimeSettings.SuppressionSemiAutoIntervalMultiplier = RoleProfile ? RoleProfile->SuppressionSemiAutoIntervalMultiplier : SuppressionSemiAutoIntervalMultiplier;
		RuntimeSettings.SuppressionAutomaticBurstMultiplier = RoleProfile ? RoleProfile->SuppressionAutomaticBurstMultiplier : SuppressionAutomaticBurstMultiplier;
		RuntimeSettings.SuppressionAutomaticCooldownMultiplier = RoleProfile ? RoleProfile->SuppressionAutomaticCooldownMultiplier : SuppressionAutomaticCooldownMultiplier;
		RuntimeSettings.bUseFriendlyFireDiscipline = RoleProfile ? RoleProfile->bUseFriendlyFireDiscipline : bUseFriendlyFireDiscipline;
		RuntimeSettings.FriendlyFireTraceRadius = RoleProfile ? RoleProfile->FriendlyFireTraceRadius : FriendlyFireTraceRadius;
		RuntimeSettings.FriendlyFireBlockedHoldSeconds = RoleProfile ? RoleProfile->FriendlyFireBlockedHoldSeconds : FriendlyFireBlockedHoldSeconds;
		RuntimeSettings.FriendlyFireAdjustmentCooldownSeconds = RoleProfile ? RoleProfile->FriendlyFireAdjustmentCooldownSeconds : FriendlyFireAdjustmentCooldownSeconds;
		RuntimeSettings.FriendlyFireAdjustmentDistance = RoleProfile ? RoleProfile->FriendlyFireAdjustmentDistance : FriendlyFireAdjustmentDistance;
		RuntimeSettings.FriendlyFireRiskToleranceChance = RoleProfile ? RoleProfile->FriendlyFireRiskToleranceChance : FriendlyFireRiskToleranceChance;
		RuntimeSettings.FriendlyFireCloseRangeRiskToleranceChance = RoleProfile ? RoleProfile->FriendlyFireCloseRangeRiskToleranceChance : FriendlyFireCloseRangeRiskToleranceChance;
		RuntimeSettings.bUseFriendlyFireCloseRangePressure = RoleProfile ? RoleProfile->bUseFriendlyFireCloseRangePressure : bUseFriendlyFireCloseRangePressure;
		RuntimeSettings.FriendlyFireCloseRangePressureDistance = RoleProfile ? RoleProfile->FriendlyFireCloseRangePressureDistance : FriendlyFireCloseRangePressureDistance;
		RuntimeSettings.FriendlyFireCloseRangeTraceRadius = RoleProfile ? RoleProfile->FriendlyFireCloseRangeTraceRadius : FriendlyFireCloseRangeTraceRadius;
		RuntimeSettings.bUseThreatMemoryPressure = RoleProfile ? RoleProfile->bUseThreatMemoryPressure : bUseThreatMemoryPressure;
		RuntimeSettings.ThreatMemoryPressureDurationSeconds = RoleProfile ? RoleProfile->ThreatMemoryPressureDurationSeconds : ThreatMemoryPressureDurationSeconds;
		RuntimeSettings.ThreatMemoryPressureStartDelaySeconds = RoleProfile ? RoleProfile->ThreatMemoryPressureStartDelaySeconds : ThreatMemoryPressureStartDelaySeconds;
		RuntimeSettings.ThreatMemoryPressureMoveDelaySeconds = RoleProfile ? RoleProfile->ThreatMemoryPressureMoveDelaySeconds : ThreatMemoryPressureMoveDelaySeconds;
		RuntimeSettings.ThreatMemoryPressureMoveRadius = RoleProfile ? RoleProfile->ThreatMemoryPressureMoveRadius : ThreatMemoryPressureMoveRadius;
		RuntimeSettings.ThreatMemoryPressureMinMoveDistance = RoleProfile ? RoleProfile->ThreatMemoryPressureMinMoveDistance : ThreatMemoryPressureMinMoveDistance;
		RuntimeSettings.ThreatMemoryPressureAdvanceChance = RoleProfile ? RoleProfile->ThreatMemoryPressureAdvanceChance : ThreatMemoryPressureAdvanceChance;
		RuntimeSettings.bThreatMemoryStopFire = RoleProfile ? RoleProfile->bThreatMemoryStopFire : bThreatMemoryStopFire;
		RuntimeSettings.bUseControlledSearchSweep = RoleProfile ? RoleProfile->bUseControlledSearchSweep : bUseControlledSearchSweep;
		RuntimeSettings.SearchSweepRadius = RoleProfile ? RoleProfile->SearchSweepRadius : SearchSweepRadius;
		RuntimeSettings.SearchSweepMinMoveDistance = RoleProfile ? RoleProfile->SearchSweepMinMoveDistance : SearchSweepMinMoveDistance;
		RuntimeSettings.SearchSweepAdvanceChance = RoleProfile ? RoleProfile->SearchSweepAdvanceChance : SearchSweepAdvanceChance;
		RuntimeSettings.SearchSweepFlankAngleMinDegrees = RoleProfile ? RoleProfile->SearchSweepFlankAngleMinDegrees : SearchSweepFlankAngleMinDegrees;
		RuntimeSettings.SearchSweepFlankAngleMaxDegrees = RoleProfile ? RoleProfile->SearchSweepFlankAngleMaxDegrees : SearchSweepFlankAngleMaxDegrees;
		RuntimeSettings.SearchSweepCoordinationRadius = RoleProfile ? RoleProfile->SearchSweepCoordinationRadius : SearchSweepCoordinationRadius;
		RuntimeSettings.SearchSweepSectorCrowdingAngleDegrees = RoleProfile ? RoleProfile->SearchSweepSectorCrowdingAngleDegrees : SearchSweepSectorCrowdingAngleDegrees;
		RuntimeSettings.SearchSweepSectorCrowdingPenalty = RoleProfile ? RoleProfile->SearchSweepSectorCrowdingPenalty : SearchSweepSectorCrowdingPenalty;
		RuntimeSettings.SearchSweepWaitMinSeconds = RoleProfile ? RoleProfile->SearchSweepWaitMinSeconds : SearchSweepWaitMinSeconds;
		RuntimeSettings.SearchSweepWaitMaxSeconds = RoleProfile ? RoleProfile->SearchSweepWaitMaxSeconds : SearchSweepWaitMaxSeconds;
		RuntimeSettings.bUseSearchSweepContainment = RoleProfile ? RoleProfile->bUseSearchSweepContainment : bUseSearchSweepContainment;
		RuntimeSettings.SearchSweepContainmentChance = RoleProfile ? RoleProfile->SearchSweepContainmentChance : SearchSweepContainmentChance;
		RuntimeSettings.SearchSweepProbeChance = RoleProfile ? RoleProfile->SearchSweepProbeChance : SearchSweepProbeChance;
		RuntimeSettings.SearchSweepLookAroundRadius = RoleProfile ? RoleProfile->SearchSweepLookAroundRadius : SearchSweepLookAroundRadius;
		RuntimeSettings.SearchSweepLookAroundIntervalMinSeconds = RoleProfile ? RoleProfile->SearchSweepLookAroundIntervalMinSeconds : SearchSweepLookAroundIntervalMinSeconds;
		RuntimeSettings.SearchSweepLookAroundIntervalMaxSeconds = RoleProfile ? RoleProfile->SearchSweepLookAroundIntervalMaxSeconds : SearchSweepLookAroundIntervalMaxSeconds;
		RuntimeSettings.bUseTargetTrailHunt = RoleProfile ? RoleProfile->bUseTargetTrailHunt : bUseTargetTrailHunt;
		RuntimeSettings.TargetTrailHuntMaxAgeSeconds = RoleProfile ? RoleProfile->TargetTrailHuntMaxAgeSeconds : TargetTrailHuntMaxAgeSeconds;
		RuntimeSettings.TargetTrailHuntLookAheadPoints = RoleProfile ? RoleProfile->TargetTrailHuntLookAheadPoints : TargetTrailHuntLookAheadPoints;
		RuntimeSettings.TargetTrailHuntMinMoveDistance = RoleProfile ? RoleProfile->TargetTrailHuntMinMoveDistance : TargetTrailHuntMinMoveDistance;
		RuntimeSettings.TargetTrailHuntAcceptanceRadius = RoleProfile ? RoleProfile->TargetTrailHuntAcceptanceRadius : TargetTrailHuntAcceptanceRadius;
		RuntimeSettings.TargetTrailHuntRequestIntervalSeconds = RoleProfile ? RoleProfile->TargetTrailHuntRequestIntervalSeconds : TargetTrailHuntRequestIntervalSeconds;
		RuntimeSettings.TargetTrailHuntPursuitDistance = RoleProfile ? RoleProfile->TargetTrailHuntPursuitDistance : TargetTrailHuntPursuitDistance;
		RuntimeSettings.bUseSharedTargetMemory = RoleProfile ? RoleProfile->bUseSharedTargetMemory : bUseSharedTargetMemory;
		RuntimeSettings.SharedTargetMemoryRadius = RoleProfile ? RoleProfile->SharedTargetMemoryRadius : SharedTargetMemoryRadius;
		RuntimeSettings.SharedTargetMemoryMaxReceivers = RoleProfile ? RoleProfile->SharedTargetMemoryMaxReceivers : SharedTargetMemoryMaxReceivers;
		RuntimeSettings.SharedTargetMemoryRefreshIntervalSeconds = RoleProfile ? RoleProfile->SharedTargetMemoryRefreshIntervalSeconds : SharedTargetMemoryRefreshIntervalSeconds;
		RuntimeSettings.SharedTargetMemoryHoldSeconds = RoleProfile ? RoleProfile->SharedTargetMemoryHoldSeconds : SharedTargetMemoryHoldSeconds;
		RuntimeSettings.SharedTargetMemoryMoveResetDistance = RoleProfile ? RoleProfile->SharedTargetMemoryMoveResetDistance : SharedTargetMemoryMoveResetDistance;
		RuntimeSettings.SharedTargetMemoryPursuitDistance = RoleProfile ? RoleProfile->SharedTargetMemoryPursuitDistance : SharedTargetMemoryPursuitDistance;
		RuntimeSettings.bLogInvestigationDebug = bLogInvestigationDebug;

		CombatController->ApplyRuntimeCombatSettings(RuntimeSettings);
	}
}

void ACombatNPCCharacter::SetCombatRoleProfile(
	UCombatNPCRoleProfileDataAsset* NewCombatRoleProfile,
	const bool bEnableRoleProfile)
{
	CombatRoleProfileAsset = NewCombatRoleProfile;
	bUseCombatRoleProfile = bEnableRoleProfile && IsValid(NewCombatRoleProfile);

	if (!HasActorBegunPlay())
	{
		return;
	}

	ApplyCombatAISettingsToController();
	if (!IsDead())
	{
		EquipCombatWeapon();
	}
}

bool ACombatNPCCharacter::IsLawEnforcement() const
{
	const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile();
	return RoleProfile && RoleProfile->bIsLawEnforcement;
}

bool ACombatNPCCharacter::ApplyVisualHandoff(const FCombatNPCVisualHandoffData& HandoffData)
{
	if (!VisualHandoffRootComponent)
	{
		return false;
	}

	ClearVisualHandoff();
	VisualHandoffSourceMassActor = Cast<AMassGASPNPCCharacter>(HandoffData.SourceActor.Get());

	SetActorTransform(HandoffData.WorldTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement())
	{
		CharacterMovementComponent->Velocity = HandoffData.SourceVelocity;
	}

	VisualHandoffRootComponent->SetRelativeTransform(FTransform::Identity);

	if (HandoffData.VisualMode == ENPCVisualMode::OutfitSet)
	{
		bool bAppliedOutfit = false;
		if (OutfitComponent && HandoffData.OutfitSet)
		{
			if (HandoffData.bHasResolvedOutfit)
			{
				bAppliedOutfit = OutfitComponent->ApplyResolvedOutfit(
					HandoffData.OutfitSet,
					HandoffData.ResolvedOutfit,
					HandoffData.AppearanceSeed,
					GetMesh(),
					GetMesh(),
					TEXT("CombatNPC"));
			}
			else
			{
				bAppliedOutfit = OutfitComponent->ApplyOutfitSet(
					HandoffData.OutfitSet,
					HandoffData.AppearanceSeed,
					GetMesh(),
					GetMesh(),
					TEXT("CombatNPC"));
			}
		}

		if (bAppliedOutfit && bHideBaseMeshWhenVisualHandoffApplied)
		{
			HideExistingMeshComponentsForVisualHandoff();
		}

		bVisualHandoffApplied = bAppliedOutfit;
		AppendPoliceDismountDeathVisualLog(
			this,
			FString::Printf(
				TEXT("VISUAL_HANDOFF_APPLY mode=OutfitSet outfitSet=%s seed=%d result=%s outfitComponent=%s hideBase=%s baseMeshHidden=%s driverMesh={%s}"),
				HandoffData.OutfitSet ? *HandoffData.OutfitSet->GetPathName() : TEXT("None"),
				HandoffData.AppearanceSeed,
				bAppliedOutfit ? TEXT("applied") : TEXT("failed"),
				OutfitComponent ? TEXT("1") : TEXT("0"),
				bHideBaseMeshWhenVisualHandoffApplied ? TEXT("1") : TEXT("0"),
				bBaseMeshHiddenByVisualHandoff ? TEXT("1") : TEXT("0"),
				*FormatCombatSkeletalDebugState(GetMesh())));
		UNPCOutfitComponent::AppendAuditLog(
			this,
			FString::Printf(
				TEXT("mode=OutfitSet context=CombatApply outfitSet=%s outfitEntry=%s seed=%d combatHandoffPreserved=%s result=%s"),
				HandoffData.OutfitSet ? *HandoffData.OutfitSet->GetPathName() : TEXT("None"),
				*HandoffData.ResolvedOutfit.EntryName.ToString(),
				HandoffData.AppearanceSeed,
				HandoffData.bOutfitPreservedByIdentity ? TEXT("yes") : TEXT("no"),
				bAppliedOutfit ? TEXT("applied") : TEXT("failed")));

		if (bAppliedOutfit)
		{
			SuppressVisualHandoffSourceActor(HandoffData);
		}
		return bAppliedOutfit;
	}

	TMap<FName, USceneComponent*> CreatedComponentsBySourceName;
	CreatedComponentsBySourceName.Reserve(
		HandoffData.SkeletalVisuals.Num() +
		HandoffData.StaticVisuals.Num() +
		HandoffData.GroomVisuals.Num());

	for (const FCombatNPCSkeletalVisualHandoff& VisualSnapshot : HandoffData.SkeletalVisuals)
	{
		if (!VisualSnapshot.SkeletalMesh.Get())
		{
			continue;
		}

		const FString ComponentNameString = FString::Printf(TEXT("VisualHandoff_%s"), *VisualSnapshot.SourceComponentName.ToString());
		const FName ComponentName = MakeUniqueObjectName(this, USkeletalMeshComponent::StaticClass(), FName(*ComponentNameString));
		USkeletalMeshComponent* MeshComponent = NewObject<USkeletalMeshComponent>(this, ComponentName);
		if (!MeshComponent)
		{
			continue;
		}

		MeshComponent->CreationMethod = EComponentCreationMethod::Instance;
		MeshComponent->SetupAttachment(VisualHandoffRootComponent);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetSkeletalMesh(VisualSnapshot.SkeletalMesh.Get());
		MeshComponent->SetCastShadow(VisualSnapshot.bCastShadow);
		MeshComponent->bUseAttachParentBound = false;
		MeshComponent->bSyncAttachParentLOD = VisualSnapshot.bSyncAttachParentLOD;
		MeshComponent->SetForcedLOD(VisualSnapshot.ForcedLOD);
		MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		MeshComponent->SetDisablePostProcessBlueprint(
			VisualSnapshot.bDisablePostProcessBlueprint ||
			IsFaceVisualComponentName(VisualSnapshot.SourceComponentName));
		MeshComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
		MeshComponent->SetVisibility(VisualSnapshot.bVisible, true);
		MeshComponent->SetHiddenInGame(!VisualSnapshot.bVisible, true);
		ApplySnapshotMaterials(MeshComponent, VisualSnapshot.Materials);

		if (VisualSnapshot.AnimClass)
		{
			MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComponent->SetAnimInstanceClass(VisualSnapshot.AnimClass);
		}

		AddInstanceComponent(MeshComponent);
		MeshComponent->RegisterComponent();

		if (VisualSnapshot.AnimClass)
		{
			MeshComponent->InitAnim(true);
		}

		if (USkeletalMeshComponent* DriverMesh = GetMesh())
		{
			MeshComponent->AddTickPrerequisiteComponent(DriverMesh);
		}

		VisualHandoffSkeletalMeshComponents.Add(MeshComponent);
		CreatedComponentsBySourceName.Add(VisualSnapshot.SourceComponentName, MeshComponent);
	}

	for (const FCombatNPCStaticVisualHandoff& VisualSnapshot : HandoffData.StaticVisuals)
	{
		if (!VisualSnapshot.StaticMesh.Get())
		{
			continue;
		}

		const FString ComponentNameString = FString::Printf(TEXT("VisualHandoff_%s"), *VisualSnapshot.SourceComponentName.ToString());
		const FName ComponentName = MakeUniqueObjectName(this, UStaticMeshComponent::StaticClass(), FName(*ComponentNameString));
		UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(this, ComponentName);
		if (!MeshComponent)
		{
			continue;
		}

		MeshComponent->CreationMethod = EComponentCreationMethod::Instance;
		MeshComponent->SetupAttachment(VisualHandoffRootComponent);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetStaticMesh(VisualSnapshot.StaticMesh.Get());
		MeshComponent->SetCastShadow(VisualSnapshot.bCastShadow);
		MeshComponent->bUseAttachParentBound = false;
		MeshComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
		MeshComponent->SetVisibility(VisualSnapshot.bVisible, true);
		MeshComponent->SetHiddenInGame(!VisualSnapshot.bVisible, true);
		ApplySnapshotMaterials(MeshComponent, VisualSnapshot.Materials);

		AddInstanceComponent(MeshComponent);
		MeshComponent->RegisterComponent();

		VisualHandoffStaticMeshComponents.Add(MeshComponent);
		CreatedComponentsBySourceName.Add(VisualSnapshot.SourceComponentName, MeshComponent);
	}

	for (const FCombatNPCGroomVisualHandoff& VisualSnapshot : HandoffData.GroomVisuals)
	{
		if (!VisualSnapshot.GroomAsset.Get())
		{
			continue;
		}

		const FString ComponentNameString = FString::Printf(TEXT("VisualHandoff_%s"), *VisualSnapshot.SourceComponentName.ToString());
		const FName ComponentName = MakeUniqueObjectName(this, UGroomComponent::StaticClass(), FName(*ComponentNameString));
		UGroomComponent* GroomComponent = NewObject<UGroomComponent>(this, ComponentName);
		if (!GroomComponent)
		{
			continue;
		}

		GroomComponent->CreationMethod = EComponentCreationMethod::Instance;
		GroomComponent->SetupAttachment(VisualHandoffRootComponent);
		GroomComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GroomComponent->SetUseCards(VisualSnapshot.bUseCards);
		GroomComponent->SimulationSettings = VisualSnapshot.SimulationSettings;
		GroomComponent->SetPhysicsAsset(VisualSnapshot.PhysicsAsset.Get());
		GroomComponent->SetGroomAsset(VisualSnapshot.GroomAsset.Get(), VisualSnapshot.GroomBindingAsset.Get());
		GroomComponent->SetCastShadow(VisualSnapshot.bCastShadow);
		GroomComponent->bUseAttachParentBound = false;
		GroomComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
		GroomComponent->SetVisibility(VisualSnapshot.bVisible, true);
		GroomComponent->SetHiddenInGame(!VisualSnapshot.bVisible, true);
		ApplySnapshotMaterials(GroomComponent, VisualSnapshot.Materials);

		AddInstanceComponent(GroomComponent);
		GroomComponent->RegisterComponent();

		if (USkeletalMeshComponent* DriverMesh = GetMesh())
		{
			GroomComponent->AddTickPrerequisiteComponent(DriverMesh);
		}

		VisualHandoffGroomComponents.Add(GroomComponent);
		CreatedComponentsBySourceName.Add(VisualSnapshot.SourceComponentName, GroomComponent);
	}

	for (int32 VisualIndex = 0; VisualIndex < HandoffData.SkeletalVisuals.Num(); ++VisualIndex)
	{
		const FCombatNPCSkeletalVisualHandoff& VisualSnapshot = HandoffData.SkeletalVisuals[VisualIndex];
		USkeletalMeshComponent* MeshComponent =
			Cast<USkeletalMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.SourceComponentName));
		if (!MeshComponent)
		{
			continue;
		}

		USceneComponent* AttachParent = CreatedComponentsBySourceName.FindRef(VisualSnapshot.AttachParentComponentName);
		if (!AttachParent)
		{
			AttachParent = VisualHandoffRootComponent;
		}

		MeshComponent->AttachToComponent(AttachParent, FAttachmentTransformRules::KeepRelativeTransform, VisualSnapshot.AttachSocketName);
		MeshComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
	}

	for (int32 VisualIndex = 0; VisualIndex < HandoffData.StaticVisuals.Num(); ++VisualIndex)
	{
		const FCombatNPCStaticVisualHandoff& VisualSnapshot = HandoffData.StaticVisuals[VisualIndex];
		UStaticMeshComponent* MeshComponent =
			Cast<UStaticMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.SourceComponentName));
		if (!MeshComponent)
		{
			continue;
		}

		USceneComponent* AttachParent = CreatedComponentsBySourceName.FindRef(VisualSnapshot.AttachParentComponentName);
		if (!AttachParent)
		{
			AttachParent = VisualHandoffRootComponent;
		}

		MeshComponent->AttachToComponent(AttachParent, FAttachmentTransformRules::KeepRelativeTransform, VisualSnapshot.AttachSocketName);
		MeshComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
	}

	for (int32 VisualIndex = 0; VisualIndex < HandoffData.GroomVisuals.Num(); ++VisualIndex)
	{
		const FCombatNPCGroomVisualHandoff& VisualSnapshot = HandoffData.GroomVisuals[VisualIndex];
		UGroomComponent* GroomComponent =
			Cast<UGroomComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.SourceComponentName));
		if (!GroomComponent)
		{
			continue;
		}

		USceneComponent* AttachParent = CreatedComponentsBySourceName.FindRef(VisualSnapshot.AttachParentComponentName);
		if (!AttachParent)
		{
			AttachParent = VisualHandoffRootComponent;
		}

		GroomComponent->AttachToComponent(AttachParent, FAttachmentTransformRules::KeepRelativeTransform, VisualSnapshot.AttachSocketName);
		GroomComponent->SetRelativeTransform(VisualSnapshot.RelativeTransform);
		GroomComponent->SetGroomAsset(VisualSnapshot.GroomAsset.Get(), VisualSnapshot.GroomBindingAsset.Get());
		ApplySnapshotMaterials(GroomComponent, VisualSnapshot.Materials);
		if (UActorComponent* AttachParentComponent = Cast<UActorComponent>(AttachParent))
		{
			GroomComponent->AddTickPrerequisiteComponent(AttachParentComponent);
		}
	}

	for (const FCombatNPCSkeletalVisualHandoff& VisualSnapshot : HandoffData.SkeletalVisuals)
	{
		if (VisualSnapshot.LeaderPoseComponentName.IsNone())
		{
			continue;
		}

		USkeletalMeshComponent* MeshComponent =
			Cast<USkeletalMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.SourceComponentName));
		USkinnedMeshComponent* LeaderPoseComponent =
			Cast<USkinnedMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.LeaderPoseComponentName));
		if (!MeshComponent || !LeaderPoseComponent || MeshComponent == LeaderPoseComponent)
		{
			continue;
		}

		MeshComponent->SetLeaderPoseComponent(LeaderPoseComponent, true);
		MeshComponent->AddTickPrerequisiteComponent(LeaderPoseComponent);
	}

	for (const FCombatNPCSkeletalVisualHandoff& VisualSnapshot : HandoffData.SkeletalVisuals)
	{
		USkeletalMeshComponent* MeshComponent =
			Cast<USkeletalMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.SourceComponentName));
		if (!MeshComponent)
		{
			continue;
		}

		if (UMassGASPCrowdRetargetAnimInstance* RetargetAnimInstance =
			Cast<UMassGASPCrowdRetargetAnimInstance>(MeshComponent->GetAnimInstance()))
		{
			RetargetAnimInstance->ConfigureRetargeter(VisualSnapshot.IKRetargeterAsset.Get(), GetMesh());
		}

		if (UMassGASPCrowdHeadAnimInstance* HeadAnimInstance =
			Cast<UMassGASPCrowdHeadAnimInstance>(MeshComponent->GetAnimInstance()))
		{
			USkeletalMeshComponent* SourceMeshComponent =
				Cast<USkeletalMeshComponent>(CreatedComponentsBySourceName.FindRef(VisualSnapshot.AnimationSourceComponentName));
			if (!SourceMeshComponent && VisualHandoffSkeletalMeshComponents.Num() > 0)
			{
				SourceMeshComponent = VisualHandoffSkeletalMeshComponents[0];
			}
			HeadAnimInstance->SetSourceMeshComponent(SourceMeshComponent);
		}
	}

	if (HandoffData.HasVisualComponentSnapshots() && bHideBaseMeshWhenVisualHandoffApplied)
	{
		HideExistingMeshComponentsForVisualHandoff();
	}

	bVisualHandoffApplied =
		HandoffData.HasVisualComponentSnapshots() ||
		HandoffData.VisualMode == ENPCVisualMode::OutfitSet ||
		HandoffData.VisualProfile.Get() != nullptr ||
		HandoffData.bHasCrowdWardrobeOptions ||
		HandoffData.bHasCrowdWardrobeDefinition;

	SuppressVisualHandoffSourceActor(HandoffData);
	return true;
}

void ACombatNPCCharacter::ClearVisualHandoff()
{
	for (USkeletalMeshComponent* MeshComponent : VisualHandoffSkeletalMeshComponents)
	{
		if (MeshComponent)
		{
			MeshComponent->DestroyComponent();
		}
	}
	VisualHandoffSkeletalMeshComponents.Reset();

	for (UStaticMeshComponent* MeshComponent : VisualHandoffStaticMeshComponents)
	{
		if (MeshComponent)
		{
			MeshComponent->DestroyComponent();
		}
	}
	VisualHandoffStaticMeshComponents.Reset();

	for (UGroomComponent* GroomComponent : VisualHandoffGroomComponents)
	{
		if (GroomComponent)
		{
			GroomComponent->DestroyComponent();
		}
	}
	VisualHandoffGroomComponents.Reset();

	if (OutfitComponent)
	{
		OutfitComponent->ClearOutfit();
	}

	RestoreExistingMeshComponentsHiddenForVisualHandoff();

	VisualHandoffSourceMassActor = nullptr;
	bVisualHandoffApplied = false;
}

bool ACombatNPCCharacter::ShouldPreserveMeshComponentDuringVisualHandoff(const UMeshComponent* MeshComponent) const
{
	if (!MeshComponent)
	{
		return true;
	}

	if (MeshComponent == RiflePresentationMesh.Get() || MeshComponent == PistolPresentationMesh.Get())
	{
		return true;
	}

	if (OutfitComponent && OutfitComponent->OwnsMeshComponent(MeshComponent))
	{
		return true;
	}

	for (const TObjectPtr<USkeletalMeshComponent>& HandoffMeshComponent : VisualHandoffSkeletalMeshComponents)
	{
		if (HandoffMeshComponent.Get() == MeshComponent)
		{
			return true;
		}
	}

	for (const TObjectPtr<UStaticMeshComponent>& HandoffMeshComponent : VisualHandoffStaticMeshComponents)
	{
		if (HandoffMeshComponent.Get() == MeshComponent)
		{
			return true;
		}
	}

	for (const TObjectPtr<UGroomComponent>& HandoffGroomComponent : VisualHandoffGroomComponents)
	{
		if (HandoffGroomComponent.Get() == MeshComponent)
		{
			return true;
		}
	}

	return false;
}

void ACombatNPCCharacter::HideExistingMeshComponentsForVisualHandoff()
{
	RestoreExistingMeshComponentsHiddenForVisualHandoff();

	TArray<UMeshComponent*> MeshComponents;
	GetComponents(MeshComponents);
	for (UMeshComponent* MeshComponent : MeshComponents)
	{
		if (!IsValid(MeshComponent) || ShouldPreserveMeshComponentDuringVisualHandoff(MeshComponent))
		{
			continue;
		}

		FVisualHandoffHiddenMeshState HiddenState;
		HiddenState.MeshComponent = MeshComponent;
		HiddenState.bWasVisible = MeshComponent->IsVisible();
		HiddenState.bWasHiddenInGame = MeshComponent->bHiddenInGame;
		VisualHandoffHiddenMeshStates.Add(HiddenState);

		if (MeshComponent == GetMesh())
		{
			if (USkeletalMeshComponent* DriverMesh = Cast<USkeletalMeshComponent>(MeshComponent))
			{
				DriverMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			}
		}

		MeshComponent->SetVisibility(false, false);
		MeshComponent->SetHiddenInGame(true, false);
	}

	bBaseMeshHiddenByVisualHandoff = VisualHandoffHiddenMeshStates.Num() > 0;
}

void ACombatNPCCharacter::RestoreExistingMeshComponentsHiddenForVisualHandoff()
{
	for (const FVisualHandoffHiddenMeshState& HiddenState : VisualHandoffHiddenMeshStates)
	{
		if (UMeshComponent* MeshComponent = HiddenState.MeshComponent.Get())
		{
			MeshComponent->SetVisibility(HiddenState.bWasVisible, false);
			MeshComponent->SetHiddenInGame(HiddenState.bWasHiddenInGame, false);
		}
	}

	VisualHandoffHiddenMeshStates.Reset();
	bBaseMeshHiddenByVisualHandoff = false;
}

bool ACombatNPCCharacter::BuildVisualHandoffFromActor(
	AActor* SourceActor,
	FCombatNPCVisualHandoffData& OutHandoffData,
	const bool bHideSourceAfterApply,
	const bool bIncludeHiddenComponents)
{
	OutHandoffData = FCombatNPCVisualHandoffData();
	if (!IsValid(SourceActor))
	{
		return false;
	}

	OutHandoffData.SourceActor = SourceActor;
	OutHandoffData.WorldTransform = SourceActor->GetActorTransform();
	OutHandoffData.SourceVelocity = SourceActor->GetVelocity();
	OutHandoffData.bHideSourceActorAfterApply = bHideSourceAfterApply;

	TSet<FName> CapturedComponentNames;

	TArray<USkeletalMeshComponent*> SourceSkeletalMeshComponents;
	SourceActor->GetComponents(SourceSkeletalMeshComponents);
	for (USkeletalMeshComponent* SourceMeshComponent : SourceSkeletalMeshComponents)
	{
		if (ShouldCaptureVisualComponent(SourceMeshComponent, bIncludeHiddenComponents) && SourceMeshComponent->GetSkeletalMeshAsset())
		{
			CapturedComponentNames.Add(SourceMeshComponent->GetFName());
		}
	}

	TArray<UStaticMeshComponent*> SourceStaticMeshComponents;
	SourceActor->GetComponents(SourceStaticMeshComponents);
	for (UStaticMeshComponent* SourceMeshComponent : SourceStaticMeshComponents)
	{
		if (ShouldCaptureVisualComponent(SourceMeshComponent, bIncludeHiddenComponents) && SourceMeshComponent->GetStaticMesh())
		{
			CapturedComponentNames.Add(SourceMeshComponent->GetFName());
		}
	}

	TArray<UGroomComponent*> SourceGroomComponents;
	SourceActor->GetComponents(SourceGroomComponents);
	for (UGroomComponent* SourceGroomComponent : SourceGroomComponents)
	{
		if (ShouldCaptureVisualComponent(SourceGroomComponent, bIncludeHiddenComponents) && SourceGroomComponent->GroomAsset)
		{
			CapturedComponentNames.Add(SourceGroomComponent->GetFName());
		}
	}

	OutHandoffData.SkeletalVisuals.Reserve(SourceSkeletalMeshComponents.Num());
	for (USkeletalMeshComponent* SourceMeshComponent : SourceSkeletalMeshComponents)
	{
		if (!ShouldCaptureVisualComponent(SourceMeshComponent, bIncludeHiddenComponents) || !SourceMeshComponent->GetSkeletalMeshAsset())
		{
			continue;
		}

		FCombatNPCSkeletalVisualHandoff VisualSnapshot;
		VisualSnapshot.SourceComponentName = SourceMeshComponent->GetFName();
		VisualSnapshot.AttachSocketName = SourceMeshComponent->GetAttachSocketName();
		VisualSnapshot.RelativeTransform = ResolveVisualRelativeTransform(
			SourceMeshComponent,
			OutHandoffData.WorldTransform,
			CapturedComponentNames,
			VisualSnapshot.AttachParentComponentName);
		VisualSnapshot.SkeletalMesh = SourceMeshComponent->GetSkeletalMeshAsset();
		VisualSnapshot.AnimClass = SourceMeshComponent->GetAnimClass();
		VisualSnapshot.ForcedLOD = SourceMeshComponent->GetForcedLOD();
		VisualSnapshot.bSyncAttachParentLOD = SourceMeshComponent->bSyncAttachParentLOD;
		VisualSnapshot.bDisablePostProcessBlueprint =
			SourceMeshComponent->GetDisablePostProcessBlueprint() ||
			IsFaceVisualComponentName(SourceMeshComponent->GetFName());
		VisualSnapshot.bVisible = SourceMeshComponent->IsVisible();
		VisualSnapshot.bCastShadow = SourceMeshComponent->CastShadow;
		SnapshotMeshMaterials(SourceMeshComponent, VisualSnapshot.Materials);

		if (const USkinnedMeshComponent* LeaderPoseComponent = SourceMeshComponent->LeaderPoseComponent.Get())
		{
			if (CapturedComponentNames.Contains(LeaderPoseComponent->GetFName()))
			{
				VisualSnapshot.LeaderPoseComponentName = LeaderPoseComponent->GetFName();
			}
		}

		if (const UMassGASPCrowdRetargetAnimInstance* RetargetAnimInstance =
			Cast<UMassGASPCrowdRetargetAnimInstance>(SourceMeshComponent->GetAnimInstance()))
		{
			VisualSnapshot.IKRetargeterAsset = RetargetAnimInstance->GetIKRetargeterAsset();
		}

		if (const UMassGASPCrowdHeadAnimInstance* HeadAnimInstance =
			Cast<UMassGASPCrowdHeadAnimInstance>(SourceMeshComponent->GetAnimInstance()))
		{
			if (const USkeletalMeshComponent* SourceAnimationMesh = HeadAnimInstance->GetSourceMeshComponent())
			{
				VisualSnapshot.AnimationSourceComponentName = SourceAnimationMesh->GetFName();
			}
		}

		OutHandoffData.SkeletalVisuals.Add(VisualSnapshot);
	}

	OutHandoffData.StaticVisuals.Reserve(SourceStaticMeshComponents.Num());
	for (UStaticMeshComponent* SourceMeshComponent : SourceStaticMeshComponents)
	{
		if (!ShouldCaptureVisualComponent(SourceMeshComponent, bIncludeHiddenComponents) || !SourceMeshComponent->GetStaticMesh())
		{
			continue;
		}

		FCombatNPCStaticVisualHandoff VisualSnapshot;
		VisualSnapshot.SourceComponentName = SourceMeshComponent->GetFName();
		VisualSnapshot.AttachSocketName = SourceMeshComponent->GetAttachSocketName();
		VisualSnapshot.RelativeTransform = ResolveVisualRelativeTransform(
			SourceMeshComponent,
			OutHandoffData.WorldTransform,
			CapturedComponentNames,
			VisualSnapshot.AttachParentComponentName);
		VisualSnapshot.StaticMesh = SourceMeshComponent->GetStaticMesh();
		VisualSnapshot.bVisible = SourceMeshComponent->IsVisible();
		VisualSnapshot.bCastShadow = SourceMeshComponent->CastShadow;
		SnapshotMeshMaterials(SourceMeshComponent, VisualSnapshot.Materials);
		OutHandoffData.StaticVisuals.Add(VisualSnapshot);
	}

	OutHandoffData.GroomVisuals.Reserve(SourceGroomComponents.Num());
	for (UGroomComponent* SourceGroomComponent : SourceGroomComponents)
	{
		if (!ShouldCaptureVisualComponent(SourceGroomComponent, bIncludeHiddenComponents) || !SourceGroomComponent->GroomAsset)
		{
			continue;
		}

		FCombatNPCGroomVisualHandoff VisualSnapshot;
		VisualSnapshot.SourceComponentName = SourceGroomComponent->GetFName();
		VisualSnapshot.AttachSocketName = SourceGroomComponent->GetAttachSocketName();
		VisualSnapshot.RelativeTransform = ResolveVisualRelativeTransform(
			SourceGroomComponent,
			OutHandoffData.WorldTransform,
			CapturedComponentNames,
			VisualSnapshot.AttachParentComponentName);
		VisualSnapshot.GroomAsset = SourceGroomComponent->GroomAsset;
		VisualSnapshot.GroomBindingAsset = SourceGroomComponent->BindingAsset;
		VisualSnapshot.PhysicsAsset = SourceGroomComponent->PhysicsAsset;
		VisualSnapshot.SimulationSettings = SourceGroomComponent->SimulationSettings;
		VisualSnapshot.bUseCards = SourceGroomComponent->bUseCards;
		VisualSnapshot.bVisible = SourceGroomComponent->IsVisible();
		VisualSnapshot.bCastShadow = SourceGroomComponent->CastShadow;
		SnapshotMeshMaterials(SourceGroomComponent, VisualSnapshot.Materials);
		OutHandoffData.GroomVisuals.Add(VisualSnapshot);
	}

	return true;
}

ACombatNPCCharacter* ACombatNPCCharacter::SpawnFromVisualHandoff(
	UObject* WorldContextObject,
	TSubclassOf<ACombatNPCCharacter> CombatNPCClass,
	const FCombatNPCVisualHandoffData& HandoffData,
	AActor* InitialCombatTarget,
	UCombatNPCRoleProfileDataAsset* CombatRoleProfileOverride)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}

	if (!CombatNPCClass)
	{
		CombatNPCClass = StaticClass();
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = HandoffData.SourceActor.Get();
	SpawnParameters.Instigator = Cast<APawn>(HandoffData.SourceActor.Get());
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ACombatNPCCharacter* CombatNPC = World->SpawnActorDeferred<ACombatNPCCharacter>(
		CombatNPCClass,
		HandoffData.WorldTransform,
		SpawnParameters.Owner,
		SpawnParameters.Instigator,
		SpawnParameters.SpawnCollisionHandlingOverride);
	if (!CombatNPC)
	{
		return nullptr;
	}

	CombatNPC->PendingVisualHandoffData = HandoffData;
	CombatNPC->bHasPendingVisualHandoff = true;
	if (CombatRoleProfileOverride)
	{
		CombatNPC->SetCombatRoleProfile(CombatRoleProfileOverride, true);
	}
	CombatNPC->FinishSpawning(HandoffData.WorldTransform);

	if (InitialCombatTarget)
	{
		CombatNPC->SetCombatTarget(InitialCombatTarget);
	}

	return CombatNPC;
}

void ACombatNPCCharacter::SuppressVisualHandoffSourceActor(const FCombatNPCVisualHandoffData& HandoffData) const
{
	AActor* SourceActor = HandoffData.SourceActor.Get();
	if (!HandoffData.bHideSourceActorAfterApply || !IsValid(SourceActor) || SourceActor == this)
	{
		return;
	}

	SourceActor->SetActorHiddenInGame(true);
	SourceActor->SetActorEnableCollision(false);
	SourceActor->SetActorTickEnabled(false);
}

void ACombatNPCCharacter::RefreshCombatPresentation()
{
	if (HasCombatTarget())
	{
		SetRotationMode(RotationTags::Aim);
		SetDesiredGait(GaitTags::Run);
		ApplyCombatFacingMovementLock(true);
		return;
	}

	SetRotationMode(RotationTags::OrientToMovement);
	ApplyCombatFacingMovementLock(false);
}

void ACombatNPCCharacter::ApplyCombatFacingMovementLock(const bool bEnable)
{
	bUseControllerRotationYaw = false;

	if (UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement())
	{
		if (UGASPCharacterMovementComponent* GASPMovementComponent = Cast<UGASPCharacterMovementComponent>(CharacterMovementComponent))
		{
			GASPMovementComponent->RefreshGroundedSettings();
		}

		CharacterMovementComponent->bOrientRotationToMovement = !bEnable;
		CharacterMovementComponent->bUseControllerDesiredRotation = false;
	}
}

void ACombatNPCCharacter::UpdateCombatFacing(float DeltaSeconds)
{
	if (!HasCombatTarget())
	{
		return;
	}

	const FVector AimLocation = GetCombatAimLocation();
	const FVector ActorLocation = GetActorLocation();
	const FVector FullToTarget = AimLocation - ActorLocation;
	if (FullToTarget.IsNearlyZero())
	{
		return;
	}

	FVector ToTarget = FullToTarget;
	ToTarget.Z = 0.0f;

	const float DesiredYaw = ToTarget.IsNearlyZero()
		? GetActorRotation().Yaw
		: ToTarget.Rotation().Yaw;
	const FRotator DesiredRotation(0.0f, DesiredYaw, 0.0f);
	const FRotator NewRotation = FMath::RInterpConstantTo(
		GetActorRotation(),
		DesiredRotation,
		DeltaSeconds,
		FMath::Max(0.0f, GetResolvedCombatFacingInterpSpeedDegrees()));

	SetActorRotation(FRotator(0.0f, NewRotation.Yaw, 0.0f));

	if (AController* CurrentController = GetController())
	{
		const float TargetPitch = FMath::Clamp(FRotator::NormalizeAxis(FullToTarget.Rotation().Pitch), -89.0f, 89.0f);
		const float CurrentPitch = FRotator::NormalizeAxis(CurrentController->GetControlRotation().Pitch);
		const float NewPitch = FMath::FixedTurn(
			CurrentPitch,
			TargetPitch,
			FMath::Max(0.0f, GetResolvedCombatAimPitchInterpSpeedDegrees()) * DeltaSeconds);
		CurrentController->SetControlRotation(FRotator(NewPitch, NewRotation.Yaw, 0.0f));
	}
}

void ACombatNPCCharacter::HandleCombatDeathState()
{
	StopPoliceDismountCommandVoiceLine(TEXT("OfficerDead"));

	if (bCombatDeathCleanupApplied)
	{
		return;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_STATE_ENTER visualApplied=%s outfitApplied=%s baseMeshHidden=%s despawnScheduled=%s controller=%s target=%s actorTick=%s movementMode=%d driverMesh={%s}"),
			bVisualHandoffApplied ? TEXT("1") : TEXT("0"),
			(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0"),
			bBaseMeshHiddenByVisualHandoff ? TEXT("1") : TEXT("0"),
			bDeathDespawnScheduled ? TEXT("1") : TEXT("0"),
			*GetNameSafe(GetController()),
			*GetNameSafe(GetCombatTarget()),
			IsActorTickEnabled() ? TEXT("1") : TEXT("0"),
			GetCharacterMovement() ? static_cast<int32>(GetCharacterMovement()->MovementMode) : -1,
			*FormatCombatSkeletalDebugState(GetMesh())));
	PrepareVisualHandoffForCombatDeath();
	SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	StopCombatFire();
	ClearCombatTarget();
	RetireMassSourceAfterCombatReplacementEnded();
	bPassivePoliceCleanupLocomotionActive = false;
	ApplyCombatFacingMovementLock(false);
	bCombatDeathCleanupApplied = true;
	SetActorTickEnabled(false);
	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_STATE_CLEANUP_DONE actorTick=%s visualApplied=%s outfitApplied=%s controller=%s driverMesh={%s}"),
			IsActorTickEnabled() ? TEXT("1") : TEXT("0"),
			bVisualHandoffApplied ? TEXT("1") : TEXT("0"),
			(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0"),
			*GetNameSafe(GetController()),
			*FormatCombatSkeletalDebugState(GetMesh())));
}

void ACombatNPCCharacter::PrepareVisualHandoffForCombatDeath()
{
	USkeletalMeshComponent* DriverMesh = GetMesh();
	if (!DriverMesh)
	{
		AppendPoliceDismountDeathVisualLog(this, TEXT("DEATH_VISUAL_PREP_SKIPPED reason=MissingDriverMesh"));
		return;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_VISUAL_PREP_BEGIN outfitComponent=%s outfitApplied=%s visualSkeletalCount=%d driverMesh={%s}"),
			OutfitComponent ? TEXT("1") : TEXT("0"),
			(OutfitComponent && OutfitComponent->IsOutfitApplied()) ? TEXT("1") : TEXT("0"),
			VisualHandoffSkeletalMeshComponents.Num(),
			*FormatCombatSkeletalDebugState(DriverMesh)));

	DriverMesh->SetComponentTickEnabled(true);
	DriverMesh->bEnableUpdateRateOptimizations = false;
	DriverMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	bool bOutfitSlotsRequested = false;
	int32 OutfitRagdollStartedCount = 0;
	if (OutfitComponent && OutfitComponent->IsOutfitApplied())
	{
		OutfitComponent->SetForceAlwaysRefreshPose(true);
		OutfitRagdollStartedCount = OutfitComponent->StartOutfitDeathRagdoll(DriverMesh, GetVelocity());
		if (OutfitRagdollStartedCount <= 0)
		{
			OutfitComponent->BindSkeletalSlotsToLeaderPose(DriverMesh);
		}
		bOutfitSlotsRequested = true;
	}

	int32 BoundVisualHandoffMeshCount = 0;
	for (USkeletalMeshComponent* MeshComponent : VisualHandoffSkeletalMeshComponents)
	{
		if (!MeshComponent || MeshComponent == DriverMesh)
		{
			continue;
		}

		if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.0f);
		}

		MeshComponent->SetComponentTickEnabled(true);
		MeshComponent->bEnableUpdateRateOptimizations = false;
		MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		MeshComponent->SetLeaderPoseComponent(nullptr);
		MeshComponent->SetLeaderPoseComponent(DriverMesh, true);
		MeshComponent->AddTickPrerequisiteComponent(DriverMesh);
		++BoundVisualHandoffMeshCount;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("DEATH_VISUAL_PREP_END outfitBindRequested=%s outfitRagdollStarted=%d visualHandoffBound=%d driverMesh={%s}"),
			bOutfitSlotsRequested ? TEXT("1") : TEXT("0"),
			OutfitRagdollStartedCount,
			BoundVisualHandoffMeshCount,
			*FormatCombatSkeletalDebugState(DriverMesh)));
}

void ACombatNPCCharacter::ReleaseSemiAutoCombatFire()
{
	if (!IsCombatWeaponAutomatic())
	{
		StopCombatFire();
	}
}

void ACombatNPCCharacter::ApplyPendingWeaponDrawnWarning()
{
	if (!bPendingWeaponDrawnWarning)
	{
		return;
	}

	if (IsDead())
	{
		bPendingWeaponDrawnWarning = false;
		PendingWarningTargetActor = nullptr;
		return;
	}

	AActor* WarningTarget = PendingWarningTargetActor.Get();
	if (!IsValid(WarningTarget))
	{
		bPendingWeaponDrawnWarning = false;
		PendingWarningTargetActor = nullptr;
		return;
	}

	ACombatNPCController* CombatController = Cast<ACombatNPCController>(GetController());
	if (!CombatController)
	{
		return;
	}

	SetCombatTarget(WarningTarget);
	CombatController->BeginWeaponDrawnWarning(
		WarningTarget,
		PendingWarningStandDownSeconds,
		bPendingWarningReturnToMass);
	bPendingWeaponDrawnWarning = false;
	PendingWarningTargetActor = nullptr;
}

void ACombatNPCCharacter::ApplyCombatStatusWidgetSettings()
{
	if (!CombatStatusWidgetComponent)
	{
		return;
	}

	TSubclassOf<UUserWidget> ResolvedWidgetClass = CombatStatusWidgetClass;
	if (!ResolvedWidgetClass)
	{
		ResolvedWidgetClass = UCombatNPCStatusWidget::StaticClass();
	}
	CombatStatusWidgetComponent->SetWidgetClass(ResolvedWidgetClass);
	CombatStatusWidgetComponent->SetRelativeLocation(CombatStatusWidgetOffset);
	CombatStatusWidgetComponent->SetDrawAtDesiredSize(bCombatStatusWidgetDrawAtDesiredSize);
	CombatStatusWidgetComponent->SetDrawSize(CombatStatusWidgetDrawSize);
	CombatStatusWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACombatNPCCharacter::RefreshCombatStatusIndicator()
{
	if (!CombatStatusWidgetComponent)
	{
		return;
	}

	const bool bShowIndicator =
		bEnableCombatStatusWidget &&
		!IsDead() &&
		CombatStatusIndicatorState != ECombatNPCStatusIndicatorState::Hidden;
	CombatStatusWidgetComponent->SetVisibility(bShowIndicator, true);
	CombatStatusWidgetComponent->SetHiddenInGame(!bShowIndicator, true);

	UCombatNPCStatusWidget* StatusWidget = Cast<UCombatNPCStatusWidget>(CombatStatusWidgetComponent->GetWidget());
	if (!StatusWidget)
	{
		CombatStatusWidgetComponent->InitWidget();
		StatusWidget = Cast<UCombatNPCStatusWidget>(CombatStatusWidgetComponent->GetWidget());
	}

	if (StatusWidget)
	{
		StatusWidget->SetIndicatorState(CombatStatusIndicatorState);
	}
}

const UCombatNPCRoleProfileDataAsset* ACombatNPCCharacter::GetResolvedCombatRoleProfile() const
{
	return bUseCombatRoleProfile ? CombatRoleProfileAsset.Get() : nullptr;
}

ECombatNPCFireDiscipline ACombatNPCCharacter::ResolveCombatFireDisciplineFromProfileOrDefault() const
{
	if (const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile())
	{
		return RoleProfile->FireDiscipline;
	}

	return CombatFireDiscipline;
}

bool ACombatNPCCharacter::ShouldFireDisciplineOverrideWeaponFireMode() const
{
	if (const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile())
	{
		return RoleProfile->bFireDisciplineOverridesWeaponFireMode;
	}

	return bFireDisciplineOverridesWeaponFireMode;
}

EWeaponState ACombatNPCCharacter::GetResolvedCombatWeaponState() const
{
	if (const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile())
	{
		return RoleProfile->CombatWeaponState;
	}

	return CombatWeaponState;
}

int32 ACombatNPCCharacter::GetResolvedPreferredCombatWeaponSlotIndex() const
{
	if (const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile())
	{
		return RoleProfile->PreferredCombatWeaponSlotIndex;
	}

	return PreferredCombatWeaponSlotIndex;
}

float ACombatNPCCharacter::GetResolvedCombatFacingInterpSpeedDegrees() const
{
	if (const UCombatNPCRoleProfileDataAsset* RoleProfile = GetResolvedCombatRoleProfile())
	{
		return RoleProfile->CombatFacingInterpSpeedDegrees;
	}

	return CombatFacingInterpSpeedDegrees;
}

float ACombatNPCCharacter::GetResolvedCombatAimPitchInterpSpeedDegrees() const
{
	return CombatAimPitchInterpSpeedDegrees;
}

bool ACombatNPCCharacter::SelectWeaponSlotForCombat()
{
	if (!WeaponInventoryComponent)
	{
		return false;
	}

	const EWeaponState ResolvedCombatWeaponState = GetResolvedCombatWeaponState();
	const int32 ResolvedPreferredCombatWeaponSlotIndex = GetResolvedPreferredCombatWeaponSlotIndex();

	auto DoesSlotMatchState = [this, ResolvedCombatWeaponState](const int32 SlotIndex) -> bool
	{
		if (!WeaponInventoryComponent->WeaponSlots.IsValidIndex(SlotIndex))
		{
			return false;
		}

		const FWeaponSlotRuntimeData& SlotData = WeaponInventoryComponent->WeaponSlots[SlotIndex];
		return IsValid(SlotData.WeaponDefinition) && SlotData.WeaponDefinition->PresentationState == ResolvedCombatWeaponState;
	};

	if (DoesSlotMatchState(ResolvedPreferredCombatWeaponSlotIndex))
	{
		if (WeaponInventoryComponent->ActiveSlotIndex == ResolvedPreferredCombatWeaponSlotIndex)
		{
			return true;
		}

		if (WeaponInventoryComponent->SelectSlot(ResolvedPreferredCombatWeaponSlotIndex))
		{
			return true;
		}
	}

	for (int32 SlotIndex = 0; SlotIndex < WeaponInventoryComponent->WeaponSlots.Num(); ++SlotIndex)
	{
		if (!DoesSlotMatchState(SlotIndex))
		{
			continue;
		}

		if (WeaponInventoryComponent->ActiveSlotIndex == SlotIndex)
		{
			return true;
		}

		if (WeaponInventoryComponent->SelectSlot(SlotIndex))
		{
			return true;
		}
	}

	return WeaponInventoryComponent->HasActiveWeapon();
}
