#include "MyGame/PoliceV2/PoliceVehicleAgentComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Crime/CrimeTypes.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/Npc/Combat/CombatNPCVisualHandoffData.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"
#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "MyGame/PoliceV2/PoliceSquadBlackboardSubsystem.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace
{
constexpr float PoliceV2DismountFallbackHalfHeightCm = 96.0f;
constexpr float PoliceV2DismountSmallCorrectionMax2DCm = 85.0f;
constexpr float PoliceV2DismountSmallCorrectionMaxZCm = 65.0f;
constexpr float PoliceV2DismountRescueTeleportMax2DCm = 320.0f;
constexpr float PoliceV2DismountRescueTeleportMaxZCm = 240.0f;
constexpr float PoliceV2SirenRecoveryIntervalSeconds = 1.25f;
constexpr float PoliceV2SirenAudioRelevantDistanceCm = 18000.0f;

float PoliceV2RandomDelay(const float MinSeconds, const float MaxSeconds)
{
	const float ClampedMin = FMath::Max(0.0f, MinSeconds);
	const float ClampedMax = FMath::Max(ClampedMin, MaxSeconds);
	return FMath::FRandRange(ClampedMin, ClampedMax);
}

float PoliceV2GetSoundDurationOrFallback(USoundBase* Sound, const float FallbackSeconds)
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

double GPoliceV2PursuitRadioLockedUntilSeconds = -1000.0;
TWeakObjectPtr<UAudioComponent> GPoliceV2PursuitRadioAudioComponent;
TWeakObjectPtr<USoundBase> GPoliceV2LastPursuitRadioSound;

bool PoliceV2IsPursuitRadioGloballyBusy(const float CurrentTimeSeconds)
{
	if (GPoliceV2PursuitRadioAudioComponent.IsValid() && GPoliceV2PursuitRadioAudioComponent->IsPlaying())
	{
		return true;
	}

	if (static_cast<double>(CurrentTimeSeconds) < GPoliceV2PursuitRadioLockedUntilSeconds)
	{
		return true;
	}

	if (GPoliceV2PursuitRadioAudioComponent.IsValid() && !GPoliceV2PursuitRadioAudioComponent->IsPlaying())
	{
		GPoliceV2PursuitRadioAudioComponent.Reset();
	}

	return false;
}

FBox PoliceV2GetVehicleBodyBounds(const ACitySampleVehicleBase& Vehicle)
{
	if (const USkeletalMeshComponent* MeshComponent = Vehicle.GetMesh())
	{
		const FBox MeshBounds = MeshComponent->Bounds.GetBox();
		if (MeshBounds.IsValid)
		{
			return MeshBounds;
		}
	}

	return Vehicle.GetComponentsBoundingBox(false);
}

FVector PoliceV2GetClampedVehicleExtent(const FBox& VehicleBounds)
{
	if (!VehicleBounds.IsValid)
	{
		return FVector(220.0f, 100.0f, 85.0f);
	}

	const FVector RawExtent = VehicleBounds.GetExtent();
	return FVector(
		FMath::Clamp(RawExtent.X, 120.0f, 460.0f),
		FMath::Clamp(RawExtent.Y, 75.0f, 240.0f),
		FMath::Clamp(RawExtent.Z, 45.0f, 180.0f));
}

FString FormatPoliceAgentBool(const bool bValue)
{
	return bValue ? TEXT("1") : TEXT("0");
}

FString FormatPoliceAgentSkeletalDebugState(const USkeletalMeshComponent* MeshComponent)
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
		TEXT(" visible=") + FormatPoliceAgentBool(MeshComponent->IsVisible()) +
		TEXT(" tick=") + FormatPoliceAgentBool(MeshComponent->IsComponentTickEnabled()) +
		TEXT(" collision=") + FString::FromInt(static_cast<int32>(MeshComponent->GetCollisionEnabled())) +
		TEXT(" simPhysics=") + FormatPoliceAgentBool(MeshComponent->IsSimulatingPhysics()) +
		TEXT(" updateRateOpt=") + FormatPoliceAgentBool(MeshComponent->bEnableUpdateRateOptimizations);
}

void AppendPoliceDismountDeathVisualLog(const UObject* WorldContextObject, const FString& Message)
{
	const AActor* ContextActor = Cast<AActor>(WorldContextObject);
	const AActor* OwnerActor = ContextActor ? ContextActor : (WorldContextObject ? WorldContextObject->GetTypedOuter<AActor>() : nullptr);
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const FString Line = FString::Printf(
		TEXT("[%s] worldTime=%.3f actor=%s class=%s %s"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		World ? World->GetTimeSeconds() : 0.0f,
		*GetNameSafe(OwnerActor),
		OwnerActor ? *GetNameSafe(OwnerActor->GetClass()) : TEXT("None"),
		*Message);

	if (PoliceRuntimeValidationLogging::IsEnabled())
	{
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("PoliceDismountDeathVisual.log"), Line);
		return;
	}

#if !UE_BUILD_SHIPPING
	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("PoliceDismountDeathVisual.log"), Line);
#else
	(void)WorldContextObject;
	(void)Message;
#endif
}
}

UPoliceVehicleAgentComponent::UPoliceVehicleAgentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UPoliceVehicleAgentComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACitySampleVehicleBase* Vehicle = GetOwnerVehicle())
	{
		Vehicle->OnPlayerEnterVehicle.AddUniqueDynamic(this, &UPoliceVehicleAgentComponent::HandlePlayerEnterVehicle);
	}
}

void UPoliceVehicleAgentComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ACitySampleVehicleBase* Vehicle = GetOwnerVehicle())
	{
		Vehicle->OnPlayerEnterVehicle.RemoveDynamic(this, &UPoliceVehicleAgentComponent::HandlePlayerEnterVehicle);
	}

	SetEmergencyMode(false);
	ClearPendingDismountExitTransform();
	if (PursuitRadioChatterAudioComponent.IsValid())
	{
		PursuitRadioChatterAudioComponent->Stop();
	}
	if (GPoliceV2PursuitRadioAudioComponent.Get() == PursuitRadioChatterAudioComponent.Get())
	{
		GPoliceV2PursuitRadioAudioComponent.Reset();
	}
	PursuitRadioChatterAudioComponent.Reset();
	if (PoliceOfficerNPC && (bPoliceOfficerSeated || bPoliceDismountInProgress))
	{
		PoliceOfficerNPC->Destroy();
	}
	PoliceOfficerNPC = nullptr;
	Super::EndPlay(EndPlayReason);
}

void UPoliceVehicleAgentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bEmergencyModeEnabled)
	{
		UpdateEmergencyLights(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
		UpdateSirenPlaybackAvailability();
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	UpdatePursuitRadioChatter(CurrentTimeSeconds);
	UpdatePoliceDismount();
}

void UPoliceVehicleAgentComponent::ConfigurePoliceUnit(
	const EPolicePursuitV2UnitRole NewRole,
	const int32 NewWantedLevel,
	const bool bSpawnedByDirector)
{
	bIsPoliceVehicle = true;
	UnitRole = NewRole;
	WantedLevel = FMath::Clamp(NewWantedLevel, 0, 5);
	bWasSpawnedByDirector = bSpawnedByDirector;
	SetPoliceVehicleState(EPolicePursuitV2VehicleState::Dispatching);
	SetEmergencyMode(true);
	EnsureSeatedPoliceOfficer();
	PrimePursuitRadioChatter(GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f, TEXT("ConfigurePoliceUnit"));
}

void UPoliceVehicleAgentComponent::PrimePursuitRadioChatter(const float CurrentTimeSeconds, const FName Reason)
{
	(void)Reason;

	const float DesiredNextTimeSeconds = CurrentTimeSeconds + PoliceV2RandomDelay(0.35f, 1.25f);
	if (NextPursuitRadioChatterTimeSeconds < 0.0f || NextPursuitRadioChatterTimeSeconds > DesiredNextTimeSeconds)
	{
		NextPursuitRadioChatterTimeSeconds = DesiredNextTimeSeconds;
	}
}

bool UPoliceVehicleAgentComponent::HasAssignedPoliceOfficer() const
{
	return IsValid(PoliceOfficerNPC);
}

bool UPoliceVehicleAgentComponent::IsAssignedPoliceOfficerDead() const
{
	return IsValid(PoliceOfficerNPC) && PoliceOfficerNPC->IsDead();
}

void UPoliceVehicleAgentComponent::StopAssignedOfficerDismountVoice(const FName Reason)
{
	if (IsValid(PoliceOfficerNPC))
	{
		PoliceOfficerNPC->StopPoliceDismountCommandVoice(Reason);
	}
}

void UPoliceVehicleAgentComponent::SetSpawnLaneGraphInfo(const FPolicePursuitV2SpawnLaneGraphInfo& LaneGraphInfo)
{
	SpawnLaneGraphInfo = LaneGraphInfo;
	if (!SpawnLaneGraphInfo.IsValid())
	{
		SpawnLaneGraphInfo.Reset();
	}
}

void UPoliceVehicleAgentComponent::ClearSpawnLaneGraphInfo()
{
	SpawnLaneGraphInfo.Reset();
}

void UPoliceVehicleAgentComponent::SetPoliceVehicleState(const EPolicePursuitV2VehicleState NewState)
{
	if (VehicleState == NewState)
	{
		return;
	}

	VehicleState = NewState;
	UpdateMountedSearchEffects();
}

void UPoliceVehicleAgentComponent::SetEmergencyMode(const bool bEnabled)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	bEmergencyModeEnabled = bEnabled;

	if (!bEnabled)
	{
		UpdateBuiltInEmergencyComponents(false);
		if (SirenAudioComponent)
		{
			SirenAudioComponent->Stop();
			SirenAudioComponent->Deactivate();
		}
		bSirenPlaybackRequested = false;
		bSirenWasAudioRelevant = false;
		NextSirenRecoveryTimeSeconds = 0.0f;
		if (RedEmergencyLight)
		{
			RedEmergencyLight->SetIntensity(0.0f);
			RedEmergencyLight->Deactivate();
		}
		if (BlueEmergencyLight)
		{
			BlueEmergencyLight->SetIntensity(0.0f);
			BlueEmergencyLight->Deactivate();
		}
		UpdateMountedSearchEffects();
		return;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	bSirenWasAudioRelevant = GetOwner()
		? IsAudioRelevantAtLocation(GetOwner()->GetActorLocation(), PoliceV2SirenAudioRelevantDistanceCm)
		: true;
	NextSirenRecoveryTimeSeconds = CurrentTimeSeconds + PoliceV2SirenRecoveryIntervalSeconds;

	if (Settings && Settings->bEnableRuntimeEmergencyLights)
	{
		EnsureEmergencyLightComponents();
	}

	if (RedEmergencyLight)
	{
		RedEmergencyLight->Activate(true);
		RedEmergencyLight->SetVisibility(true, true);
		RedEmergencyLight->SetHiddenInGame(false, true);
	}
	if (BlueEmergencyLight)
	{
		BlueEmergencyLight->Activate(true);
		BlueEmergencyLight->SetVisibility(true, true);
		BlueEmergencyLight->SetHiddenInGame(false, true);
	}

	if (bSirenWasAudioRelevant)
	{
		StartSirenPlayback();
	}
	UpdateBuiltInEmergencyComponents(true);
	UpdateMountedSearchEffects();
}

void UPoliceVehicleAgentComponent::UpdateSirenPlaybackAvailability()
{
	if (!bEmergencyModeEnabled || bSirenPlaybackRequested)
	{
		return;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnableSirenAudio)
	{
		return;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (CurrentTimeSeconds < NextSirenRecoveryTimeSeconds)
	{
		return;
	}
	NextSirenRecoveryTimeSeconds = CurrentTimeSeconds + PoliceV2SirenRecoveryIntervalSeconds;

	AActor* Owner = GetOwner();
	const bool bAudioRelevant = Owner
		? IsAudioRelevantAtLocation(Owner->GetActorLocation(), PoliceV2SirenAudioRelevantDistanceCm)
		: true;
	bSirenWasAudioRelevant = bAudioRelevant;
	if (!bAudioRelevant)
	{
		return;
	}

	StartSirenPlayback();
}

bool UPoliceVehicleAgentComponent::StartSirenPlayback()
{
	if (!bEmergencyModeEnabled)
	{
		return false;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnableSirenAudio)
	{
		return false;
	}

	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return false;
	}

	if (!IsValid(SirenAudioComponent))
	{
		SirenAudioComponent = FindExistingSirenAudioComponent();
	}

	if (IsValid(SirenAudioComponent))
	{
		if (USoundBase* ComponentSound = SirenAudioComponent->GetSound())
		{
			if (USoundWave* SoundWave = Cast<USoundWave>(ComponentSound))
			{
				SoundWave->bLooping = true;
			}
		}

		SirenAudioComponent->Activate(true);
		if (!SirenAudioComponent->IsPlaying())
		{
			SirenAudioComponent->Play();
		}
		bSirenPlaybackRequested = true;
		return true;
	}

	USoundBase* ResolvedSiren = ResolveSirenSound();
	if (!ResolvedSiren)
	{
		return false;
	}

	SirenAudioComponent = UGameplayStatics::SpawnSoundAttached(
		ResolvedSiren,
		Owner->GetRootComponent(),
		NAME_None,
		FVector::ZeroVector,
		EAttachLocation::KeepRelativeOffset,
		true,
		1.0f,
		1.0f,
		0.0f,
		nullptr,
		nullptr,
		false);

	if (!IsValid(SirenAudioComponent))
	{
		return false;
	}

	bSirenPlaybackRequested = true;
	return true;
}

USoundBase* UPoliceVehicleAgentComponent::ResolveSirenSound() const
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	USoundBase* ResolvedSiren = SirenSound.LoadSynchronous();
	if (!ResolvedSiren && Settings)
	{
		ResolvedSiren = Settings->DefaultSirenSound.LoadSynchronous();
	}

	if (USoundWave* SoundWave = Cast<USoundWave>(ResolvedSiren))
	{
		SoundWave->bLooping = true;
	}

	return ResolvedSiren;
}

void UPoliceVehicleAgentComponent::HandlePlayerEnterVehicle()
{
	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	if (!Vehicle || !Vehicle->IsPossessedByPlayer() || !bIsPoliceVehicle || !bAllowPlayerTheftCrime)
	{
		return;
	}

	SubmitStolenVehicleCrime();
}

void UPoliceVehicleAgentComponent::SubmitStolenVehicleCrime()
{
	if (bStolenCrimeSubmitted)
	{
		return;
	}

	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	UWorld* World = GetWorld();
	UCrimeSubsystem* CrimeSubsystem = World ? World->GetSubsystem<UCrimeSubsystem>() : nullptr;
	if (!Vehicle || !CrimeSubsystem)
	{
		return;
	}

	bStolenCrimeSubmitted = true;
	SetPoliceVehicleState(EPolicePursuitV2VehicleState::PlayerStolen);
	SetEmergencyMode(true);

	FCrimeEvent CrimeEvent;
	CrimeEvent.Type = ECrimeEventType::PoliceVehicleStolen;
	CrimeEvent.InstigatorActor = Vehicle;
	CrimeEvent.VictimActor = Vehicle;
	CrimeEvent.Location = Vehicle->GetActorLocation();
	CrimeEvent.Severity = 1.0f;
	CrimeEvent.TimeSeconds = World->GetTimeSeconds();
	CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);

	if (UPoliceSquadBlackboardSubsystem* Blackboard = World->GetSubsystem<UPoliceSquadBlackboardSubsystem>())
	{
		Blackboard->SetStolenPoliceVehicleBeacon(Vehicle);
	}
}

void UPoliceVehicleAgentComponent::EnsureEmergencyLightComponents()
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return;
	}

	if (!RedEmergencyLight)
	{
		RedEmergencyLight = NewObject<UPointLightComponent>(Owner, TEXT("PoliceV2RedEmergencyLight"));
		RedEmergencyLight->SetupAttachment(Owner->GetRootComponent());
		RedEmergencyLight->SetRelativeLocation(FVector(35.0f, -55.0f, 145.0f));
		RedEmergencyLight->SetAttenuationRadius(850.0f);
		RedEmergencyLight->SetCastShadows(false);
		RedEmergencyLight->RegisterComponent();
		RedEmergencyLight->Activate(true);
	}

	if (!BlueEmergencyLight)
	{
		BlueEmergencyLight = NewObject<UPointLightComponent>(Owner, TEXT("PoliceV2BlueEmergencyLight"));
		BlueEmergencyLight->SetupAttachment(Owner->GetRootComponent());
		BlueEmergencyLight->SetRelativeLocation(FVector(35.0f, 55.0f, 145.0f));
		BlueEmergencyLight->SetAttenuationRadius(850.0f);
		BlueEmergencyLight->SetCastShadows(false);
		BlueEmergencyLight->RegisterComponent();
		BlueEmergencyLight->Activate(true);
	}
}

void UPoliceVehicleAgentComponent::UpdateEmergencyLights(const float CurrentTimeSeconds)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnableRuntimeEmergencyLights)
	{
		return;
	}

	const float BlinkRate = FMath::Max(0.1f, Settings->EmergencyLightBlinkRate);
	const bool bRedOn = FMath::Sin(CurrentTimeSeconds * BlinkRate * 2.0f * PI) >= 0.0f;
	const float Intensity = FMath::Max(0.0f, Settings->EmergencyLightIntensity);

	if (RedEmergencyLight)
	{
		RedEmergencyLight->SetLightColor(Settings->EmergencyLightRed);
		RedEmergencyLight->SetIntensity(bRedOn ? Intensity : Intensity * 0.15f);
	}

	if (BlueEmergencyLight)
	{
		BlueEmergencyLight->SetLightColor(Settings->EmergencyLightBlue);
		BlueEmergencyLight->SetIntensity(bRedOn ? Intensity * 0.15f : Intensity);
	}
}

void UPoliceVehicleAgentComponent::UpdateBuiltInEmergencyComponents(const bool bEnabled)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<UActorComponent*> Components;
	Owner->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (!IsBuiltInEmergencyComponent(Component))
		{
			continue;
		}

		if (UAudioComponent* AudioComponent = Cast<UAudioComponent>(Component))
		{
			if (!bEnabled)
			{
				AudioComponent->Stop();
			}
			continue;
		}

		if (bEnabled)
		{
			Component->Activate(true);
		}
		else
		{
			Component->Deactivate();
		}

		if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
		{
			SceneComponent->SetVisibility(bEnabled, true);
			SceneComponent->SetHiddenInGame(!bEnabled, true);
		}

	}
}

UAudioComponent* UPoliceVehicleAgentComponent::FindExistingSirenAudioComponent() const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UAudioComponent*> AudioComponents;
	Owner->GetComponents(AudioComponents);
	for (UAudioComponent* AudioComponent : AudioComponents)
	{
		if (!AudioComponent)
		{
			continue;
		}

		const FString ComponentName = AudioComponent->GetName().ToLower();
		if (ComponentName.Contains(TEXT("siren")))
		{
			return AudioComponent;
		}
	}

	return nullptr;
}

bool UPoliceVehicleAgentComponent::IsBuiltInEmergencyComponent(const UActorComponent* Component) const
{
	if (!Component || Component == SirenAudioComponent || Component == RedEmergencyLight || Component == BlueEmergencyLight)
	{
		return false;
	}

	const FString ComponentBlob = FString::Printf(TEXT("%s %s"), *Component->GetName(), *GetNameSafe(Component->GetClass())).ToLower();
	return ComponentBlob.Contains(TEXT("flashinglights")) ||
		ComponentBlob.Contains(TEXT("emergencylight")) ||
		ComponentBlob.Contains(TEXT("lightbar")) ||
		ComponentBlob.Contains(TEXT("siren"));
}

void UPoliceVehicleAgentComponent::UpdateMountedSearchEffects()
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	AActor* Owner = GetOwner();
	if (!Owner || !Settings || !Settings->bEnableMountedSearchEffects)
	{
		return;
	}

	const bool bEnableSearchEffects = bEmergencyModeEnabled && VehicleState == EPolicePursuitV2VehicleState::Searching;
	TArray<UActorComponent*> Components;
	Owner->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (!IsMountedSearchEffectComponent(Component))
		{
			continue;
		}

		SetMountedSearchEffectComponentEnabled(Component, bEnableSearchEffects);
	}
}

void UPoliceVehicleAgentComponent::UpdatePursuitRadioChatter(const float CurrentTimeSeconds)
{
	AActor* Owner = GetOwner();
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const bool bUseSettingsRadioAudio = PursuitRadioChatterSounds.Num() == 0 && Settings;
	const TArray<TSoftObjectPtr<USoundBase>>& EffectiveRadioSounds =
		bUseSettingsRadioAudio ? Settings->PursuitRadioChatterSounds : PursuitRadioChatterSounds;
	const bool bRadioStateAllowsPlayback =
		VehicleState == EPolicePursuitV2VehicleState::Dispatching ||
		VehicleState == EPolicePursuitV2VehicleState::Pursuing ||
		VehicleState == EPolicePursuitV2VehicleState::Searching;
	const bool bShouldPlayRadio =
		bEnablePursuitRadioChatter &&
		(!Settings || Settings->bEnablePursuitRadioChatter) &&
		bEmergencyModeEnabled &&
		WantedLevel > 0 &&
		bRadioStateAllowsPlayback &&
		EffectiveRadioSounds.Num() > 0 &&
		Owner != nullptr;

	if (!bShouldPlayRadio)
	{
		if (PursuitRadioChatterAudioComponent.IsValid() && PursuitRadioChatterAudioComponent->IsPlaying())
		{
			PursuitRadioChatterAudioComponent->Stop();
		}
		PursuitRadioChatterAudioComponent.Reset();
		NextPursuitRadioChatterTimeSeconds = -1.0f;
		return;
	}

	const float MaxAudibleDistance = bUseSettingsRadioAudio ? Settings->PursuitRadioChatterMaxAudibleDistance : PursuitRadioChatterMaxAudibleDistance;
	if (!IsAudioRelevantAtLocation(Owner->GetActorLocation(), MaxAudibleDistance))
	{
		return;
	}

	if (NextPursuitRadioChatterTimeSeconds < 0.0f)
	{
		ScheduleNextPursuitRadioChatter(CurrentTimeSeconds, true);
	}

	if (PursuitRadioChatterAudioComponent.IsValid() && PursuitRadioChatterAudioComponent->IsPlaying())
	{
		return;
	}

	if (CurrentTimeSeconds < NextPursuitRadioChatterTimeSeconds)
	{
		return;
	}

	const float GlobalMinGap = bUseSettingsRadioAudio ? Settings->PursuitRadioChatterGlobalMinGapSeconds : PursuitRadioChatterGlobalMinGapSeconds;
	if (PoliceV2IsPursuitRadioGloballyBusy(CurrentTimeSeconds))
	{
		NextPursuitRadioChatterTimeSeconds =
			FMath::Max(
				CurrentTimeSeconds + PoliceV2RandomDelay(0.35f, 1.0f),
				static_cast<float>(GPoliceV2PursuitRadioLockedUntilSeconds) + PoliceV2RandomDelay(0.1f, 0.75f));
		return;
	}

	USoundBase* ChatterSound = ResolveRandomPoliceSound(EffectiveRadioSounds, GPoliceV2LastPursuitRadioSound.Get());
	if (!ChatterSound || !Owner->GetRootComponent())
	{
		ScheduleNextPursuitRadioChatter(CurrentTimeSeconds);
		return;
	}

	PursuitRadioChatterAudioComponent = UGameplayStatics::SpawnSoundAttached(
		ChatterSound,
		Owner->GetRootComponent(),
		NAME_None,
		FVector::ZeroVector,
		EAttachLocation::KeepRelativeOffset,
		true,
		bUseSettingsRadioAudio ? Settings->PursuitRadioChatterVolumeMultiplier : PursuitRadioChatterVolumeMultiplier,
		bUseSettingsRadioAudio ? Settings->PursuitRadioChatterPitchMultiplier : PursuitRadioChatterPitchMultiplier);
	if (!PursuitRadioChatterAudioComponent.IsValid())
	{
		ScheduleNextPursuitRadioChatter(CurrentTimeSeconds);
		return;
	}

	const float Duration = PoliceV2GetSoundDurationOrFallback(ChatterSound, 4.0f);
	const float MinDelay = bUseSettingsRadioAudio ? Settings->PursuitRadioChatterMinDelaySeconds : PursuitRadioChatterMinDelaySeconds;
	const float MaxDelay = bUseSettingsRadioAudio ? Settings->PursuitRadioChatterMaxDelaySeconds : PursuitRadioChatterMaxDelaySeconds;
	NextPursuitRadioChatterTimeSeconds = CurrentTimeSeconds + Duration + PoliceV2RandomDelay(MinDelay, MaxDelay);
	GPoliceV2PursuitRadioAudioComponent = PursuitRadioChatterAudioComponent.Get();
	GPoliceV2LastPursuitRadioSound = ChatterSound;
	GPoliceV2PursuitRadioLockedUntilSeconds =
		static_cast<double>(CurrentTimeSeconds + Duration + FMath::Max(0.0f, GlobalMinGap));
}

void UPoliceVehicleAgentComponent::ScheduleNextPursuitRadioChatter(const float CurrentTimeSeconds, const bool bUseImmediateWindow)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const bool bUseSettingsRadioAudio = PursuitRadioChatterSounds.Num() == 0 && Settings;
	const float MinDelay = bUseImmediateWindow
		? 0.35f
		: (bUseSettingsRadioAudio ? Settings->PursuitRadioChatterMinDelaySeconds : PursuitRadioChatterMinDelaySeconds);
	const float MaxDelay = bUseImmediateWindow
		? 1.25f
		: (bUseSettingsRadioAudio ? Settings->PursuitRadioChatterMaxDelaySeconds : PursuitRadioChatterMaxDelaySeconds);
	NextPursuitRadioChatterTimeSeconds =
		CurrentTimeSeconds + PoliceV2RandomDelay(MinDelay, MaxDelay);
}

USoundBase* UPoliceVehicleAgentComponent::ResolveRandomPoliceSound(
	const TArray<TSoftObjectPtr<USoundBase>>& SoundPool,
	const USoundBase* AvoidSound) const
{
	if (SoundPool.Num() == 0)
	{
		return nullptr;
	}

	const int32 StartIndex = FMath::RandRange(0, SoundPool.Num() - 1);
	USoundBase* FirstLoadedSound = nullptr;
	for (int32 Offset = 0; Offset < SoundPool.Num(); ++Offset)
	{
		const int32 SoundIndex = (StartIndex + Offset) % SoundPool.Num();
		const TSoftObjectPtr<USoundBase>& SoundAsset = SoundPool[SoundIndex];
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

			if (LoadedSound != AvoidSound || SoundPool.Num() == 1)
			{
				return LoadedSound;
			}
		}
	}

	return FirstLoadedSound;
}

bool UPoliceVehicleAgentComponent::IsAudioRelevantAtLocation(const FVector& SourceLocation, const float MaxDistance) const
{
	if (MaxDistance <= 0.0f)
	{
		return true;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return true;
	}

	return FVector::DistSquared(SourceLocation, PlayerPawn->GetActorLocation()) <= FMath::Square(MaxDistance);
}

bool UPoliceVehicleAgentComponent::EnsureSeatedPoliceOfficer()
{
	if (bPoliceDismountCompleted || bPoliceDismountInProgress)
	{
		return PoliceOfficerNPC != nullptr;
	}

	if (PoliceOfficerNPC && bPoliceOfficerSeated)
	{
		return true;
	}

	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	if (!Vehicle)
	{
		return false;
	}

	if (APawn* ExistingOccupant = Vehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver))
	{
		if (ExistingOccupant == PoliceOfficerNPC)
		{
			bPoliceOfficerSeated = true;
			return true;
		}

		AppendDismountLog(FString::Printf(
			TEXT("SEAT_BLOCKED time=%.3f vehicle=%s occupant=%s"),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
			*GetNameSafe(Vehicle),
			*GetNameSafe(ExistingOccupant)));
		return false;
	}

	PoliceOfficerNPC = SpawnSeatedPoliceOfficer(*Vehicle);
	bPoliceOfficerSeated = PoliceOfficerNPC != nullptr;
	return bPoliceOfficerSeated;
}

bool UPoliceVehicleAgentComponent::RequestPoliceDismount(AActor* CombatTarget, FName Reason)
{
	if (bPoliceDismountCompleted)
	{
		return false;
	}

	if (bPoliceDismountInProgress)
	{
		return true;
	}

	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	if (!Vehicle || !EnsureSeatedPoliceOfficer() || !PoliceOfficerNPC)
	{
		return false;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const float MaxExitSpeed = Settings ? FMath::Max(0.0f, Settings->PoliceDismountMaxForwardSpeedCmPerSec) : 280.0f;
	const float AbsForwardSpeed = FMath::Abs(Vehicle->GetForwardSpeed());
	if (AbsForwardSpeed > MaxExitSpeed)
	{
		AppendDismountLog(FString::Printf(
			TEXT("REQUEST_BLOCKED time=%.3f vehicle=%s officer=%s reason=Speed speed=%.1f max=%.1f"),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
			*GetNameSafe(Vehicle),
			*GetNameSafe(PoliceOfficerNPC),
			AbsForwardSpeed,
			MaxExitSpeed));
		return false;
	}

	if (Reason.IsNone())
	{
		Reason = TEXT("ClosePursuit");
	}

	PendingDismountExitTransform = ResolvePoliceDismountFallbackTransform(*Vehicle, PoliceOfficerNPC.Get());
	bHasPendingDismountExitTransform = true;
	PoliceOfficerNPC->SetRuntimeVehicleExitInteractionTransform(PendingDismountExitTransform);

	StopSeatedLoopAnimation(*PoliceOfficerNPC, 0.12f);
	PendingDismountTarget = CombatTarget;
	PendingDismountReason = Reason;
	PoliceDismountStartTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	bPoliceDismountInProgress = true;
	bPoliceOfficerSeated = false;
	SetPoliceVehicleState(EPolicePursuitV2VehicleState::Dismounting);

	Vehicle->ApplyPolicePursuitVehicleInputs(0.0f, 1.0f, true, 0.0f, true);

	const bool bStartedAnimatedExit = PoliceOfficerNPC->BeginAnimatedVehicleExitFromVehicle(Vehicle, ECitySampleVehicleEntrySide::Driver);
	if (bStartedAnimatedExit)
	{
		Vehicle->PlayVehicleDoorExitMontage(ECitySampleVehicleEntrySide::Driver);
		AppendDismountLog(FString::Printf(
			TEXT("REQUEST_STARTED time=%.3f vehicle=%s officer=%s target=%s reason=%s speed=%.1f warpTarget=ExitInteraction plannedExit=%s"),
			PoliceDismountStartTimeSeconds,
			*GetNameSafe(Vehicle),
			*GetNameSafe(PoliceOfficerNPC),
			*GetNameSafe(CombatTarget),
			*Reason.ToString(),
			AbsForwardSpeed,
			*PendingDismountExitTransform.GetLocation().ToCompactString()));
		return true;
	}

	AppendDismountLog(FString::Printf(
		TEXT("REQUEST_FALLBACK time=%.3f vehicle=%s officer=%s target=%s reason=%s detail=AnimatedExitStartFailed"),
		PoliceDismountStartTimeSeconds,
		*GetNameSafe(Vehicle),
		*GetNameSafe(PoliceOfficerNPC),
		*GetNameSafe(CombatTarget),
		*Reason.ToString()));
	CompletePoliceDismountWithoutAnimation(*Vehicle, TEXT("AnimatedExitStartFailed"));
	return true;
}

void UPoliceVehicleAgentComponent::HandleOwnerVehicleExploded(const FVector& ExplosionOrigin, const FVector& ExplosionImpulse)
{
	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	ACombatNPCCharacter* Officer = PoliceOfficerNPC.Get();
	if (!Vehicle || !IsValid(Officer) || Officer->IsDead())
	{
		return;
	}

	const bool bSeatStillOwnedByOfficer = Vehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver) == Officer;
	const bool bOfficerStillVehicleOwned =
		bPoliceOfficerSeated ||
		bPoliceDismountInProgress ||
		bSeatStillOwnedByOfficer ||
		Officer->IsVehicleInteractionSeated();
	const bool bOfficerCloseToExplosion =
		FVector::DistSquared(Officer->GetActorLocation(), ExplosionOrigin) <= FMath::Square(650.0f);
	if (!bOfficerStillVehicleOwned && !bOfficerCloseToExplosion)
	{
		return;
	}

	StopSeatedLoopAnimation(*Officer, 0.0f);
	SetPoliceOfficerSeatedCollision(*Officer, false);
	Officer->SetVehicleDriverVisualHidden(false);
	Officer->SetActorEnableCollision(true);
	Officer->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

	FTransform ExplosionExitTransform;
	const bool bHasSafeExitTransform =
		Vehicle->ResolveSafeVehicleExitTransform(ECitySampleVehicleEntrySide::Driver, Officer, ExplosionExitTransform, true);
	if (!bHasSafeExitTransform)
	{
		const FVector AwayFromExplosion = (Officer->GetActorLocation() - ExplosionOrigin).GetSafeNormal2D();
		const FVector FallbackDirection = AwayFromExplosion.IsNearlyZero()
			? -Vehicle->GetActorForwardVector().GetSafeNormal2D()
			: AwayFromExplosion;
		ExplosionExitTransform = FTransform(
			FRotator(0.0f, Vehicle->GetActorRotation().Yaw, 0.0f),
			ExplosionOrigin + FallbackDirection * 240.0f + FVector::UpVector * 130.0f,
			FVector::OneVector);
	}
	Officer->SetActorTransform(ExplosionExitTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (UCharacterMovementComponent* MovementComponent = Officer->GetCharacterMovement())
	{
		MovementComponent->StopMovementImmediately();
	}

	if (bSeatStillOwnedByOfficer)
	{
		Vehicle->SetSeatOccupant(ECitySampleVehicleSeat::Driver, nullptr);
	}
	Officer->FinalizeAnimatedVehicleExit(Vehicle);

	bPoliceOfficerSeated = false;
	bPoliceDismountInProgress = false;
	bPoliceDismountCompleted = true;
	PendingDismountTarget.Reset();
	PendingDismountReason = NAME_None;
	PoliceDismountStartTimeSeconds = -1000.0f;
	ClearPendingDismountExitTransform();

	FVector FatalImpulse = ExplosionImpulse;
	if (FatalImpulse.IsNearlyZero())
	{
		FatalImpulse = (Officer->GetActorLocation() - ExplosionOrigin).GetSafeNormal() * 450.0f;
		FatalImpulse.Z += 260.0f;
	}

	FHitResult ImpactHit;
	ImpactHit.TraceStart = ExplosionOrigin;
	ImpactHit.TraceEnd = Officer->GetActorLocation();
	ImpactHit.Location = Officer->GetActorLocation();
	ImpactHit.ImpactPoint = Officer->GetActorLocation();
	ImpactHit.Normal = -FatalImpulse.GetSafeNormal();
	ImpactHit.ImpactNormal = ImpactHit.Normal;

	Officer->ApplyVehicleImpactDamage(
		100000.0f,
		ImpactHit,
		FatalImpulse,
		Vehicle->GetController(),
		Vehicle,
		true,
		true,
		false,
		0.0f);

	AppendDismountLog(FString::Printf(
		TEXT("OWNER_EXPLOSION_OFFICER_FATAL time=%.3f vehicle=%s officer=%s stillVehicleOwned=%d close=%d safeExit=%d impulse=%s"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*GetNameSafe(Vehicle),
		*GetNameSafe(Officer),
		bOfficerStillVehicleOwned ? 1 : 0,
		bOfficerCloseToExplosion ? 1 : 0,
		bHasSafeExitTransform ? 1 : 0,
		*FatalImpulse.ToCompactString()));
}

void UPoliceVehicleAgentComponent::UpdatePoliceDismount()
{
	if (!bPoliceDismountInProgress)
	{
		return;
	}

	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	ACombatNPCCharacter* Officer = PoliceOfficerNPC.Get();
	if (!Vehicle || !Officer)
	{
		bPoliceDismountInProgress = false;
		ClearPendingDismountExitTransform();
		return;
	}

	if (Vehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver) != Officer || !Officer->IsVehicleInteractionSeated())
	{
		CompletePoliceDismount(*Officer, PendingDismountTarget.Get(), PendingDismountReason);
		return;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const float TimeoutSeconds = Settings ? FMath::Max(0.25f, Settings->PoliceDismountAnimationTimeoutSeconds) : 7.0f;
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (CurrentTimeSeconds - PoliceDismountStartTimeSeconds > TimeoutSeconds)
	{
		AppendDismountLog(FString::Printf(
			TEXT("REQUEST_TIMEOUT time=%.3f vehicle=%s officer=%s elapsed=%.2f timeout=%.2f"),
			CurrentTimeSeconds,
			*GetNameSafe(Vehicle),
			*GetNameSafe(Officer),
			CurrentTimeSeconds - PoliceDismountStartTimeSeconds,
			TimeoutSeconds));
		CompletePoliceDismountWithoutAnimation(*Vehicle, TEXT("AnimatedExitTimeout"));
	}
}

ACombatNPCCharacter* UPoliceVehicleAgentComponent::SpawnSeatedPoliceOfficer(ACitySampleVehicleBase& Vehicle)
{
	UWorld* World = GetWorld();
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!World || !Settings)
	{
		return nullptr;
	}

	TSubclassOf<ACombatNPCCharacter> CombatClass = Settings->DefaultPoliceCombatClass.LoadSynchronous();
	if (!CombatClass)
	{
		AppendDismountLog(FString::Printf(
			TEXT("SEAT_SPAWN_FAILED time=%.3f vehicle=%s reason=MissingCombatClass"),
			World->GetTimeSeconds(),
			*GetNameSafe(&Vehicle)));
		return nullptr;
	}

	USceneComponent* const SeatPoint = Vehicle.GetVehicleSeatPoint(ECitySampleVehicleEntrySide::Driver);
	const FTransform SeatTransform = SeatPoint ? SeatPoint->GetComponentTransform() : Vehicle.GetActorTransform();

	ACombatNPCCharacter* Officer = World->SpawnActorDeferred<ACombatNPCCharacter>(
		CombatClass,
		SeatTransform,
		&Vehicle,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Officer)
	{
		AppendDismountLog(FString::Printf(
			TEXT("SEAT_SPAWN_FAILED time=%.3f vehicle=%s reason=SpawnActorDeferred"),
			World->GetTimeSeconds(),
			*GetNameSafe(&Vehicle)));
		return nullptr;
	}

	Officer->AutoPossessAI = EAutoPossessAI::Disabled;
	Officer->FinishSpawning(SeatTransform);

	if (UAnimMontage* ExitMontage = Settings->DefaultPoliceDriverExitMontage.LoadSynchronous())
	{
		Officer->SetRuntimeDriverExitVehicleMontage(ExitMontage);
	}

	const int32 OutfitSeed = BuildPoliceDismountOutfitSeed(Vehicle, TEXT("SeatSpawn"));
	ApplyOptionalDismountOutfit(*Officer, OutfitSeed);

	if (!Officer->InitializeSeatedVehicleInteraction(&Vehicle, ECitySampleVehicleEntrySide::Driver))
	{
		AppendDismountLog(FString::Printf(
			TEXT("SEAT_SPAWN_FAILED time=%.3f vehicle=%s officer=%s reason=InitializeSeat"),
			World->GetTimeSeconds(),
			*GetNameSafe(&Vehicle),
			*GetNameSafe(Officer)));
		Officer->Destroy();
		return nullptr;
	}

	Vehicle.SetSeatOccupant(ECitySampleVehicleSeat::Driver, Officer);
	SetPoliceOfficerSeatedCollision(*Officer, true);
	PlaySeatedLoopAnimation(*Officer);

	AppendDismountLog(FString::Printf(
		TEXT("SEAT_SPAWNED time=%.3f vehicle=%s officer=%s role=%d wanted=%d outfitSeed=%d"),
		World->GetTimeSeconds(),
		*GetNameSafe(&Vehicle),
		*GetNameSafe(Officer),
		static_cast<int32>(UnitRole),
		WantedLevel,
		OutfitSeed));
	return Officer;
}

void UPoliceVehicleAgentComponent::PlaySeatedLoopAnimation(ACombatNPCCharacter& Officer)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	UAnimSequenceBase* LoopAnimation = Settings ? Settings->DefaultPoliceSeatedLoopAnimation.LoadSynchronous() : nullptr;
	UAnimInstance* AnimInstance = Officer.GetMesh() ? Officer.GetMesh()->GetAnimInstance() : nullptr;
	if (!LoopAnimation || !AnimInstance)
	{
		AppendDismountLog(FString::Printf(
			TEXT("SEAT_LOOP_SKIPPED time=%.3f officer=%s animation=%s animInstance=%s"),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
			*GetNameSafe(&Officer),
			*GetNameSafe(LoopAnimation),
			*GetNameSafe(AnimInstance)));
		return;
	}

	const FName SlotName = Settings && !Settings->PoliceSeatedLoopSlotName.IsNone()
		? Settings->PoliceSeatedLoopSlotName
		: FName(TEXT("DefaultSlot"));
	ActiveSeatedLoopMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(
		LoopAnimation,
		SlotName,
		0.15f,
		0.15f,
		1.0f,
		9999);

	AppendDismountLog(FString::Printf(
		TEXT("SEAT_LOOP_STARTED time=%.3f officer=%s animation=%s slot=%s montage=%s"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*GetNameSafe(&Officer),
		*GetNameSafe(LoopAnimation),
		*SlotName.ToString(),
		*GetNameSafe(ActiveSeatedLoopMontage)));
}

void UPoliceVehicleAgentComponent::StopSeatedLoopAnimation(ACombatNPCCharacter& Officer, const float BlendOutSeconds)
{
	if (!ActiveSeatedLoopMontage)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = Officer.GetMesh() ? Officer.GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->Montage_Stop(FMath::Max(0.0f, BlendOutSeconds), ActiveSeatedLoopMontage);
	}
	ActiveSeatedLoopMontage = nullptr;
}

void UPoliceVehicleAgentComponent::CompletePoliceDismount(ACombatNPCCharacter& Officer, AActor* CombatTarget, const FName Reason)
{
	ACitySampleVehicleBase* const OwnerVehicle = GetOwnerVehicle();
	bool bFireAuthorized = false;

	bPoliceDismountInProgress = false;
	bPoliceDismountCompleted = true;
	bPoliceOfficerSeated = false;
	PendingDismountTarget.Reset();
	PendingDismountReason = NAME_None;
	PoliceDismountStartTimeSeconds = -1000.0f;

	SetPoliceOfficerSeatedCollision(Officer, false);
	EnsureOfficerDismountClearance(Officer, OwnerVehicle);
	Officer.SetActorEnableCollision(true);
	if (Officer.GetController() == nullptr)
	{
		Officer.SpawnDefaultController();
	}

	if (IsValid(CombatTarget))
	{
		bFireAuthorized = Officer.AuthorizeCombatFire(CombatTarget, CombatTarget->GetActorLocation(), Reason);
		if (!bFireAuthorized)
		{
			Officer.SetCombatTarget(CombatTarget);
		}
	}
	Officer.EquipCombatWeapon();

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const bool bUseSettingsVoiceAudio = DismountCommandVoiceLineSounds.Num() == 0 && Settings;
	const TArray<TSoftObjectPtr<USoundBase>>& EffectiveVoiceSounds =
		bUseSettingsVoiceAudio ? Settings->DismountCommandVoiceLineSounds : DismountCommandVoiceLineSounds;
	const bool bVoiceEnabled =
		bEnableDismountCommandVoiceLines &&
		(!Settings || Settings->bEnableDismountCommandVoiceLines);

	Officer.StartPoliceDismountCommandVoiceLines(
		CombatTarget,
		EffectiveVoiceSounds,
		bVoiceEnabled,
		bUseSettingsVoiceAudio ? Settings->DismountCommandInitialMinDelaySeconds : DismountCommandInitialMinDelaySeconds,
		bUseSettingsVoiceAudio ? Settings->DismountCommandInitialMaxDelaySeconds : DismountCommandInitialMaxDelaySeconds,
		bUseSettingsVoiceAudio ? Settings->DismountCommandRepeatMinDelaySeconds : DismountCommandRepeatMinDelaySeconds,
		bUseSettingsVoiceAudio ? Settings->DismountCommandRepeatMaxDelaySeconds : DismountCommandRepeatMaxDelaySeconds,
		bUseSettingsVoiceAudio ? Settings->DismountCommandGlobalMinGapSeconds : DismountCommandGlobalMinGapSeconds,
		bUseSettingsVoiceAudio ? Settings->DismountCommandMaxAudibleDistance : DismountCommandMaxAudibleDistance,
		bUseSettingsVoiceAudio ? Settings->DismountCommandVolumeMultiplier : DismountCommandVolumeMultiplier,
		bUseSettingsVoiceAudio ? Settings->DismountCommandPitchMultiplier : DismountCommandPitchMultiplier,
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);

	AppendPoliceDismountDeathVisualLog(
		&Officer,
		FString::Printf(
			TEXT("DISMOUNT_COMPLETE vehicle=%s target=%s reason=%s controller=%s fireAuthorized=%s collision=%s driverMesh={%s}"),
			*GetNameSafe(OwnerVehicle),
			*GetNameSafe(CombatTarget),
			*Reason.ToString(),
			*GetNameSafe(Officer.GetController()),
			bFireAuthorized ? TEXT("1") : TEXT("0"),
			Officer.GetActorEnableCollision() ? TEXT("1") : TEXT("0"),
			*FormatPoliceAgentSkeletalDebugState(Officer.GetMesh())));

	AppendDismountLog(FString::Printf(
		TEXT("COMPLETE time=%.3f vehicle=%s officer=%s target=%s reason=%s controller=%s fireAuthorized=%d"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*GetNameSafe(OwnerVehicle),
		*GetNameSafe(&Officer),
		*GetNameSafe(CombatTarget),
		*Reason.ToString(),
		*GetNameSafe(Officer.GetController()),
		bFireAuthorized ? 1 : 0));

	if (Officer.GetController() == nullptr || !bFireAuthorized)
	{
		AppendDismountLog(FString::Printf(
			TEXT("COMPLETE_ATTENTION time=%.3f vehicle=%s officer=%s target=%s reason=%s missingController=%d fireAuthorized=%d"),
			GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
			*GetNameSafe(OwnerVehicle),
			*GetNameSafe(&Officer),
			*GetNameSafe(CombatTarget),
			*Reason.ToString(),
			Officer.GetController() == nullptr ? 1 : 0,
			bFireAuthorized ? 1 : 0));
	}

	ClearPendingDismountExitTransform();
}

void UPoliceVehicleAgentComponent::CompletePoliceDismountWithoutAnimation(ACitySampleVehicleBase& Vehicle, const FName Reason)
{
	ACombatNPCCharacter* Officer = PoliceOfficerNPC.Get();
	if (!Officer)
	{
		bPoliceDismountInProgress = false;
		return;
	}

	StopSeatedLoopAnimation(*Officer, 0.05f);
	const FTransform FallbackTransform = ResolvePlannedPoliceDismountTransform(Vehicle, Officer);
	Officer->SetActorTransform(FallbackTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Vehicle.SetSeatOccupant(ECitySampleVehicleSeat::Driver, nullptr);
	Officer->FinalizeAnimatedVehicleExit(&Vehicle);
	CompletePoliceDismount(*Officer, PendingDismountTarget.Get(), Reason);
}

FTransform UPoliceVehicleAgentComponent::ResolvePoliceDismountFallbackTransform(
	const ACitySampleVehicleBase& Vehicle,
	const ACombatNPCCharacter* Officer) const
{
	const FVector VehicleLocation = Vehicle.GetActorLocation();
	const FVector VehicleForward = Vehicle.GetActorForwardVector().GetSafeNormal2D();
	FVector OutwardVector = -Vehicle.GetActorRightVector().GetSafeNormal2D();
	if (OutwardVector.IsNearlyZero())
	{
		OutwardVector = FVector::RightVector;
	}

	const FBox VehicleBodyBounds = PoliceV2GetVehicleBodyBounds(Vehicle);
	const FVector VehicleExtent = PoliceV2GetClampedVehicleExtent(VehicleBodyBounds);
	const float SideOffset = FMath::Max(220.0f, VehicleExtent.Y + 115.0f);
	const float ForwardOffset = VehicleForward.IsNearlyZero() ? 0.0f : -40.0f;

	FVector ExitLocation = VehicleLocation + OutwardVector * SideOffset + VehicleForward * ForwardOffset;
	FRotator ExitRotation(0.0f, OutwardVector.ToOrientationRotator().Yaw, 0.0f);
	if (const USceneComponent* ExitPoint = Vehicle.GetVehicleExitInteractionPoint(ECitySampleVehicleEntrySide::Driver))
	{
		const FVector PointLocation = ExitPoint->GetComponentLocation();
		ExitLocation.X = PointLocation.X;
		ExitLocation.Y = PointLocation.Y;
		ExitRotation = ExitPoint->GetComponentRotation();
		ExitRotation.Pitch = 0.0f;
		ExitRotation.Roll = 0.0f;
	}

	float CapsuleHalfHeight = PoliceV2DismountFallbackHalfHeightCm;
	if (Officer)
	{
		if (const UCapsuleComponent* CapsuleComponent = Officer->GetCapsuleComponent())
		{
			CapsuleHalfHeight = FMath::Max(40.0f, CapsuleComponent->GetScaledCapsuleHalfHeight());
		}
	}

	ExitLocation.Z = VehicleLocation.Z + CapsuleHalfHeight;

	if (UWorld* World = GetWorld())
	{
		FHitResult GroundHit;
		FCollisionQueryParams GroundQueryParams(SCENE_QUERY_STAT(PoliceV2DismountGroundTrace), false, &Vehicle);
		if (Officer)
		{
			GroundQueryParams.AddIgnoredActor(Officer);
		}
		const float TraceReferenceZ = VehicleBodyBounds.IsValid ? VehicleBodyBounds.GetCenter().Z : VehicleLocation.Z;
		const FVector TraceStart(ExitLocation.X, ExitLocation.Y, TraceReferenceZ + VehicleExtent.Z + 360.0f);
		const FVector TraceEnd(ExitLocation.X, ExitLocation.Y, TraceReferenceZ - 1200.0f);
		if (World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, GroundQueryParams))
		{
			ExitLocation.Z = GroundHit.Location.Z + CapsuleHalfHeight;
		}
	}

	return FTransform(ExitRotation, ExitLocation, FVector::OneVector);
}

FTransform UPoliceVehicleAgentComponent::ResolvePlannedPoliceDismountTransform(
	const ACitySampleVehicleBase& Vehicle,
	const ACombatNPCCharacter* Officer) const
{
	return bHasPendingDismountExitTransform
		? PendingDismountExitTransform
		: ResolvePoliceDismountFallbackTransform(Vehicle, Officer);
}

void UPoliceVehicleAgentComponent::ClearPendingDismountExitTransform()
{
	if (PoliceOfficerNPC)
	{
		PoliceOfficerNPC->ClearRuntimeVehicleExitInteractionTransform();
	}

	PendingDismountExitTransform = FTransform::Identity;
	bHasPendingDismountExitTransform = false;
}

int32 UPoliceVehicleAgentComponent::BuildPoliceDismountOutfitSeed(const ACitySampleVehicleBase& Vehicle, const FName Reason) const
{
	uint32 Seed = GetTypeHash(Vehicle.GetFName());
	Seed = HashCombine(Seed, GetTypeHash(Reason));
	Seed = HashCombine(Seed, static_cast<uint32>(FMath::Max(0, WantedLevel)));
	Seed = HashCombine(Seed, static_cast<uint32>(static_cast<uint8>(UnitRole)));
	return static_cast<int32>(Seed & 0x7fffffff);
}

void UPoliceVehicleAgentComponent::ApplyOptionalDismountOutfit(ACombatNPCCharacter& Officer, const int32 Seed) const
{
	UNPCOutfitSetDataAsset* OutfitSet = ResolvePoliceDismountOutfitSet();
	if (!OutfitSet)
	{
		AppendPoliceDismountDeathVisualLog(
			&Officer,
			FString::Printf(
				TEXT("OUTFIT_ASSIGN_SKIPPED reason=MissingOutfitSet seed=%d vehicle=%s driverMesh={%s}"),
				Seed,
				*GetNameSafe(GetOwnerVehicle()),
				*FormatPoliceAgentSkeletalDebugState(Officer.GetMesh())));
		return;
	}

	FCombatNPCVisualHandoffData HandoffData;
	HandoffData.SourceActor = &Officer;
	HandoffData.WorldTransform = Officer.GetActorTransform();
	HandoffData.VisualMode = ENPCVisualMode::OutfitSet;
	HandoffData.OutfitSet = OutfitSet;
	HandoffData.AppearanceSeed = Seed;
	HandoffData.bHideSourceActorAfterApply = false;
	const bool bApplied = Officer.ApplyVisualHandoff(HandoffData);
	AppendPoliceDismountDeathVisualLog(
		&Officer,
		FString::Printf(
			TEXT("OUTFIT_ASSIGN vehicle=%s outfitSet=%s seed=%d result=%s driverMesh={%s}"),
			*GetNameSafe(GetOwnerVehicle()),
			*OutfitSet->GetPathName(),
			Seed,
			bApplied ? TEXT("applied") : TEXT("failed"),
			*FormatPoliceAgentSkeletalDebugState(Officer.GetMesh())));
}

UNPCOutfitSetDataAsset* UPoliceVehicleAgentComponent::ResolvePoliceDismountOutfitSet() const
{
	if (UNPCOutfitSetDataAsset* OverrideOutfitSet = PoliceDismountOutfitSetOverride.LoadSynchronous())
	{
		return OverrideOutfitSet;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	return Settings ? Settings->PoliceDismountOutfitSet.LoadSynchronous() : nullptr;
}

void UPoliceVehicleAgentComponent::SetPoliceOfficerSeatedCollision(ACombatNPCCharacter& Officer, const bool bSeated)
{
	if (!bSeated)
	{
		Officer.SetActorEnableCollision(true);
		for (const FPoliceOfficerPrimitiveCollisionState& CollisionState : PoliceOfficerSeatedCollisionStates)
		{
			UPrimitiveComponent* PrimitiveComponent = CollisionState.Component.Get();
			if (!PrimitiveComponent)
			{
				continue;
			}

			PrimitiveComponent->SetCollisionEnabled(CollisionState.CollisionEnabled);
			PrimitiveComponent->SetGenerateOverlapEvents(CollisionState.bGenerateOverlapEvents);
		}
		PoliceOfficerSeatedCollisionStates.Reset();
		return;
	}

	Officer.SetActorEnableCollision(false);
	PoliceOfficerSeatedCollisionStates.Reset();

	const UCapsuleComponent* CapsuleComponent = Officer.GetCapsuleComponent();
	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Officer.GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent || PrimitiveComponent == CapsuleComponent)
		{
			continue;
		}

		FPoliceOfficerPrimitiveCollisionState& CollisionState = PoliceOfficerSeatedCollisionStates.AddDefaulted_GetRef();
		CollisionState.Component = PrimitiveComponent;
		CollisionState.CollisionEnabled = PrimitiveComponent->GetCollisionEnabled();
		CollisionState.bGenerateOverlapEvents = PrimitiveComponent->GetGenerateOverlapEvents();

		PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PrimitiveComponent->SetGenerateOverlapEvents(false);
	}
}

void UPoliceVehicleAgentComponent::EnsureOfficerDismountClearance(ACombatNPCCharacter& Officer, const ACitySampleVehicleBase* Vehicle) const
{
	if (!Vehicle)
	{
		return;
	}

	const FBox VehicleBodyBounds = PoliceV2GetVehicleBodyBounds(*Vehicle);
	if (!VehicleBodyBounds.IsValid)
	{
		return;
	}

	const FVector OfficerLocation = Officer.GetActorLocation();
	const bool bInsideVehicleBodyXY =
		OfficerLocation.X >= VehicleBodyBounds.Min.X && OfficerLocation.X <= VehicleBodyBounds.Max.X &&
		OfficerLocation.Y >= VehicleBodyBounds.Min.Y && OfficerLocation.Y <= VehicleBodyBounds.Max.Y;
	const bool bBelowVehicleBody = OfficerLocation.Z < VehicleBodyBounds.Min.Z + 30.0f;
	const bool bStillInsideVehicleBody = bInsideVehicleBodyXY && OfficerLocation.Z <= VehicleBodyBounds.Max.Z + 40.0f;
	if (!bBelowVehicleBody && !bStillInsideVehicleBody)
	{
		return;
	}

	const FTransform SafeExitTransform = ResolvePlannedPoliceDismountTransform(*Vehicle, &Officer);
	const FVector SafeExitLocation = SafeExitTransform.GetLocation();
	const float Correction2D = FVector::Dist2D(OfficerLocation, SafeExitLocation);
	const float CorrectionZ = FMath::Abs(OfficerLocation.Z - SafeExitLocation.Z);
	const bool bSmallCorrection =
		Correction2D <= PoliceV2DismountSmallCorrectionMax2DCm &&
		CorrectionZ <= PoliceV2DismountSmallCorrectionMaxZCm;
	const bool bRescueCorrection =
		Correction2D <= PoliceV2DismountRescueTeleportMax2DCm &&
		CorrectionZ <= PoliceV2DismountRescueTeleportMaxZCm;

	if (bSmallCorrection || bRescueCorrection)
	{
		Officer.SetActorTransform(SafeExitTransform, false, nullptr, ETeleportType::TeleportPhysics);
	}

	AppendDismountLog(FString::Printf(
		TEXT("CLEARANCE_%s time=%.3f vehicle=%s officer=%s insideBodyXY=%d belowBody=%d oldLocation=%s plannedLocation=%s correction2D=%.1f correctionZ=%.1f pendingPlan=%d"),
		bSmallCorrection ? TEXT("SMALL_CORRECTED") : (bRescueCorrection ? TEXT("RESCUE_CORRECTED") : TEXT("LARGE_SKIPPED")),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*GetNameSafe(Vehicle),
		*GetNameSafe(&Officer),
		bInsideVehicleBodyXY ? 1 : 0,
		bBelowVehicleBody ? 1 : 0,
		*OfficerLocation.ToCompactString(),
		*SafeExitLocation.ToCompactString(),
		Correction2D,
		CorrectionZ,
		bHasPendingDismountExitTransform ? 1 : 0));
}

void UPoliceVehicleAgentComponent::AppendDismountLog(const FString& Line) const
{
	if (PoliceRuntimeValidationLogging::IsEnabled())
	{
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("police_v2_dismount.log"), Line);
		return;
	}

#if !UE_BUILD_SHIPPING
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnableVehicleTelemetryFileLog)
	{
		return;
	}

	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("police_v2_dismount.log"), Line);
#else
	(void)Line;
#endif
}

bool UPoliceVehicleAgentComponent::IsMountedSearchEffectComponent(const UActorComponent* Component) const
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Component || !Settings || Settings->MountedSearchEffectNameTokens.Num() == 0)
	{
		return false;
	}

	const FString ComponentBlob = FString::Printf(TEXT("%s %s"), *Component->GetName(), *GetNameSafe(Component->GetClass())).ToLower();
	for (const FName TokenName : Settings->MountedSearchEffectNameTokens)
	{
		if (TokenName.IsNone())
		{
			continue;
		}

		if (Component->ComponentHasTag(TokenName))
		{
			return true;
		}

		const FString Token = TokenName.ToString().ToLower();
		if (!Token.IsEmpty() && ComponentBlob.Contains(Token))
		{
			return true;
		}
	}

	return false;
}

void UPoliceVehicleAgentComponent::SetMountedSearchEffectComponentEnabled(UActorComponent* Component, const bool bEnabled) const
{
	if (!Component || Component == SirenAudioComponent || Component == RedEmergencyLight || Component == BlueEmergencyLight)
	{
		return;
	}

	if (bEnabled)
	{
		Component->Activate(true);
	}
	else
	{
		Component->Deactivate();
	}

	if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
	{
		SceneComponent->SetVisibility(bEnabled, true);
		SceneComponent->SetHiddenInGame(!bEnabled, true);
	}
}

ACitySampleVehicleBase* UPoliceVehicleAgentComponent::GetOwnerVehicle() const
{
	return Cast<ACitySampleVehicleBase>(GetOwner());
}
