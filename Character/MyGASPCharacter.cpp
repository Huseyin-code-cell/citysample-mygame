#include "MyGame/Character/MyGASPCharacter.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CitySample.h"
#include "Components/CapsuleComponent.h"
#include "Components/GASPTraversalComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/DamageEvents.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "MotionWarpingComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "MyGame/Character/MyGASPCharacterMovementComponent.h"
#include "MyGame/Data/MyGameRuntimeFXDataAssets.h"
#include "MyGame/Data/MyGameRuntimeFXSettings.h"
#include "MyGame/Character/MyGamePlayerController.h"
#include "MyGame/Cheat/CheatAliasComponent.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Components/WeaponStateComponent.h"
#include "MyGame/Weapon/Actors/DroppedWeaponActor.h"
#include "MyGame/Weapon/Components/MineThrowComponent.h"
#include "MyGame/Weapon/Components/WeaponFireComponent.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "MyGame/Vehicle/VehicleInteractionDebug.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Types/TagTypes.h"
#include "UObject/UnrealType.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "Vehicles/DrivableVehicleComponent.h"

namespace MyGASPCharacterPaths
{
	static constexpr TCHAR DefaultOverlayTable[] = TEXT("/GASP/GASP/Blueprints/Instances/CHT_OverlayData.CHT_OverlayData");
	static constexpr TCHAR DefaultPoseTable[] = TEXT("/GASP/GASP/Blueprints/Instances/CHT_PoseData.CHT_PoseData");
	static constexpr TCHAR DefaultTraversalChooserTable[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Animations/Traversal/CHT_TraversalAnims.CHT_TraversalAnims");
	static constexpr TCHAR DefaultMainAnimClass[] = TEXT("/GASP/GASP/Blueprints/ABP_GASP_Character.ABP_GASP_Character_C");
	static constexpr TCHAR DefaultPostProcessAnimClass[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Rigs/ABP_UEFN_Mannequin_PostProcess.ABP_UEFN_Mannequin_PostProcess_C");
	static constexpr TCHAR DefaultPhysicsAsset[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Rigs/PA_UEFN_Mannequin.PA_UEFN_Mannequin");
	static constexpr TCHAR DefaultUEFNSkeletalMesh[] =
		TEXT("/GASP/GASP/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin");
	static constexpr TCHAR DefaultRifleWeaponMesh[] =
		TEXT("/GASP/GASP/Props/Meshes/M4A1.M4A1");
	static constexpr TCHAR DefaultPistolWeaponMesh[] =
		TEXT("/GASP/GASP/Props/Meshes/M9.M9");
	static constexpr TCHAR BlockReactMontageA[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_A_Montage.FTN_BlockReact_A_Montage");
	static constexpr TCHAR BlockReactMontageB[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_B_Montage.FTN_BlockReact_B_Montage");
	static constexpr TCHAR BlockReactMontageC[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_C_Montage.FTN_BlockReact_C_Montage");
	static constexpr TCHAR BlockReactMontageD[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_D_Montage.FTN_BlockReact_D_Montage");
	static constexpr TCHAR BlockReactMontageE[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_E_Montage.FTN_BlockReact_E_Montage");
	static constexpr TCHAR BlockReactMontageF[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_BlockReact_F_Montage.FTN_BlockReact_F_Montage");
	static constexpr TCHAR BlockReactMontageAngry[] =
		TEXT("/Game/GAME/Character/Anims/BlockReact/AnimMontage/FTN_N_BlockReact_Angry_Montage.FTN_N_BlockReact_Angry_Montage");
	static constexpr TCHAR UnarmedDamageHitReactionMontage[] =
		TEXT("/Game/GAME/Character/Anims/HitReaction/HitReact_Fwd_Montage.HitReact_Fwd_Montage");
	static constexpr TCHAR ArmedDamageHitReactionMontage[] =
		TEXT("/Game/GAME/Character/Anims/HitReaction/MM_HitReact_Front_Med_02_Montage.MM_HitReact_Front_Med_02_Montage");
	static constexpr TCHAR DriverDriveLoopAnimation[] =
		TEXT("/Game/GAME/Character/Anims/VehicleAnims/Vehicle_HeroCar_Loop.Vehicle_HeroCar_Loop");
	static constexpr TCHAR DamageTakenSound[] = TEXT("/Game/Audio/MetaSounds/sfx_Character_DamageTaken_nl_meta.sfx_Character_DamageTaken_nl_meta");
	static constexpr TCHAR DeathFeedbackSound[] = TEXT("/Game/Audio/MetaSounds/sfx_Death_nl_meta_Preset.sfx_Death_nl_meta_Preset");
}

namespace
{
	const FName NAME_VehicleWarpInteraction(TEXT("Interaction"));
	const FName NAME_VehicleExitWarpInteraction(TEXT("ExitInteraction"));
	const FName NAME_VehicleWarpSeat(TEXT("Seat"));
	const FName NAME_VehicleDoorClosedNotify(TEXT("door_closed"));
	const FName NAME_VehicleExitCompletedNotify(TEXT("exit_completed"));
	constexpr float VehicleTransitionMaxSeatDistanceCm = 1000.0f;
	constexpr float VehicleTransitionMaxSpeedCmPerSecond = 50000.0f;
	constexpr float VehicleTransitionSeatRecoveryDistanceCm = 250.0f;

	bool IsDefaultUEFNMannequinMesh(const USkeletalMesh* Mesh)
	{
		return Mesh && Mesh->GetPathName().Equals(MyGASPCharacterPaths::DefaultUEFNSkeletalMesh, ESearchCase::IgnoreCase);
	}

	void HideDefaultUEFNMannequinMesh(USkeletalMeshComponent* MeshComponent)
	{
		if (MeshComponent && IsDefaultUEFNMannequinMesh(MeshComponent->GetSkeletalMeshAsset()))
		{
			MeshComponent->SetHiddenInGame(true, false);
			MeshComponent->SetVisibility(false, false);
		}
	}

	bool IsLegacyGASPALSPath(const FSoftObjectPath& AssetPath)
	{
		return AssetPath.ToString().StartsWith(TEXT("/GASPALS/"));
	}

	bool GetTraversalChooserPath(const UGASPTraversalComponent* TraversalComponent, FSoftObjectPath& OutPath)
	{
		if (!TraversalComponent)
		{
			return false;
		}

		const FSoftObjectProperty* Property =
			FindFProperty<FSoftObjectProperty>(UGASPTraversalComponent::StaticClass(), TEXT("TraversalAnimationsChooserTable"));
		if (!Property)
		{
			return false;
		}

		const FSoftObjectPtr* ValuePtr = Property->ContainerPtrToValuePtr<FSoftObjectPtr>(TraversalComponent);
		if (!ValuePtr)
		{
			return false;
		}

		OutPath = ValuePtr->ToSoftObjectPath();
		return true;
	}

	bool SetTraversalChooserPath(UGASPTraversalComponent* TraversalComponent, const TSoftObjectPtr<UChooserTable>& InValue)
	{
		if (!TraversalComponent)
		{
			return false;
		}

		FSoftObjectProperty* Property =
			FindFProperty<FSoftObjectProperty>(UGASPTraversalComponent::StaticClass(), TEXT("TraversalAnimationsChooserTable"));
		if (!Property)
		{
			return false;
		}

		FSoftObjectPtr* ValuePtr = Property->ContainerPtrToValuePtr<FSoftObjectPtr>(TraversalComponent);
		if (!ValuePtr)
		{
			return false;
		}

		*ValuePtr = FSoftObjectPtr(InValue.ToSoftObjectPath());
		return true;
	}


}

namespace MyGASPVehicleSeatAttachmentDebug
{
	static FString FormatVector(const FVector& Value)
	{
		return FString::Printf(TEXT("(%.1f,%.1f,%.1f)"), Value.X, Value.Y, Value.Z);
	}

	static FString FormatRotator(const FRotator& Value)
	{
		return FString::Printf(TEXT("(P=%.1f,Y=%.1f,R=%.1f)"), Value.Pitch, Value.Yaw, Value.Roll);
	}

	static FString ObjectName(const UObject* Object)
	{
		return IsValid(Object) ? Object->GetName() : TEXT("None");
	}

	static FString ComponentName(const USceneComponent* Component)
	{
		return IsValid(Component) ? Component->GetName() : TEXT("None");
	}

	static void AppendLine(const UObject* WorldContext, const FString& Line)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const FString LogDirectory = FPaths::ProjectSavedDir() / TEXT("AI");
		IFileManager::Get().MakeDirectory(*LogDirectory, true);
		const FString LogFilePath = LogDirectory / TEXT("VehicleSeatAttachmentDebug.log");
		const FString FullLine = FString::Printf(
			TEXT("[%s] world=%.3f %s%s"),
			*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
			World ? World->GetTimeSeconds() : 0.0f,
			*Line,
			LINE_TERMINATOR);
		FFileHelper::SaveStringToFile(
			FullLine,
			*LogFilePath,
			FFileHelper::EEncodingOptions::AutoDetect,
			&IFileManager::Get(),
			FILEWRITE_Append);
	}
}

AMyGASPCharacter::AMyGASPCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMyGASPCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	SetCanBeDamaged(true);
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	WeaponStateComponent = CreateDefaultSubobject<UWeaponStateComponent>(TEXT("WeaponStateComponent"));
	WeaponInventoryComponent = CreateDefaultSubobject<UWeaponInventoryComponent>(TEXT("WeaponInventoryComponent"));
	WeaponFireComponent = CreateDefaultSubobject<UWeaponFireComponent>(TEXT("WeaponFireComponent"));
	MineThrowComponent = CreateDefaultSubobject<UMineThrowComponent>(TEXT("MineThrowComponent"));
	CheatAliasComponent = CreateDefaultSubobject<UCheatAliasComponent>(TEXT("CheatAliasComponent"));

	RiflePresentationMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeldRifleMesh"));
	RiflePresentationMesh->SetupAttachment(GetMesh());
	RiflePresentationMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RiflePresentationMesh->SetVisibility(false, true);
	RiflePresentationMesh->SetHiddenInGame(true, true);
	RiflePresentationMesh->SetComponentTickEnabled(false);

	PistolPresentationMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeldPistolMesh"));
	PistolPresentationMesh->SetupAttachment(GetMesh());
	PistolPresentationMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PistolPresentationMesh->SetVisibility(false, true);
	PistolPresentationMesh->SetHiddenInGame(true, true);
	PistolPresentationMesh->SetComponentTickEnabled(false);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = DefaultCameraBoomArmLength;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	DesiredGait = GaitTags::Run;
	RotationMode = RotationTags::OrientToMovement;
	MovementMode = MovementModeTags::Grounded;
	MovementState = MovementStateTags::Idle;
	StanceMode = StanceTags::Standing;
	OverlayMode = OverlayModeTags::Default;
	PoseMode = PoseModeTags::Default;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

}

void AMyGASPCharacter::BeginPlay()
{
	ResolveRuntimePresentationAssets();
	ResolveRuntimeTraversalAssets();
	ResolveRuntimeWeaponPresentationAssets();
	LoadDefaultVehicleInteractionAssets();
	LoadDefaultDamageHitReactionMontages();
	LoadDefaultBlockReactMontages();

	if (!DamageTakenSound)
	{
		DamageTakenSound = LoadObject<USoundBase>(nullptr, MyGASPCharacterPaths::DamageTakenSound);
	}

	if (!DeathFeedbackSound)
	{
		DeathFeedbackSound = LoadObject<USoundBase>(nullptr, MyGASPCharacterPaths::DeathFeedbackSound);
	}

	Super::BeginPlay();

	SetCurrentHealthValue(MaxHealth);
	bIsDead = false;
	NextAllowedDamageHitReactionTime = -1000.0;
	bWasMovementBlockReactBlockedLastTick = false;
	NextAllowedMovementBlockReactTime = -1000.0;
	LastMovementBlockReactMontage = nullptr;
	ClearActiveMovementBlockReact();
	SetCanBeDamaged(true);
	ConfigureDamageCollision();
	InitialSpawnTransform = GetActorTransform();

	if (WeaponInventoryComponent)
	{
		WeaponInventoryComponent->OnActiveWeaponChanged.AddDynamic(this, &ThisClass::HandleActiveWeaponChanged);
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->OnReloadStateChanged.AddUObject(this, &ThisClass::HandleReloadStateChanged);
	}

	if (WeaponStateComponent)
	{
		WeaponStateComponent->OnWeaponStateChanged.AddDynamic(this, &ThisClass::HandleWeaponStateChanged);
		ApplyOverlayModeForWeaponState(WeaponStateComponent->GetCurrentWeaponState());
		ApplyWeaponPresentationState(WeaponStateComponent->GetCurrentWeaponState());
	}

	if (WeaponInventoryComponent)
	{
		HandleActiveWeaponChanged(nullptr, WeaponInventoryComponent->GetActiveWeapon(), WeaponInventoryComponent->ActiveSlotIndex);
	}

	RefreshDesiredGait();
	RefreshRotationMode();
	ConfigureGameplayController();
	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();
	ValidateRuntimeAnimationSetup();
}

UMeshComponent* AMyGASPCharacter::GetHeldObject_Implementation()
{
	USkeletalMeshComponent* HeldObject =
		GetWeaponPresentationMeshForState(WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed);

	return IsValid(HeldObject) && HeldObject->GetSkeletalMeshAsset() && HeldObject->IsVisible() ? HeldObject : nullptr;
}

void AMyGASPCharacter::HandleMineThrowAnimNotify(const EMineThrowAnimNotifyEvent EventType)
{
	if (MineThrowComponent)
	{
		MineThrowComponent->HandleThrowAnimNotify(EventType);
	}
}

float AMyGASPCharacter::GetHealthPercent() const
{
	if (MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	return CurrentHealth / MaxHealth;
}

float AMyGASPCharacter::RestoreHealth(const float HealAmount)
{
	if (bIsDead || HealAmount <= 0.0f || MaxHealth <= 0.0f)
	{
		return 0.0f;
	}

	const float OldHealth = CurrentHealth;
	SetCurrentHealthValue(CurrentHealth + HealAmount);
	return FMath::Max(0.0f, CurrentHealth - OldHealth);
}

void AMyGASPCharacter::SetCurrentHealthValue(const float NewCurrentHealth)
{
	const float ClampedHealth = FMath::Clamp(NewCurrentHealth, 0.0f, MaxHealth);
	if (FMath::IsNearlyEqual(CurrentHealth, ClampedHealth, 0.01f))
	{
		return;
	}

	CurrentHealth = ClampedHealth;
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

float AMyGASPCharacter::TakeDamage(
	float DamageAmount,
	FDamageEvent const& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser)
{
	if (bIsDead)
	{
		return 0.0f;
	}

	const float AppliedDamage = Super::TakeDamage(
		DamageAmount,
		DamageEvent,
		EventInstigator,
		DamageCauser);

	if (AppliedDamage <= 0.0f)
	{
		return 0.0f;
	}

	SpawnBloodEffectsFromDamageEvent(DamageEvent);
	if (AMyGamePlayerController* MyController = Cast<AMyGamePlayerController>(Controller))
	{
		MyController->ShowDamageDirectionIndicator(DamageEvent, EventInstigator, DamageCauser, AppliedDamage, MaxHealth);
	}

	SetCurrentHealthValue(CurrentHealth - AppliedDamage);

	if (CurrentHealth <= 0.0f)
	{
		HandlePlayerDeath();
	}
	else
	{
		TryPlayDamageHitReaction();
		PlayDamageFeedback(false);
	}

	return AppliedDamage;
}

bool AMyGASPCharacter::ApplyVehicleImpactDamage(
	const float DamageAmount,
	const FHitResult& ImpactHit,
	const FVector& ImpactVelocityChange,
	AController* EventInstigator,
	AActor* DamageCauser,
	const bool bForceRagdoll,
	const bool bForceFatal,
	const bool bAutoRecoverFromRagdoll,
	const float RagdollRecoveryDelaySeconds)
{
	if (bIsDead)
	{
		return false;
	}

	FPointDamageEvent PointDamageEvent;
	PointDamageEvent.Damage = bForceFatal
		? FMath::Max(DamageAmount, CurrentHealth + 1.0f)
		: FMath::Min(DamageAmount, FMath::Max(0.0f, CurrentHealth - 1.0f));
	PointDamageEvent.HitInfo = ImpactHit;
	PointDamageEvent.ShotDirection = ImpactVelocityChange.GetSafeNormal();

	const bool bShouldApplyDamage = PointDamageEvent.Damage > 0.0f;
	const float AppliedDamage = bShouldApplyDamage
		? TakeDamage(PointDamageEvent.Damage, PointDamageEvent, EventInstigator, DamageCauser)
		: 0.0f;

	if (bIsDead)
	{
		ApplyVehicleImpactVelocityChange(ImpactVelocityChange);
		return true;
	}

	if (bForceRagdoll)
	{
		return StartVehicleImpactRagdoll(
			ImpactVelocityChange,
			bAutoRecoverFromRagdoll,
			RagdollRecoveryDelaySeconds) || AppliedDamage > 0.0f;
	}

	return AppliedDamage > 0.0f;
}

bool AMyGASPCharacter::StartVehicleImpactRagdoll(
	const FVector& ImpactVelocityChange,
	const bool bAutoRecover,
	const float RecoveryDelaySeconds)
{
	if (bIsDead)
	{
		return false;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	if (LocomotionAction != LocomotionActionTags::Ragdoll)
	{
		if (!IsRagdollingAllowedToStart())
		{
			return false;
		}

		bVehicleImpactRagdollActive = true;
		InterruptWeaponFire();
		ClearActiveMovementBlockReact();
		StartRagdolling();
	}
	else
	{
		bVehicleImpactRagdollActive = true;
	}

	if (LocomotionAction != LocomotionActionTags::Ragdoll)
	{
		bVehicleImpactRagdollActive = false;
		return false;
	}

	ApplyVehicleImpactVelocityChange(ImpactVelocityChange);

	if (bAutoRecover && RecoveryDelaySeconds > KINDA_SMALL_NUMBER)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				VehicleImpactRagdollRecoveryTimerHandle,
				this,
				&ThisClass::RecoverFromVehicleImpactRagdoll,
				RecoveryDelaySeconds,
				false);
		}
	}

	return true;
}

void AMyGASPCharacter::ApplyVehicleImpactVelocityChange(const FVector& ImpactVelocityChange) const
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent || !MeshComponent->IsSimulatingPhysics() || ImpactVelocityChange.IsNearlyZero())
	{
		return;
	}

	static const FName PelvisBoneName(TEXT("pelvis"));
	const FName ImpulseBoneName = MeshComponent->GetBodyInstance(PelvisBoneName) ? PelvisBoneName : NAME_None;
	MeshComponent->AddImpulse(ImpactVelocityChange, ImpulseBoneName, true);
}

void AMyGASPCharacter::RecoverFromVehicleImpactRagdoll()
{
	if (!bVehicleImpactRagdollActive)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	if (bIsDead)
	{
		bVehicleImpactRagdollActive = false;
		return;
	}

	if (LocomotionAction == LocomotionActionTags::Ragdoll)
	{
		if (!StopRagdolling())
		{
			return;
		}
	}

	ConfigureDamageCollision();
	bVehicleImpactRagdollActive = false;
}

bool AMyGASPCharacter::TryRecoverFromVehicleImpactRagdollInput()
{
	if (LocomotionAction != LocomotionActionTags::Ragdoll)
	{
		bVehicleImpactRagdollActive = false;
		return false;
	}

	if (bVehicleImpactRagdollActive)
	{
		RecoverFromVehicleImpactRagdoll();
		return LocomotionAction != LocomotionActionTags::Ragdoll;
	}

	return false;
}

bool AMyGASPCharacter::IsGameplayRagdolling() const
{
	return bVehicleImpactRagdollActive || LocomotionAction == LocomotionActionTags::Ragdoll;
}

void AMyGASPCharacter::ConfigureDamageCollision() const
{
	// Keep character capsule collision profile-driven. Vehicle-specific capsule mutations caused seated NPCs to inherit bad runtime collision state.
}

void AMyGASPCharacter::SpawnBloodEffectsFromDamageEvent(const FDamageEvent& DamageEvent) const
{
	UWorld* World = GetWorld();
	if (!World || !DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		return;
	}

	const UMyGameRuntimeFXSettings* RuntimeFXSettings = UMyGameRuntimeFXSettings::Get();
	const UMyCombatImpactFXDataAsset* CombatImpactFX = RuntimeFXSettings
		? RuntimeFXSettings->LoadCombatImpactFX()
		: nullptr;
	if (!CombatImpactFX)
	{
		return;
	}

	const FPointDamageEvent* PointDamage = static_cast<const FPointDamageEvent*>(&DamageEvent);
	const FHitResult& Hit = PointDamage->HitInfo;
	const FVector ImpactPoint = Hit.ImpactPoint.IsNearlyZero()
		? GetActorLocation()
		: FVector(Hit.ImpactPoint);
	const FVector ShotNormal = PointDamage->ShotDirection.GetSafeNormal();
	const FVector ImpactNormal = Hit.ImpactNormal.IsNearlyZero()
		? (ShotNormal.IsNearlyZero() ? FVector::UpVector : -ShotNormal)
		: Hit.ImpactNormal;

	if (CombatImpactFX->BloodImpactVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			CombatImpactFX->BloodImpactVFX,
			ImpactPoint,
			ImpactNormal.Rotation());
	}

	if (CombatImpactFX->BloodGroundVFX)
	{
		const FVector GroundSpawnPoint = ImpactPoint - FVector(0.0f, 0.0f, CombatImpactFX->BloodGroundOffsetZ);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			CombatImpactFX->BloodGroundVFX,
			GroundSpawnPoint,
			FRotator::ZeroRotator);
	}
}

void AMyGASPCharacter::LoadDefaultDamageHitReactionMontages()
{
	if (!IsValid(UnarmedDamageHitReactionMontage))
	{
		if (UAnimMontage* UnarmedMontage = LoadObject<UAnimMontage>(nullptr, MyGASPCharacterPaths::UnarmedDamageHitReactionMontage))
		{
			UnarmedDamageHitReactionMontage = UnarmedMontage;
		}
	}

	if (!IsValid(ArmedDamageHitReactionMontage))
	{
		if (UAnimMontage* ArmedMontage = LoadObject<UAnimMontage>(nullptr, MyGASPCharacterPaths::ArmedDamageHitReactionMontage))
		{
			ArmedDamageHitReactionMontage = ArmedMontage;
		}
	}
}

UAnimMontage* AMyGASPCharacter::ResolveDamageHitReactionMontage() const
{
	const EWeaponState VisualWeaponState = WeaponStateComponent
		? WeaponStateComponent->GetCurrentWeaponState()
		: EWeaponState::Unarmed;

	return VisualWeaponState == EWeaponState::Unarmed
		? UnarmedDamageHitReactionMontage.Get()
		: ArmedDamageHitReactionMontage.Get();
}

bool AMyGASPCharacter::IsDamageHitReactionBlocked(const UAnimInstance* AnimInstance, const UAnimMontage* SelectedMontage) const
{
	if (!bEnableDamageHitReaction || bIsDead || !IsValid(SelectedMontage) || !AnimInstance)
	{
		return true;
	}

	if (WeaponFireComponent && WeaponFireComponent->IsReloading())
	{
		return true;
	}

	if (WeaponStateComponent && WeaponStateComponent->IsWeaponTransitioning())
	{
		return true;
	}

	if (IsMovementBlockReactActive() || IsDoingTraversal())
	{
		return true;
	}

	return AnimInstance->Montage_IsPlaying(SelectedMontage);
}

void AMyGASPCharacter::TryPlayDamageHitReaction()
{
	UWorld* World = GetWorld();
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	UAnimMontage* SelectedMontage = ResolveDamageHitReactionMontage();
	if (!World || IsDamageHitReactionBlocked(AnimInstance, SelectedMontage))
	{
		return;
	}

	if (World->GetTimeSeconds() < NextAllowedDamageHitReactionTime)
	{
		return;
	}

	const float PlayedDuration = AnimInstance->Montage_Play(SelectedMontage, FMath::Max(0.1f, DamageHitReactionPlayRate));
	if (PlayedDuration > 0.0f)
	{
		NextAllowedDamageHitReactionTime = World->GetTimeSeconds() + DamageHitReactionCooldownSeconds;
	}
}

UMyGASPCharacterMovementComponent* AMyGASPCharacter::GetMyGASPCharacterMovement() const
{
	return GetTypedCharacterMovement<UMyGASPCharacterMovementComponent>();
}

void AMyGASPCharacter::LoadDefaultBlockReactMontages()
{
	auto AddDefaultMontage = [this](const TCHAR* AssetPath)
	{
		if (UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, AssetPath))
		{
			MovementBlockReactMontages.AddUnique(Montage);
		}
	};

	if (MovementBlockReactMontages.IsEmpty())
	{
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageA);
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageB);
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageC);
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageD);
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageE);
		AddDefaultMontage(MyGASPCharacterPaths::BlockReactMontageF);
	}

	if (!OptionalMovementBlockReactMontage)
	{
		if (UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, MyGASPCharacterPaths::BlockReactMontageAngry))
		{
			OptionalMovementBlockReactMontage = Montage;
		}
	}
}

bool AMyGASPCharacter::IsMovementBlockReactGameplayBlocked(const UAnimInstance* AnimInstance) const
{
	if (bIsDead)
	{
		return true;
	}

	if (!GetCharacterMovement() || !GetCharacterMovement()->IsMovingOnGround())
	{
		return true;
	}

	if (WeaponFireComponent && (WeaponFireComponent->IsReloading() || WeaponFireComponent->IsFireHeld()))
	{
		return true;
	}

	if (WeaponStateComponent && WeaponStateComponent->IsWeaponTransitioning())
	{
		return true;
	}

	if (AnimInstance && AnimInstance->IsAnyMontagePlaying())
	{
		return true;
	}

	return false;
}

UAnimMontage* AMyGASPCharacter::SelectMovementBlockReactMontage() const
{
	TArray<UAnimMontage*> CandidateMontages;
	CandidateMontages.Reserve(MovementBlockReactMontages.Num() + 1);

	for (UAnimMontage* Montage : MovementBlockReactMontages)
	{
		if (IsValid(Montage))
		{
			CandidateMontages.Add(Montage);
		}
	}

	if (IsValid(OptionalMovementBlockReactMontage) &&
		OptionalMovementBlockReactChance > 0.0f &&
		FMath::FRand() <= OptionalMovementBlockReactChance)
	{
		CandidateMontages.Add(OptionalMovementBlockReactMontage);
	}

	if (CandidateMontages.IsEmpty())
	{
		return nullptr;
	}

	if (CandidateMontages.Num() == 1)
	{
		LastMovementBlockReactMontage = CandidateMontages[0];
		return CandidateMontages[0];
	}

	int32 SelectedIndex = FMath::RandRange(0, CandidateMontages.Num() - 1);
	if (LastMovementBlockReactMontage.IsValid())
	{
		int32 GuardCounter = 0;
		while (CandidateMontages[SelectedIndex] == LastMovementBlockReactMontage.Get() && GuardCounter++ < 4)
		{
			SelectedIndex = FMath::RandRange(0, CandidateMontages.Num() - 1);
		}
	}

	LastMovementBlockReactMontage = CandidateMontages[SelectedIndex];
	return CandidateMontages[SelectedIndex];
}

void AMyGASPCharacter::TryTriggerMovementBlockReact()
{
	if (!bEnableMovementBlockReact)
	{
		bWasMovementBlockReactBlockedLastTick = false;
		return;
	}

	const UMyGASPCharacterMovementComponent* MovementComponentRef = GetMyGASPCharacterMovement();
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	UWorld* World = GetWorld();
	if (!MovementComponentRef || !AnimInstance || !World)
	{
		bWasMovementBlockReactBlockedLastTick = false;
		return;
	}

	const bool bBlockedRecently =
		GetVelocity().Size2D() >= MovementBlockReactMinSpeed &&
		MovementComponentRef->WasSlideAlongSurfaceBlockedRecently(MovementBlockReactRecentToleranceSeconds) &&
		(bAllowMovementBlockReactOnCharacters || !MovementComponentRef->WasLastSlideAlongSurfaceCharacter());

	if (!bBlockedRecently)
	{
		bWasMovementBlockReactBlockedLastTick = false;
		return;
	}

	if (bWasMovementBlockReactBlockedLastTick)
	{
		return;
	}

	bWasMovementBlockReactBlockedLastTick = true;

	if (World->GetTimeSeconds() < NextAllowedMovementBlockReactTime)
	{
		return;
	}

	if (IsMovementBlockReactGameplayBlocked(AnimInstance))
	{
		return;
	}

	UAnimMontage* SourceMontage = SelectMovementBlockReactMontage();
	if (!IsValid(SourceMontage))
	{
		return;
	}

	const FName RuntimeSlotName = MovementBlockReactSlotName.IsNone() ? FName(TEXT("Spine")) : MovementBlockReactSlotName;
	const float PlayRate = FMath::Max(0.1f, MovementBlockReactPlayRate);
	UAnimMontage* PlayedMontage = nullptr;

	if (UAnimSequenceBase* SourceSequence = SourceMontage->GetFirstAnimReference())
	{
		PlayedMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(
			SourceSequence,
			RuntimeSlotName,
			FMath::Max(0.0f, MovementBlockReactBlendInSeconds),
			FMath::Max(0.0f, MovementBlockReactBlendOutSeconds),
			PlayRate,
			1,
			SourceMontage->BlendOutTriggerTime,
			0.0f);
	}
	else
	{
		const float PlayedDuration = AnimInstance->Montage_Play(SourceMontage, PlayRate);
		PlayedMontage = PlayedDuration > 0.0f ? SourceMontage : nullptr;
	}

	if (PlayedMontage)
	{
		ActiveMovementBlockReactMontage = PlayedMontage;
		NextAllowedMovementBlockReactTime = World->GetTimeSeconds() + MovementBlockReactCooldownSeconds;
		MovementBlockReactHoldUntilTime = World->GetTimeSeconds() + MovementBlockReactMinimumHoldSeconds;

		if (UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement())
		{
			CharacterMovementComponent->StopMovementImmediately();
		}

		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &ThisClass::HandleMovementBlockReactMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, PlayedMontage);
	}
}

void AMyGASPCharacter::UpdateMovementBlockReactState()
{
	if (!IsMovementBlockReactActive())
	{
		return;
	}

	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance || !AnimInstance->Montage_IsPlaying(ActiveMovementBlockReactMontage))
	{
		ClearActiveMovementBlockReact();
		return;
	}

	if (IsMovementBlockReactHeld())
	{
		if (UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement())
		{
			CharacterMovementComponent->StopMovementImmediately();
		}
	}
}

bool AMyGASPCharacter::CancelMovementBlockReactIfAllowed()
{
	if (!bCancelMovementBlockReactOnMovementInput || !IsMovementBlockReactActive() || IsMovementBlockReactHeld())
	{
		return false;
	}

	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance || !AnimInstance->Montage_IsPlaying(ActiveMovementBlockReactMontage))
	{
		ClearActiveMovementBlockReact();
		return false;
	}

	AnimInstance->Montage_Stop(FMath::Max(0.0f, MovementBlockReactCancelBlendOutSeconds), ActiveMovementBlockReactMontage);
	ClearActiveMovementBlockReact();
	return true;
}

bool AMyGASPCharacter::IsMovementBlockReactHeld() const
{
	const UWorld* World = GetWorld();
	return IsMovementBlockReactActive() && World && World->GetTimeSeconds() < MovementBlockReactHoldUntilTime;
}

bool AMyGASPCharacter::IsMovementBlockReactActive() const
{
	return ActiveMovementBlockReactMontage != nullptr;
}

void AMyGASPCharacter::ClearActiveMovementBlockReact()
{
	ActiveMovementBlockReactMontage = nullptr;
	MovementBlockReactHoldUntilTime = -1000.0;
}

void AMyGASPCharacter::SetGameplayInputEnabled(const bool bEnable)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character SetGameplayInputEnabled skipped character=%s enable=%d reason=NoPlayerController"), *GetName(), bEnable ? 1 : 0));
		return;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character SetGameplayInputEnabled begin character=%s enable=%d controller=%s ignoreMove=%d ignoreLook=%d inputComponent=%s"),
			*GetName(),
			bEnable ? 1 : 0,
			*VehicleInteractionDebug::GetObjectName(PlayerController),
			PlayerController->IsMoveInputIgnored() ? 1 : 0,
			PlayerController->IsLookInputIgnored() ? 1 : 0,
		*VehicleInteractionDebug::GetObjectName(InputComponent)));

	const bool bShouldLockVehicleInput = !bEnable || IsVehicleInteractionInputLocked();
	if (AMyGamePlayerController* const MyGamePlayerController = Cast<AMyGamePlayerController>(PlayerController))
	{
		MyGamePlayerController->SetVehicleInteractionInputLock(bShouldLockVehicleInput);
	}
	else if (bShouldLockVehicleInput)
	{
		PlayerController->SetIgnoreLookInput(true);
		PlayerController->SetIgnoreMoveInput(true);
	}
	else
	{
		PlayerController->ResetIgnoreLookInput();
		PlayerController->ResetIgnoreMoveInput();
	}

	if (bEnable)
	{
		EnableInput(PlayerController);
	}
	else
	{
		DisableInput(PlayerController);
	}

	if (AMyGamePlayerController* const MyGamePlayerController = Cast<AMyGamePlayerController>(PlayerController))
	{
		MyGamePlayerController->RefreshManagedInputForCurrentPawn();
	}
}

bool AMyGASPCharacter::IsVehicleInteractionInputLocked() const
{
	return bVehicleInteractionTransitionActive;
}

void AMyGASPCharacter::SetVehicleInteractionCandidate(ACitySampleVehicleBase* Vehicle, const ECitySampleVehicleEntrySide SeatSide)
{
	if (!IsValid(Vehicle) || SeatSide != ECitySampleVehicleEntrySide::Driver || bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	VehicleInteractionCandidate.Vehicle = Vehicle;
	VehicleInteractionCandidate.SeatSide = SeatSide;
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character VehicleCandidate set character=%s vehicle=%s side=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			static_cast<int32>(SeatSide)));
}

void AMyGASPCharacter::ClearVehicleInteractionCandidate(ACitySampleVehicleBase* Vehicle, const ECitySampleVehicleEntrySide SeatSide)
{
	if (SeatSide != ECitySampleVehicleEntrySide::Driver)
	{
		return;
	}

	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (VehicleInteractionCandidate.Vehicle != Vehicle || VehicleInteractionCandidate.SeatSide != SeatSide)
	{
		return;
	}

	VehicleInteractionCandidate.Reset();
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character VehicleCandidate cleared character=%s vehicle=%s side=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			static_cast<int32>(SeatSide)));
}

bool AMyGASPCharacter::InitializeSeatedVehicleInteraction(ACitySampleVehicleBase* Vehicle, const ECitySampleVehicleEntrySide SeatSide)
{
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None || bVehicleInteractionTransitionActive)
	{
		return false;
	}

	if (bVehicleInteractionSeated)
	{
		return ActiveVehicleInteraction.Vehicle == Vehicle && ActiveVehicleInteraction.SeatSide == SeatSide;
	}

	USceneComponent* const SeatPoint = Vehicle->GetVehicleSeatPoint(SeatSide);
	if (!SeatPoint)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character InitializeSeatedVehicleInteraction failed character=%s vehicle=%s side=%d reason=MissingSeatPoint"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
		return false;
	}

	ApplyVehicleTransitionState();
	ActiveVehicleInteraction.Vehicle = Vehicle;
	ActiveVehicleInteraction.SeatSide = SeatSide;
	bVehicleInteractionTransitionActive = false;
	bVehicleInteractionSeated = true;
	bVehicleInteractionExitInProgress = false;
	ActiveVehicleInteractionMontage = nullptr;
	AttachToComponent(SeatPoint, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	UpdateCrosshairVisibility();
	LogVehicleSeatAttachmentDebug(TEXT("INIT_SEATED"));

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character InitializeSeatedVehicleInteraction character=%s vehicle=%s side=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			static_cast<int32>(SeatSide)));
	return true;
}

void AMyGASPCharacter::SetRuntimeDriverExitVehicleMontage(UAnimMontage* Montage)
{
	if (Montage)
	{
		DriverExitVehicleMontage = Montage;
	}
}

void AMyGASPCharacter::SetRuntimeVehicleExitInteractionTransform(const FTransform& Transform)
{
	RuntimeVehicleExitInteractionTransform = Transform;
	bHasRuntimeVehicleExitInteractionTransform = true;
}

void AMyGASPCharacter::ClearRuntimeVehicleExitInteractionTransform()
{
	RuntimeVehicleExitInteractionTransform = FTransform::Identity;
	bHasRuntimeVehicleExitInteractionTransform = false;
}

void AMyGASPCharacter::LogVehicleSeatAttachmentDebug(const TCHAR* Phase)
{
	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	const bool bPeriodic = Phase == nullptr || FCString::Stricmp(Phase, TEXT("TICK")) == 0;
	if (bPeriodic)
	{
		if (CurrentTimeSeconds < NextVehicleSeatAttachmentDebugLogTimeSeconds)
		{
			return;
		}

		NextVehicleSeatAttachmentDebugLogTimeSeconds = CurrentTimeSeconds + 0.5f;
	}

	APlayerController* const PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	ACitySamplePlayerController* const CitySamplePlayerController = Cast<ACitySamplePlayerController>(PlayerController);
	APawn* const PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	AActor* const CurrentPlayerVehicleActor = CitySamplePlayerController ? CitySamplePlayerController->GetCurrentPlayerVehicle() : nullptr;
	ACitySampleVehicleBase* const CurrentPlayerVehicle = Cast<ACitySampleVehicleBase>(CurrentPlayerVehicleActor);
	ACitySampleVehicleBase* const ActiveVehicle = ActiveVehicleInteraction.Vehicle;
	ACitySampleVehicleBase* const CandidateVehicle = VehicleInteractionCandidate.Vehicle;
	ACitySampleVehicleBase* const ReferenceVehicle = ActiveVehicle ? ActiveVehicle : CurrentPlayerVehicle;
	USceneComponent* const SeatPoint = ReferenceVehicle ? ReferenceVehicle->GetVehicleSeatPoint(ECitySampleVehicleEntrySide::Driver) : nullptr;
	USceneComponent* const Root = GetRootComponent();
	const USceneComponent* const AttachParent = Root ? Root->GetAttachParent() : nullptr;
	const USceneComponent* const SeatParent = SeatPoint ? SeatPoint->GetAttachParent() : nullptr;
	const UCapsuleComponent* const CapsuleComp = GetCapsuleComponent();
	const UCharacterMovementComponent* const MoveComp = GetCharacterMovement();
	const USkeletalMeshComponent* const MeshComp = GetMesh();
	const FVector ActorLocation = GetActorLocation();
	const FVector VehicleLocation = ReferenceVehicle ? ReferenceVehicle->GetActorLocation() : FVector::ZeroVector;
	const FVector SeatLocation = SeatPoint ? SeatPoint->GetComponentLocation() : FVector::ZeroVector;
	const float DistToVehicle = ReferenceVehicle ? FVector::Dist(ActorLocation, VehicleLocation) : -1.0f;
	const float DistToSeat = SeatPoint ? FVector::Dist(ActorLocation, SeatLocation) : -1.0f;
	const bool bPlayerControllerDrivingVehicle = PlayerPawn && PlayerPawn->IsA<ACitySampleVehicleBase>();
	const bool bAttachedToSeat = Root && SeatPoint && Root->GetAttachParent() == SeatPoint;
	const bool bAttachedUnderVehicle = Root && ReferenceVehicle && Root->IsAttachedTo(ReferenceVehicle->GetRootComponent());

	MyGASPVehicleSeatAttachmentDebug::AppendLine(
		this,
		FString::Printf(
			TEXT("CHAR_SEAT phase=%s character=%s controller=%s playerPawn=%s currentPlayerVehicle=%s activeVehicle=%s candidateVehicle=%s transition=%d seated=%d exiting=%d playerDrivingVehicle=%d actorLoc=%s actorRot=%s actorVel=%s root=%s attachParent=%s attachSocket=%s relLoc=%s relRot=%s attachedToSeat=%d attachedUnderVehicle=%d seat=%s seatParent=%s seatSocket=%s seatLoc=%s vehicleLoc=%s distToVehicle=%.1f distToSeat=%.1f capsuleCollision=%d moveMode=%d customMove=%d mesh=%s meshHidden=%d meshVisible=%d meshLoc=%s meshRelLoc=%s driverVisualHidden=%d actorHidden=%d"),
			Phase ? Phase : TEXT("None"),
			*GetName(),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(GetController()),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(PlayerPawn),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(CurrentPlayerVehicleActor),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(ActiveVehicle),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(CandidateVehicle),
			bVehicleInteractionTransitionActive ? 1 : 0,
			bVehicleInteractionSeated ? 1 : 0,
			bVehicleInteractionExitInProgress ? 1 : 0,
			bPlayerControllerDrivingVehicle ? 1 : 0,
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(ActorLocation),
			*MyGASPVehicleSeatAttachmentDebug::FormatRotator(GetActorRotation()),
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(GetVelocity()),
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(Root),
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(AttachParent),
			Root ? *Root->GetAttachSocketName().ToString() : TEXT("None"),
			Root ? *MyGASPVehicleSeatAttachmentDebug::FormatVector(Root->GetRelativeLocation()) : TEXT("(0,0,0)"),
			Root ? *MyGASPVehicleSeatAttachmentDebug::FormatRotator(Root->GetRelativeRotation()) : TEXT("(P=0,Y=0,R=0)"),
			bAttachedToSeat ? 1 : 0,
			bAttachedUnderVehicle ? 1 : 0,
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(SeatPoint),
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(SeatParent),
			SeatPoint ? *SeatPoint->GetAttachSocketName().ToString() : TEXT("None"),
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(SeatLocation),
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(VehicleLocation),
			DistToVehicle,
			DistToSeat,
			CapsuleComp ? static_cast<int32>(CapsuleComp->GetCollisionEnabled()) : -1,
			MoveComp ? static_cast<int32>(MoveComp->MovementMode.GetValue()) : -1,
			MoveComp ? static_cast<int32>(MoveComp->CustomMovementMode) : -1,
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(MeshComp),
			MeshComp && MeshComp->bHiddenInGame ? 1 : 0,
			MeshComp && MeshComp->IsVisible() ? 1 : 0,
			MeshComp ? *MyGASPVehicleSeatAttachmentDebug::FormatVector(MeshComp->GetComponentLocation()) : TEXT("(0,0,0)"),
			MeshComp ? *MyGASPVehicleSeatAttachmentDebug::FormatVector(MeshComp->GetRelativeLocation()) : TEXT("(0,0,0)"),
			bVehicleDriverVisualHidden ? 1 : 0,
			IsHidden() ? 1 : 0));
}

void AMyGASPCharacter::CachePreVehicleInteractionState()
{
	if (bHasPreVehicleInteractionState)
	{
		return;
	}

	if (const UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		PreVehicleCapsuleCollision = CapsuleComp->GetCollisionEnabled();
	}

	if (const UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
	{
		PreVehicleMovementMode = CharMoveComp->MovementMode;
		PreVehicleCustomMovementMode = CharMoveComp->CustomMovementMode;
	}

	bPreVehicleCameraBoomCollisionTest = CameraBoom ? CameraBoom->bDoCollisionTest : true;

	if (const USkeletalMeshComponent* MeshComp = GetMesh())
	{
		PreVehicleMeshRelativeLocation = MeshComp->GetRelativeLocation();
		PreVehicleMeshRelativeRotation = MeshComp->GetRelativeRotation();
	}

	bHasPreVehicleInteractionState = true;
}

void AMyGASPCharacter::ApplyVehicleTransitionState()
{
	CachePreVehicleInteractionState();

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
	{
		CharMoveComp->StopMovementImmediately();
		CharMoveComp->SetMovementMode(MOVE_Flying);
	}

	if (CameraBoom)
	{
		CameraBoom->bDoCollisionTest = false;
	}
}

void AMyGASPCharacter::RestorePreVehicleInteractionState()
{
	SetVehicleDriverVisualHidden(false);

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(bHasPreVehicleInteractionState ? PreVehicleCapsuleCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
	{
		CharMoveComp->SetMovementMode(
			bHasPreVehicleInteractionState ? PreVehicleMovementMode.GetValue() : MOVE_Walking,
			bHasPreVehicleInteractionState ? PreVehicleCustomMovementMode : 0);
	}

	if (CameraBoom)
	{
		CameraBoom->bDoCollisionTest = bHasPreVehicleInteractionState ? bPreVehicleCameraBoomCollisionTest : true;
	}

	bHasPreVehicleInteractionState = false;
}

void AMyGASPCharacter::ForceClearVehicleDrivePoseForExit()
{
	USkeletalMeshComponent* const MeshComp = GetMesh();
	UAnimInstance* const AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (AnimInstance)
	{
		if (ActiveVehicleDriveLoopMontage && AnimInstance->Montage_IsActive(ActiveVehicleDriveLoopMontage))
		{
			AnimInstance->Montage_Stop(0.0f, ActiveVehicleDriveLoopMontage);
		}

		if (DriverDriveLoopAnimation)
		{
			UAnimMontage* DynamicDriveLoopMontage = nullptr;
			if (AnimInstance->IsPlayingSlotAnimation(DriverDriveLoopAnimation.Get(), ResolveVehicleDriveLoopSlotName(), DynamicDriveLoopMontage) && DynamicDriveLoopMontage)
			{
				AnimInstance->Montage_Stop(0.0f, DynamicDriveLoopMontage);
			}
		}
	}

	ActiveVehicleDriveLoopMontage = nullptr;
	SetVehicleDriverVisualHidden(false);
}

void AMyGASPCharacter::StabilizeVehicleExitOrientation(const FRotator& DesiredRotation)
{
	const FRotator UprightRotation(0.0f, DesiredRotation.Yaw, 0.0f);
	SetActorLocationAndRotation(
		GetActorLocation(),
		UprightRotation,
		false,
		nullptr,
		ETeleportType::TeleportPhysics);

	if (AController* OwningController = GetController())
	{
		OwningController->SetControlRotation(UprightRotation);
	}
}

void AMyGASPCharacter::ApplyReleasedVehicleExitCollisionGuard(AActor* Vehicle)
{
	ClearReleasedVehicleExitCollisionGuard();

	if (!IsValid(Vehicle))
	{
		return;
	}

	ReleasedVehicleExitIgnoredVehicle = Vehicle;
	MoveIgnoreActorAdd(Vehicle);

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		PreReleasedVehicleExitVehicleResponse = CapsuleComp->GetCollisionResponseToChannel(ECC_Vehicle);
		bReleasedVehicleExitCollisionGuardActive = true;
		CapsuleComp->IgnoreActorWhenMoving(Vehicle, true);
		CapsuleComp->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	}

	if (UPrimitiveComponent* VehicleRootPrimitive = Cast<UPrimitiveComponent>(Vehicle->GetRootComponent()))
	{
		VehicleRootPrimitive->IgnoreActorWhenMoving(this, true);
	}

	if (const ACitySampleVehicleBase* CityVehicle = Cast<ACitySampleVehicleBase>(Vehicle))
	{
		if (UPrimitiveComponent* VehicleMesh = CityVehicle->GetMesh())
		{
			VehicleMesh->IgnoreActorWhenMoving(this, true);
		}
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character ReleasedAnimatedExit collisionGuardApplied character=%s vehicle=%s capsuleVehicleResponse=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			static_cast<int32>(PreReleasedVehicleExitVehicleResponse.GetValue())));
}

void AMyGASPCharacter::ClearReleasedVehicleExitCollisionGuard()
{
	AActor* const IgnoredVehicle = ReleasedVehicleExitIgnoredVehicle.Get();
	if (IgnoredVehicle)
	{
		MoveIgnoreActorRemove(IgnoredVehicle);

		if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
		{
			CapsuleComp->IgnoreActorWhenMoving(IgnoredVehicle, false);
		}

		if (UPrimitiveComponent* VehicleRootPrimitive = Cast<UPrimitiveComponent>(IgnoredVehicle->GetRootComponent()))
		{
			VehicleRootPrimitive->IgnoreActorWhenMoving(this, false);
		}

		if (const ACitySampleVehicleBase* CityVehicle = Cast<ACitySampleVehicleBase>(IgnoredVehicle))
		{
			if (UPrimitiveComponent* VehicleMesh = CityVehicle->GetMesh())
			{
				VehicleMesh->IgnoreActorWhenMoving(this, false);
			}
		}
	}

	if (bReleasedVehicleExitCollisionGuardActive)
	{
		if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
		{
			CapsuleComp->SetCollisionResponseToChannel(ECC_Vehicle, PreReleasedVehicleExitVehicleResponse.GetValue());
		}
	}

	ReleasedVehicleExitIgnoredVehicle.Reset();
	bReleasedVehicleExitCollisionGuardActive = false;
}

UAnimMontage* AMyGASPCharacter::GetVehicleEnterMontage(const ECitySampleVehicleEntrySide SeatSide) const
{
	return SeatSide == ECitySampleVehicleEntrySide::Driver ? DriverEnterVehicleMontage.Get() : nullptr;
}

UAnimMontage* AMyGASPCharacter::GetVehicleExitMontage(const ECitySampleVehicleEntrySide SeatSide) const
{
	return SeatSide == ECitySampleVehicleEntrySide::Driver ? DriverExitVehicleMontage.Get() : nullptr;
}

FName AMyGASPCharacter::ResolveVehicleDriveLoopSlotName() const
{
	FName ResolvedSlotName = VehicleDriveLoopSlotName.IsNone() ? FName(TEXT("DefaultSlot")) : VehicleDriveLoopSlotName;
	if (const UAnimMontage* const EnterMontage = GetVehicleEnterMontage(ActiveVehicleInteraction.SeatSide))
	{
		if (EnterMontage->SlotAnimTracks.Num() > 0 && !EnterMontage->SlotAnimTracks[0].SlotName.IsNone())
		{
			ResolvedSlotName = EnterMontage->SlotAnimTracks[0].SlotName;
		}
	}

	return ResolvedSlotName;
}

void AMyGASPCharacter::LoadDefaultVehicleInteractionAssets()
{
	if (!IsValid(DriverDriveLoopAnimation))
	{
		if (UAnimSequenceBase* DriveLoopAnimation = LoadObject<UAnimSequenceBase>(nullptr, MyGASPCharacterPaths::DriverDriveLoopAnimation))
		{
			DriverDriveLoopAnimation = DriveLoopAnimation;
		}
	}
}

void AMyGASPCharacter::StartVehicleDriveLoop()
{
	if (!IsValid(DriverDriveLoopAnimation))
	{
		LoadDefaultVehicleInteractionAssets();
	}

	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	UAnimSequenceBase* const DriveLoopAnimation = DriverDriveLoopAnimation.Get();
	if (!AnimInstance || !IsValid(DriveLoopAnimation))
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character VehicleDriveLoop skipped character=%s animInstance=%s animation=%s"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(AnimInstance),
				*VehicleInteractionDebug::GetObjectName(DriveLoopAnimation)));
		return;
	}

	if (ActiveVehicleDriveLoopMontage && AnimInstance->Montage_IsPlaying(ActiveVehicleDriveLoopMontage))
	{
		return;
	}

	const FName ResolvedSlotName = ResolveVehicleDriveLoopSlotName();

	ActiveVehicleDriveLoopMontage = AnimInstance->PlaySlotAnimationAsDynamicMontage(
		DriveLoopAnimation,
		ResolvedSlotName,
		FMath::Max(0.0f, VehicleDriveLoopBlendInSeconds),
		FMath::Max(0.0f, VehicleDriveLoopBlendOutSeconds),
		1.0f,
		100000);

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character VehicleDriveLoop start character=%s animation=%s slot=%s montage=%s"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(DriveLoopAnimation),
			*ResolvedSlotName.ToString(),
			*VehicleInteractionDebug::GetObjectName(ActiveVehicleDriveLoopMontage.Get())));

}

void AMyGASPCharacter::StopVehicleDriveLoop(const float BlendOutSeconds)
{
	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		ActiveVehicleDriveLoopMontage = nullptr;
		return;
	}

	if (ActiveVehicleDriveLoopMontage && AnimInstance->Montage_IsActive(ActiveVehicleDriveLoopMontage))
	{
		AnimInstance->Montage_Stop(FMath::Max(0.0f, BlendOutSeconds), ActiveVehicleDriveLoopMontage);
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character VehicleDriveLoop stop character=%s montage=%s blendOut=%.2f"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(ActiveVehicleDriveLoopMontage.Get()),
				FMath::Max(0.0f, BlendOutSeconds)));
	}

	if (DriverDriveLoopAnimation)
	{
		UAnimMontage* DynamicDriveLoopMontage = nullptr;
		if (AnimInstance->IsPlayingSlotAnimation(DriverDriveLoopAnimation.Get(), ResolveVehicleDriveLoopSlotName(), DynamicDriveLoopMontage) && DynamicDriveLoopMontage)
		{
			AnimInstance->Montage_Stop(FMath::Max(0.0f, BlendOutSeconds), DynamicDriveLoopMontage);
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Character VehicleDriveLoop stopDynamic character=%s montage=%s blendOut=%.2f"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(DynamicDriveLoopMontage),
					FMath::Max(0.0f, BlendOutSeconds)));
		}
	}

	ActiveVehicleDriveLoopMontage = nullptr;
}

void AMyGASPCharacter::SetVehicleDriverVisualHidden(const bool bInHidden)
{
	if (bVehicleDriverVisualHidden == bInHidden)
	{
		return;
	}

	if (bInHidden)
	{
		bPreVehicleActorHiddenInGame = IsHidden();
		bHasPreVehicleDriverVisualState = true;
		SetActorHiddenInGame(true);
		bVehicleDriverVisualHidden = true;
		LogVehicleSeatAttachmentDebug(TEXT("DRIVER_VISUAL_HIDDEN"));
		return;
	}

	const bool bRestoreHiddenState = bHasPreVehicleDriverVisualState ? bPreVehicleActorHiddenInGame : false;
	SetActorHiddenInGame(bRestoreHiddenState);
	if (!bRestoreHiddenState)
	{
		if (USkeletalMeshComponent* MeshComp = GetMesh())
		{
			MeshComp->SetHiddenInGame(false, true);
			MeshComp->SetVisibility(true, true);
			HideDefaultUEFNMannequinMesh(MeshComp);
		}
	}
	bVehicleDriverVisualHidden = false;
	bHasPreVehicleDriverVisualState = false;
	bPreVehicleActorHiddenInGame = false;
	RefreshWeaponOverlayAndPresentationState();
	LogVehicleSeatAttachmentDebug(TEXT("DRIVER_VISUAL_RESTORED"));
}

void AMyGASPCharacter::BindVehicleMontageNotify()
{
	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInstance)
	{
		return;
	}

	AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::HandleVehicleMontageNotifyBegin);
	AnimInstance->OnPlayMontageNotifyBegin.AddDynamic(this, &ThisClass::HandleVehicleMontageNotifyBegin);
}

void AMyGASPCharacter::UnbindVehicleMontageNotify()
{
	if (UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->OnPlayMontageNotifyBegin.RemoveDynamic(this, &ThisClass::HandleVehicleMontageNotifyBegin);
	}
}

bool AMyGASPCharacter::UpdateVehicleMotionWarpTargets(ACitySampleVehicleBase* Vehicle, const ECitySampleVehicleEntrySide SeatSide)
{
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None || !MotionWarpingComponent)
	{
		return false;
	}

	const USceneComponent* InteractionPoint = Vehicle->GetVehicleInteractionPoint(SeatSide);
	const USceneComponent* ExitInteractionPoint = Vehicle->GetVehicleExitInteractionPoint(SeatSide);
	const USceneComponent* SeatPoint = Vehicle->GetVehicleSeatPoint(SeatSide);
	if (!InteractionPoint || !SeatPoint)
	{
		return false;
	}

	const FTransform EntryInteractionTransform = InteractionPoint->GetComponentTransform();
	const FTransform ExitInteractionTransform =
		bVehicleInteractionExitInProgress && bHasRuntimeVehicleExitInteractionTransform
			? RuntimeVehicleExitInteractionTransform
			: (ExitInteractionPoint ? ExitInteractionPoint->GetComponentTransform() : EntryInteractionTransform);

	MotionWarpingComponent->AddOrUpdateWarpTargetFromTransform(NAME_VehicleWarpInteraction, EntryInteractionTransform);
	MotionWarpingComponent->AddOrUpdateWarpTargetFromTransform(NAME_VehicleExitWarpInteraction, ExitInteractionTransform);
	// Seat intentionally carries the full world Z. The montage Motion Warping window for this target must keep bIgnoreZAxis=false.
	MotionWarpingComponent->AddOrUpdateWarpTargetFromTransform(NAME_VehicleWarpSeat, SeatPoint->GetComponentTransform());
	return true;
}

void AMyGASPCharacter::AttachToVehicleTransitionFrame(
	ACitySampleVehicleBase* Vehicle,
	const ECitySampleVehicleEntrySide SeatSide,
	const bool bSnapToSeat,
	const TCHAR* Phase)
{
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None)
	{
		return;
	}

	USceneComponent* const SeatPoint = Vehicle->GetVehicleSeatPoint(SeatSide);
	USceneComponent* const InteractionPoint = Vehicle->GetVehicleInteractionPoint(SeatSide);
	USceneComponent* TransitionFrame = bSnapToSeat ? SeatPoint : InteractionPoint;
	if (TransitionFrame == nullptr)
	{
		TransitionFrame = SeatPoint;
	}
	if (TransitionFrame == nullptr)
	{
		TransitionFrame = Vehicle->GetMesh();
	}
	if (TransitionFrame == nullptr)
	{
		return;
	}

	if (UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
	{
		CharMoveComp->StopMovementImmediately();
	}

	if (UPrimitiveComponent* RootPrimitive = Cast<UPrimitiveComponent>(GetRootComponent()))
	{
		if (RootPrimitive->IsSimulatingPhysics())
		{
			RootPrimitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
			RootPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}

	const FAttachmentTransformRules AttachRules =
		bSnapToSeat ? FAttachmentTransformRules::SnapToTargetNotIncludingScale : FAttachmentTransformRules::KeepWorldTransform;
	AttachToComponent(TransitionFrame, AttachRules);
	UpdateVehicleMotionWarpTargets(Vehicle, SeatSide);

	MyGASPVehicleSeatAttachmentDebug::AppendLine(
		this,
		FString::Printf(
			TEXT("TRANSITION_FRAME phase=%s character=%s vehicle=%s frame=%s snapToSeat=%d actorLoc=%s frameLoc=%s"),
			Phase ? Phase : TEXT("None"),
			*GetName(),
			*MyGASPVehicleSeatAttachmentDebug::ObjectName(Vehicle),
			*MyGASPVehicleSeatAttachmentDebug::ComponentName(TransitionFrame),
			bSnapToSeat ? 1 : 0,
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(GetActorLocation()),
			*MyGASPVehicleSeatAttachmentDebug::FormatVector(TransitionFrame->GetComponentLocation())));
	LogVehicleSeatAttachmentDebug(Phase);
}

void AMyGASPCharacter::MaintainSeatedVehicleAttachmentIntegrity()
{
	if (!bVehicleInteractionSeated || bVehicleInteractionTransitionActive || bVehicleInteractionExitInProgress)
	{
		return;
	}

	ACitySampleVehicleBase* const Vehicle = ActiveVehicleInteraction.Vehicle;
	const ECitySampleVehicleEntrySide SeatSide = ActiveVehicleInteraction.SeatSide;
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None)
	{
		return;
	}

	USceneComponent* const SeatPoint = Vehicle->GetVehicleSeatPoint(SeatSide);
	USceneComponent* const Root = GetRootComponent();
	if (!SeatPoint || !Root)
	{
		return;
	}

	bool bStateRepaired = false;
	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		if (CapsuleComp->GetCollisionEnabled() != ECollisionEnabled::NoCollision)
		{
			CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			bStateRepaired = true;
		}
	}

	if (UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
	{
		if (CharMoveComp->MovementMode != MOVE_Flying)
		{
			CharMoveComp->SetMovementMode(MOVE_Flying);
			bStateRepaired = true;
		}

		if (!CharMoveComp->Velocity.IsNearlyZero())
		{
			CharMoveComp->StopMovementImmediately();
			bStateRepaired = true;
		}
	}

	if (CameraBoom && CameraBoom->bDoCollisionTest)
	{
		CameraBoom->bDoCollisionTest = false;
		bStateRepaired = true;
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		const FVector MeshRelativeLocation = MeshComp->GetRelativeLocation();
		if (bHasPreVehicleInteractionState &&
			(MeshRelativeLocation.ContainsNaN() || !MeshRelativeLocation.Equals(PreVehicleMeshRelativeLocation, 5.0f)))
		{
			MeshComp->SetRelativeLocationAndRotation(PreVehicleMeshRelativeLocation, PreVehicleMeshRelativeRotation);
			bStateRepaired = true;
		}
	}

	const FVector ActorLocation = GetActorLocation();
	const FVector RootRelativeLocation = Root->GetRelativeLocation();
	const FRotator RootRelativeRotation = Root->GetRelativeRotation();
	const bool bInvalidTransform =
		ActorLocation.ContainsNaN() ||
		RootRelativeLocation.ContainsNaN() ||
		RootRelativeRotation.ContainsNaN();
	const bool bAttachedToSeat = Root->GetAttachParent() == SeatPoint;
	const bool bRelativeDrift =
		!RootRelativeLocation.IsNearlyZero(2.0f) ||
		!RootRelativeRotation.Equals(FRotator::ZeroRotator, 1.0f);
	const float DistToSeat = bInvalidTransform ? TNumericLimits<float>::Max() : FVector::Dist(ActorLocation, SeatPoint->GetComponentLocation());
	const bool bTooFarFromSeat = DistToSeat > 10.0f;

	if (!bAttachedToSeat || bRelativeDrift || bTooFarFromSeat || bInvalidTransform)
	{
		AttachToVehicleTransitionFrame(Vehicle, SeatSide, true, TEXT("SEATED_STATE_REPAIRED"));
		return;
	}

	if (bStateRepaired)
	{
		UpdateVehicleMotionWarpTargets(Vehicle, SeatSide);
		MyGASPVehicleSeatAttachmentDebug::AppendLine(
			this,
			FString::Printf(
				TEXT("SEATED_STATE_REPAIRED character=%s vehicle=%s stateOnly=1 distToSeat=%.1f"),
				*GetName(),
				*MyGASPVehicleSeatAttachmentDebug::ObjectName(Vehicle),
				DistToSeat));
		LogVehicleSeatAttachmentDebug(TEXT("SEATED_STATE_REPAIRED"));
	}
}

void AMyGASPCharacter::UpdateVehicleTransitionStability(float DeltaSeconds)
{
	(void)DeltaSeconds;

	if (!bVehicleInteractionTransitionActive)
	{
		return;
	}

	ACitySampleVehicleBase* const Vehicle = ActiveVehicleInteraction.Vehicle;
	const ECitySampleVehicleEntrySide SeatSide = ActiveVehicleInteraction.SeatSide;
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None)
	{
		return;
	}

	UpdateVehicleMotionWarpTargets(Vehicle, SeatSide);

	USceneComponent* const SeatPoint = Vehicle->GetVehicleSeatPoint(SeatSide);
	USceneComponent* const InteractionPoint = Vehicle->GetVehicleInteractionPoint(SeatSide);
	USceneComponent* const Root = GetRootComponent();
	const FVector ActorLocation = GetActorLocation();
	const bool bInvalidTransform = ActorLocation.ContainsNaN();
	const float DistToSeat = (!bInvalidTransform && SeatPoint) ? FVector::Dist(ActorLocation, SeatPoint->GetComponentLocation()) : 0.0f;
	const float DistToInteraction =
		(!bInvalidTransform && InteractionPoint) ? FVector::Dist(ActorLocation, InteractionPoint->GetComponentLocation()) : TNumericLimits<float>::Max();
	const float Speed = GetVelocity().Size();
	const bool bAttachedUnderVehicle = Root && Vehicle->GetRootComponent() && Root->IsAttachedTo(Vehicle->GetRootComponent());
	const bool bTooFarFromSeat = SeatPoint && DistToSeat > VehicleTransitionMaxSeatDistanceCm;
	const bool bTooFastForTransition = Speed > VehicleTransitionMaxSpeedCmPerSecond;
	const bool bNeedsRecovery = bInvalidTransform || bTooFarFromSeat || bTooFastForTransition;

	if (bNeedsRecovery)
	{
		USceneComponent* RecoveryPoint = nullptr;
		if (bVehicleInteractionExitInProgress || bVehicleInteractionSeated)
		{
			RecoveryPoint = SeatPoint;
		}
		else
		{
			RecoveryPoint =
				SeatPoint && DistToSeat <= VehicleTransitionSeatRecoveryDistanceCm
					? SeatPoint
					: (InteractionPoint ? InteractionPoint : SeatPoint);
		}

		if (RecoveryPoint)
		{
			SetActorLocationAndRotation(
				RecoveryPoint->GetComponentLocation(),
				RecoveryPoint->GetComponentRotation(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics);
		}

		if (UCharacterMovementComponent* CharMoveComp = GetCharacterMovement())
		{
			CharMoveComp->StopMovementImmediately();
		}

		if (UPrimitiveComponent* RootPrimitive = Cast<UPrimitiveComponent>(GetRootComponent()))
		{
			if (RootPrimitive->IsSimulatingPhysics())
			{
				RootPrimitive->SetPhysicsLinearVelocity(FVector::ZeroVector);
				RootPrimitive->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
		}

		const bool bSnapToSeat = bVehicleInteractionExitInProgress || bVehicleInteractionSeated;
		AttachToVehicleTransitionFrame(Vehicle, SeatSide, bSnapToSeat, TEXT("TRANSITION_STABILIZED"));
		MyGASPVehicleSeatAttachmentDebug::AppendLine(
			this,
			FString::Printf(
				TEXT("TRANSITION_STABILITY_RECOVERED character=%s vehicle=%s invalidTransform=%d tooFar=%d tooFast=%d distToSeat=%.1f distToInteraction=%.1f speed=%.1f recoveryPoint=%s"),
				*GetName(),
				*MyGASPVehicleSeatAttachmentDebug::ObjectName(Vehicle),
				bInvalidTransform ? 1 : 0,
				bTooFarFromSeat ? 1 : 0,
				bTooFastForTransition ? 1 : 0,
				DistToSeat,
				DistToInteraction,
				Speed,
				*MyGASPVehicleSeatAttachmentDebug::ComponentName(RecoveryPoint)));
		return;
	}

	if (!bAttachedUnderVehicle)
	{
		const bool bSnapToSeat = bVehicleInteractionExitInProgress || bVehicleInteractionSeated;
		AttachToVehicleTransitionFrame(Vehicle, SeatSide, bSnapToSeat, TEXT("TRANSITION_REATTACHED"));
	}
}

bool AMyGASPCharacter::ResolveVehicleInteractionTargetFromTrace(FCitySampleVehicleInteractionTarget& OutTarget) const
{
	OutTarget.Reset();

	UWorld* const World = GetWorld();
	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	if (World == nullptr || Forward.IsNearlyZero() || VehicleEntryTraceDistance <= 0.0f)
	{
		return false;
	}

	const FVector TraceStart = GetActorLocation() + FVector(0.0f, 0.0f, VehicleEntryTraceHeightOffset);
	const FVector TraceEnd = TraceStart + Forward * VehicleEntryTraceDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(VehicleEntryForwardTrace), false, this);
	QueryParams.AddIgnoredActor(this);

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Vehicle);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, TraceStart, TraceEnd, ObjectQueryParams, QueryParams);

	for (const FHitResult& Hit : Hits)
	{
		ACitySampleVehicleBase* Vehicle = Cast<ACitySampleVehicleBase>(Hit.GetActor());
		if (!Vehicle && Hit.GetComponent())
		{
			Vehicle = Cast<ACitySampleVehicleBase>(Hit.GetComponent()->GetOwner());
		}

		if (!IsValid(Vehicle))
		{
			continue;
		}

		if (Vehicle->IsVehicleInteractionOccupied())
		{
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Character VehicleTrace blocked character=%s vehicle=%s reason=Occupied"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(Vehicle)));
			continue;
		}

		if (ResolveVehicleInteractionSideFromTraceHit(Vehicle, Hit.ImpactPoint, OutTarget))
		{
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Character VehicleTrace resolved character=%s vehicle=%s side=%d hit=%s"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(Vehicle),
					static_cast<int32>(OutTarget.SeatSide),
					*Hit.ImpactPoint.ToCompactString()));
			return true;
		}
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character VehicleTrace failed character=%s start=%s end=%s reason=NoUsableVehicleHit"),
			*GetName(),
			*TraceStart.ToCompactString(),
			*TraceEnd.ToCompactString()));
	return false;
}

bool AMyGASPCharacter::ResolveVehicleInteractionSideFromTraceHit(
	ACitySampleVehicleBase* Vehicle,
	const FVector& HitLocation,
	FCitySampleVehicleInteractionTarget& OutTarget) const
{
	(void)HitLocation;
	OutTarget.Reset();

	if (!IsValid(Vehicle))
	{
		return false;
	}

	const USceneComponent* const DriverPoint = Vehicle->GetVehicleInteractionPoint(ECitySampleVehicleEntrySide::Driver);
	if (DriverPoint == nullptr)
	{
		return false;
	}

	const ECitySampleVehicleEntrySide SeatSide = ECitySampleVehicleEntrySide::Driver;
	const USceneComponent* const InteractionPoint = DriverPoint;
	const FVector CharacterLocation = GetActorLocation();
	const FVector InteractionLocation = InteractionPoint->GetComponentLocation();
	const float DoorDistance = FVector::Dist2D(CharacterLocation, InteractionLocation);
	if (VehicleEntryTraceMaxDoorDistance > 0.0f && DoorDistance > VehicleEntryTraceMaxDoorDistance)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character VehicleTrace blocked character=%s vehicle=%s side=%d reason=DoorTooFar distance=%.1f max=%.1f"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide),
				DoorDistance,
				VehicleEntryTraceMaxDoorDistance));
		return false;
	}

	const FVector Forward = GetActorForwardVector().GetSafeNormal2D();
	const FVector ToDoor = (InteractionLocation - CharacterLocation).GetSafeNormal2D();
	const float FacingDot = FVector::DotProduct(Forward, ToDoor);
	if (FacingDot < VehicleEntryTraceMinFacingDot)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character VehicleTrace blocked character=%s vehicle=%s side=%d reason=NotFacingDoor dot=%.2f min=%.2f"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide),
				FacingDot,
				VehicleEntryTraceMinFacingDot));
		return false;
	}

	OutTarget.Vehicle = Vehicle;
	OutTarget.SeatSide = SeatSide;
	return true;
}

bool AMyGASPCharacter::BeginAnimatedVehicleEntry()
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return false;
	}

	FCitySampleVehicleInteractionTarget EntryTarget = VehicleInteractionCandidate;
	if (bUseVehicleEntryForwardTrace)
	{
		if (!ResolveVehicleInteractionTargetFromTrace(EntryTarget))
		{
			VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character AnimatedEntry failed character=%s reason=TraceTarget"), *GetName()));
			return false;
		}
	}

	if (!EntryTarget.IsValid())
	{
		VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character AnimatedEntry failed character=%s reason=NoCandidate"), *GetName()));
		return false;
	}

	if (ShouldSkipVehicleEntryAnimationForWantedPressure())
	{
		return BeginInstantVehicleEntryForWantedPressure(EntryTarget);
	}

	ACitySampleVehicleBase* const Vehicle = EntryTarget.Vehicle;
	const ECitySampleVehicleEntrySide SeatSide = EntryTarget.SeatSide;
	UAnimMontage* const EnterMontage = GetVehicleEnterMontage(SeatSide);
	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!IsValid(Vehicle) || !EnterMontage || !AnimInstance)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character AnimatedEntry failed character=%s vehicle=%s side=%d montage=%s animInstance=%s"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide),
				*VehicleInteractionDebug::GetObjectName(EnterMontage),
				*VehicleInteractionDebug::GetObjectName(AnimInstance)));
		return false;
	}

	if (!UpdateVehicleMotionWarpTargets(Vehicle, SeatSide))
	{
		VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character AnimatedEntry failed character=%s reason=WarpTargets"), *GetName()));
		return false;
	}

	InterruptWeaponFire();
	ClearActiveMovementBlockReact();
	ApplyVehicleTransitionState();

	ActiveVehicleInteraction = EntryTarget;
	VehicleInteractionCandidate.Reset();
	bVehicleInteractionTransitionActive = true;
	bVehicleInteractionExitInProgress = false;
	ActiveVehicleInteractionMontage = EnterMontage;
	BindVehicleMontageNotify();
	AttachToVehicleTransitionFrame(Vehicle, SeatSide, false, TEXT("ENTRY_TRANSITION_ATTACHED"));
	LogVehicleSeatAttachmentDebug(TEXT("ENTRY_BEGIN"));

	const float PlayedDuration = AnimInstance->Montage_Play(EnterMontage);
	if (PlayedDuration <= 0.0f)
	{
		bVehicleInteractionTransitionActive = false;
		bVehicleInteractionExitInProgress = false;
		ActiveVehicleInteraction.Reset();
		ActiveVehicleInteractionMontage = nullptr;
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		UnbindVehicleMontageNotify();
		RestorePreVehicleInteractionState();
		return false;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::HandleVehicleInteractionMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, EnterMontage);
	Vehicle->PlayVehicleDoorEnterMontage(SeatSide);
	return true;
}

bool AMyGASPCharacter::BeginInstantVehicleEntryForWantedPressure(const FCitySampleVehicleInteractionTarget& EntryTarget)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated || !EntryTarget.IsValid())
	{
		return false;
	}

	ACitySampleVehicleBase* const Vehicle = EntryTarget.Vehicle;
	const ECitySampleVehicleEntrySide SeatSide = EntryTarget.SeatSide;
	if (!IsValid(Vehicle) || SeatSide != ECitySampleVehicleEntrySide::Driver)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character InstantEntry failed character=%s vehicle=%s side=%d reason=InvalidTarget"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
		return false;
	}

	InterruptWeaponFire();
	ClearActiveMovementBlockReact();

	if (!Vehicle->CompleteInstantVehicleEntry(this, SeatSide))
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character InstantEntry failed character=%s vehicle=%s side=%d reason=VehicleRejected"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
		return false;
	}

	VehicleInteractionCandidate.Reset();
	LogVehicleSeatAttachmentDebug(TEXT("INSTANT_ENTRY_COMPLETE"));
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character InstantEntry complete character=%s vehicle=%s side=%d reason=WantedPressure"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Vehicle),
			static_cast<int32>(SeatSide)));
	return true;
}

bool AMyGASPCharacter::ShouldSkipVehicleEntryAnimationForWantedPressure() const
{
	const UWorld* const World = GetWorld();
	const UCrimeSubsystem* const CrimeSubsystem = World ? World->GetSubsystem<UCrimeSubsystem>() : nullptr;
	return CrimeSubsystem && CrimeSubsystem->GetWantedLevel() >= 3;
}

bool AMyGASPCharacter::BeginAnimatedVehicleExitFromVehicle(
	ACitySampleVehicleBase* Vehicle,
	const ECitySampleVehicleEntrySide SeatSide,
	UAnimMontage* OverrideExitMontage,
	const bool bUseEmergencyExitTransform)
{
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None || bVehicleInteractionTransitionActive)
	{
		return false;
	}

	UAnimMontage* const ExitMontage = OverrideExitMontage ? OverrideExitMontage : GetVehicleExitMontage(SeatSide);
	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!ExitMontage || !AnimInstance)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character AnimatedExit failed character=%s vehicle=%s side=%d montage=%s animInstance=%s"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide),
				*VehicleInteractionDebug::GetObjectName(ExitMontage),
				*VehicleInteractionDebug::GetObjectName(AnimInstance)));
		return false;
	}

	FTransform SafeExitTransform;
	if (!Vehicle->ResolveSafeVehicleExitTransform(SeatSide, this, SafeExitTransform, bUseEmergencyExitTransform))
	{
		ClearRuntimeVehicleExitInteractionTransform();
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character AnimatedExit failed character=%s vehicle=%s side=%d reason=NoSafeExitTransform"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
		return false;
	}
	SetRuntimeVehicleExitInteractionTransform(SafeExitTransform);

	ApplyVehicleTransitionState();
	ActiveVehicleInteraction.Vehicle = Vehicle;
	ActiveVehicleInteraction.SeatSide = SeatSide;
	bVehicleInteractionTransitionActive = true;
	bVehicleInteractionExitInProgress = true;
	ActiveVehicleInteractionMontage = ExitMontage;
	AttachToVehicleTransitionFrame(Vehicle, SeatSide, true, TEXT("EXIT_TRANSITION_RESEATED"));
	SetVehicleDriverVisualHidden(false);
	StopVehicleDriveLoop(VehicleDriveLoopBlendOutSeconds);
	LogVehicleSeatAttachmentDebug(TEXT("EXIT_BEGIN"));
	BindVehicleMontageNotify();
	if (!UpdateVehicleMotionWarpTargets(Vehicle, SeatSide))
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character AnimatedExit continuingWithoutWarpTargets character=%s vehicle=%s side=%d"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
	}

	const float PlayedDuration = AnimInstance->Montage_Play(ExitMontage);
	if (PlayedDuration <= 0.0f)
	{
		bVehicleInteractionTransitionActive = false;
		bVehicleInteractionExitInProgress = false;
		ActiveVehicleInteraction.Reset();
		ActiveVehicleInteractionMontage = nullptr;
		ClearRuntimeVehicleExitInteractionTransform();
		StopVehicleDriveLoop(0.0f);
		UnbindVehicleMontageNotify();
		RestorePreVehicleInteractionState();
		return false;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::HandleVehicleInteractionMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, ExitMontage);
	return true;
}

bool AMyGASPCharacter::BeginReleasedVehicleExitMontageFromVehicle(
	ACitySampleVehicleBase* Vehicle,
	const ECitySampleVehicleEntrySide SeatSide,
	UAnimMontage* OverrideExitMontage,
	const bool bUseEmergencyExitTransform)
{
	if (!IsValid(Vehicle) || SeatSide == ECitySampleVehicleEntrySide::None || bVehicleInteractionTransitionActive)
	{
		return false;
	}

	UAnimMontage* const ExitMontage = OverrideExitMontage ? OverrideExitMontage : GetVehicleExitMontage(SeatSide);
	UAnimInstance* const AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!ExitMontage || !AnimInstance)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character ReleasedAnimatedExit failed character=%s vehicle=%s side=%d montage=%s animInstance=%s"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide),
				*VehicleInteractionDebug::GetObjectName(ExitMontage),
				*VehicleInteractionDebug::GetObjectName(AnimInstance)));
		return false;
	}

	FTransform SafeExitTransform;
	if (!Vehicle->ResolveSafeVehicleExitTransform(SeatSide, this, SafeExitTransform, bUseEmergencyExitTransform))
	{
		ClearRuntimeVehicleExitInteractionTransform();
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character ReleasedAnimatedExit failed character=%s vehicle=%s side=%d reason=NoSafeExitTransform"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(Vehicle),
				static_cast<int32>(SeatSide)));
		return false;
	}

	SetRuntimeVehicleExitInteractionTransform(SafeExitTransform);
	ActiveVehicleInteraction.Vehicle = Vehicle;
	ActiveVehicleInteraction.SeatSide = SeatSide;
	bVehicleInteractionExitInProgress = true;
	UpdateVehicleMotionWarpTargets(Vehicle, SeatSide);

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorTransform(SafeExitTransform, false, nullptr, ETeleportType::TeleportPhysics);
	StabilizeVehicleExitOrientation(SafeExitTransform.GetRotation().Rotator());
	bVehicleInteractionTransitionActive = false;
	bVehicleInteractionSeated = false;
	bVehicleInteractionExitInProgress = false;
	ForceClearVehicleDrivePoseForExit();
	RestorePreVehicleInteractionState();
	ApplyReleasedVehicleExitCollisionGuard(Vehicle);
	ActiveVehicleInteraction.Reset();
	ActiveVehicleInteractionMontage = ExitMontage;
	UpdateCrosshairVisibility();
	LogVehicleSeatAttachmentDebug(TEXT("RELEASED_EXIT_BEGIN"));

	const float PlayedDuration = AnimInstance->Montage_Play(ExitMontage);
	if (PlayedDuration <= 0.0f)
	{
		ActiveVehicleInteractionMontage = nullptr;
		ClearRuntimeVehicleExitInteractionTransform();
		ClearReleasedVehicleExitCollisionGuard();
		InitializeSeatedVehicleInteraction(Vehicle, SeatSide);
		return false;
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::HandleReleasedVehicleExitMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, ExitMontage);
	return true;
}

void AMyGASPCharacter::FinalizeAnimatedVehicleEntry(ACitySampleVehicleBase* Vehicle, const ECitySampleVehicleEntrySide SeatSide)
{
	if (ActiveVehicleInteraction.Vehicle != Vehicle || ActiveVehicleInteraction.SeatSide != SeatSide)
	{
		return;
	}

	bVehicleInteractionTransitionActive = false;
	bVehicleInteractionSeated = true;
	bVehicleInteractionExitInProgress = false;
	ActiveVehicleInteractionMontage = nullptr;
	UnbindVehicleMontageNotify();
	UpdateCrosshairVisibility();
	LogVehicleSeatAttachmentDebug(TEXT("ENTRY_FINAL"));
}

void AMyGASPCharacter::FinalizeAnimatedVehicleExit(ACitySampleVehicleBase* Vehicle)
{
	if (ActiveVehicleInteraction.Vehicle != Vehicle)
	{
		return;
	}

	LogVehicleSeatAttachmentDebug(TEXT("EXIT_FINAL_BEFORE_DETACH"));
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	StabilizeVehicleExitOrientation(GetActorRotation());
	bVehicleInteractionTransitionActive = false;
	bVehicleInteractionSeated = false;
	bVehicleInteractionExitInProgress = false;
	ForceClearVehicleDrivePoseForExit();
	RestorePreVehicleInteractionState();
	ActiveVehicleInteraction.Reset();
	ActiveVehicleInteractionMontage = nullptr;
	ClearRuntimeVehicleExitInteractionTransform();
	UnbindVehicleMontageNotify();
	UpdateCrosshairVisibility();
	LogVehicleSeatAttachmentDebug(TEXT("EXIT_FINAL_AFTER_DETACH"));
}

void AMyGASPCharacter::ForceStopVehicleDriveLoopForVehicleExit(const float BlendOutSeconds)
{
	StopVehicleDriveLoop(BlendOutSeconds);

	if (BlendOutSeconds <= KINDA_SMALL_NUMBER)
	{
		if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			if (AnimInstance->Montage_IsActive(nullptr))
			{
				AnimInstance->Montage_Stop(0.0f);
				VehicleInteractionDebug::Write(
					this,
					FString::Printf(
						TEXT("Character VehicleDrivePose clearedRemainingMontages character=%s reason=InstantVehicleExit"),
						*GetName()));
			}
		}
	}

}

void AMyGASPCharacter::HandleVehicleDoorClosedAnimNotify()
{
	ACitySampleVehicleBase* const Vehicle = ActiveVehicleInteraction.Vehicle;
	if (!IsValid(Vehicle) || !bVehicleInteractionTransitionActive || bVehicleInteractionExitInProgress)
	{
		return;
	}

	Vehicle->CompleteAnimatedVehicleEntry(this, ActiveVehicleInteraction.SeatSide);
}

void AMyGASPCharacter::HandleVehicleExitCompletedAnimNotify()
{
	ACitySampleVehicleBase* const Vehicle = ActiveVehicleInteraction.Vehicle;
	if (!IsValid(Vehicle) || !bVehicleInteractionTransitionActive || !bVehicleInteractionExitInProgress)
	{
		return;
	}

	Vehicle->CompleteAnimatedVehicleExit(this);
}

void AMyGASPCharacter::HandleVehicleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	(void)BranchingPointPayload;

	if (!bVehicleInteractionExitInProgress && NotifyName == NAME_VehicleDoorClosedNotify)
	{
		HandleVehicleDoorClosedAnimNotify();
		return;
	}

	if (bVehicleInteractionExitInProgress && NotifyName == NAME_VehicleExitCompletedNotify)
	{
		HandleVehicleExitCompletedAnimNotify();
	}
}

void AMyGASPCharacter::HandleVehicleInteractionMontageEnded(UAnimMontage* Montage, const bool bInterrupted)
{
	if (Montage != ActiveVehicleInteractionMontage || !bVehicleInteractionTransitionActive)
	{
		return;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character VehicleMontageEnded without required notify character=%s montage=%s interrupted=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Montage),
			bInterrupted ? 1 : 0));

	ACitySampleVehicleBase* const Vehicle = ActiveVehicleInteraction.Vehicle;
	const ECitySampleVehicleEntrySide SeatSide = ActiveVehicleInteraction.SeatSide;
	if (IsValid(Vehicle))
	{
		if (bVehicleInteractionExitInProgress)
		{
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Character AnimatedExit fallbackComplete character=%s vehicle=%s montage=%s interrupted=%d"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(Vehicle),
					*VehicleInteractionDebug::GetObjectName(Montage),
					bInterrupted ? 1 : 0));
			Vehicle->CompleteAnimatedVehicleExit(this);
			return;
		}

		if (SeatSide != ECitySampleVehicleEntrySide::None)
		{
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Character AnimatedEntry fallbackComplete character=%s vehicle=%s side=%d montage=%s interrupted=%d"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(Vehicle),
					static_cast<int32>(SeatSide),
					*VehicleInteractionDebug::GetObjectName(Montage),
					bInterrupted ? 1 : 0));
			Vehicle->CompleteAnimatedVehicleEntry(this, SeatSide);
			return;
		}
	}

	bVehicleInteractionTransitionActive = false;
	bVehicleInteractionExitInProgress = false;
	ActiveVehicleInteraction.Reset();
	ActiveVehicleInteractionMontage = nullptr;
	ClearRuntimeVehicleExitInteractionTransform();
	StopVehicleDriveLoop(VehicleDriveLoopBlendOutSeconds);
	RestorePreVehicleInteractionState();
	UnbindVehicleMontageNotify();
}

void AMyGASPCharacter::HandleReleasedVehicleExitMontageEnded(UAnimMontage* Montage, const bool bInterrupted)
{
	if (Montage != ActiveVehicleInteractionMontage)
	{
		return;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character ReleasedAnimatedExit montageEnded character=%s montage=%s interrupted=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(Montage),
			bInterrupted ? 1 : 0));

	ActiveVehicleInteractionMontage = nullptr;
	ClearRuntimeVehicleExitInteractionTransform();
	ClearReleasedVehicleExitCollisionGuard();
	LogVehicleSeatAttachmentDebug(TEXT("RELEASED_EXIT_END"));
}

void AMyGASPCharacter::ConfigureDeathHandling(
	const bool bInAutoRespawnOnDeath,
	const bool bInUseDeathCamera,
	const bool bInUseDamageScreenFade)
{
	bAutoRespawnOnDeath = bInAutoRespawnOnDeath;
	bUseDeathCamera = bInUseDeathCamera;
	bUseDamageScreenFade = bInUseDamageScreenFade;

	if (!bAutoRespawnOnDeath)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(AutoRespawnTimerHandle);
		}
	}
}

void AMyGASPCharacter::HandlePlayerDeath()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	SetCurrentHealthValue(0.0f);
	bSprintHeld = false;
	bAimHeld = false;
	bWeaponFireInputHeld = false;
	bQueuedWeaponFire = false;
	bTransientFireReady = false;
	bPreserveTransientFireReadyUntilReloadEnds = false;
	bWasMovementBlockReactBlockedLastTick = false;
	bVehicleImpactRagdollActive = false;
	LastMovementBlockReactMontage = nullptr;
	ClearActiveMovementBlockReact();
	SetCanBeDamaged(false);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	CancelQueuedWeaponFire();
	InterruptWeaponFire();
	ClearTransientFireReady();

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StopFireInput();
	}

	DropEquippedWeaponOnDeath();

	if (WeaponInventoryComponent)
	{
		WeaponInventoryComponent->UnequipActiveWeapon();
	}

	if (WeaponStateComponent)
	{
		WeaponStateComponent->ForceWeaponState(EWeaponState::Unarmed);
	}

	if (IsPlayerControlled())
	{
		if (UWorld* World = GetWorld())
		{
			if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
			{
				CrimeSubsystem->ClearWantedState(TEXT("PlayerDeath"));
			}
		}
	}

	StopJumping();
	UnCrouch();

	const bool bCanStartDeathRagdoll = bUseDeathRagdoll && IsRagdollingAllowedToStart();
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		if (!bCanStartDeathRagdoll)
		{
			MoveComp->DisableMovement();
		}
	}

	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
	}

	SetGameplayInputEnabled(false);
	if (bCanStartDeathRagdoll)
	{
		StartRagdolling();
	}

	BeginDeathPresentation();

	if (bAutoRespawnOnDeath && GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AutoRespawnTimerHandle);
		const float RespawnDelay = FMath::Max(AutoRespawnDelaySeconds, DeathFadeDelaySeconds + DeathFadeOutDuration + 0.15f);
		GetWorld()->GetTimerManager().SetTimer(
			AutoRespawnTimerHandle,
			this,
			&ThisClass::RespawnPlayer,
			RespawnDelay,
			false);
	}
}

void AMyGASPCharacter::BeginDeathPresentation()
{
	PlayDamageFeedback(true);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DamageScreenFadeResetTimerHandle);
		World->GetTimerManager().ClearTimer(DeathFadeTimerHandle);
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (PlayerController && PlayerController->IsLocalController() && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(
			0.0f,
			0.0f,
			0.0f,
			FLinearColor::Black,
			false,
			false);
	}

	if (PlayerController && PlayerController->IsLocalController() && bUseDeathCamera)
	{
		FVector CurrentViewLocation = FollowCamera ? FollowCamera->GetComponentLocation() : GetActorLocation();
		FRotator CurrentViewRotation = FollowCamera ? FollowCamera->GetComponentRotation() : GetActorRotation();
		PlayerController->GetPlayerViewPoint(CurrentViewLocation, CurrentViewRotation);

		DeathCameraPlanarForward = CurrentViewRotation.Vector().GetSafeNormal2D();
		if (DeathCameraPlanarForward.IsNearlyZero())
		{
			DeathCameraPlanarForward = GetActorForwardVector().GetSafeNormal2D();
		}

		DeathCameraPlanarRight = FRotationMatrix(FRotator(0.0f, DeathCameraPlanarForward.Rotation().Yaw, 0.0f)).GetUnitAxis(EAxis::Y);
		if (DeathCameraPlanarRight.IsNearlyZero())
		{
			DeathCameraPlanarRight = FVector::RightVector;
		}

		if (!DeathCameraActor)
		{
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = this;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnParameters.ObjectFlags |= RF_Transient;
			DeathCameraActor = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CurrentViewLocation, CurrentViewRotation, SpawnParameters);
		}

		if (DeathCameraActor)
		{
			DeathCameraActor->SetActorLocationAndRotation(CurrentViewLocation, CurrentViewRotation);
			PlayerController->SetViewTargetWithBlend(
				DeathCameraActor,
				DeathCameraBlendInDuration,
				EViewTargetBlendFunction::VTBlend_EaseInOut,
				2.0f,
				false);
		}
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(
			DeathFadeTimerHandle,
			this,
			&ThisClass::BeginDeathFadeOut,
			FMath::Max(0.0f, DeathFadeDelaySeconds),
			false);
	}
}

FTransform AMyGASPCharacter::ResolveRespawnTransform() const
{
	if (AActor* PlayerStartActor = UGameplayStatics::GetActorOfClass(this, APlayerStart::StaticClass()))
	{
		return PlayerStartActor->GetActorTransform();
	}

	return InitialSpawnTransform;
}

FVector AMyGASPCharacter::ResolveDeathCameraFocusLocation() const
{
	static const FName HeadBoneName(TEXT("head"));
	static const FName SpineBoneName(TEXT("spine_03"));
	static const FName PelvisBoneName(TEXT("pelvis"));

	if (const USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		if (MeshComponent->GetBoneIndex(HeadBoneName) != INDEX_NONE)
		{
			return MeshComponent->GetSocketLocation(HeadBoneName) + FVector(0.0f, 0.0f, DeathCameraFocusHeightOffset);
		}

		if (MeshComponent->GetBoneIndex(SpineBoneName) != INDEX_NONE)
		{
			return MeshComponent->GetSocketLocation(SpineBoneName) + FVector(0.0f, 0.0f, DeathCameraFocusHeightOffset);
		}

		if (MeshComponent->GetBoneIndex(PelvisBoneName) != INDEX_NONE)
		{
			return MeshComponent->GetSocketLocation(PelvisBoneName) + FVector(0.0f, 0.0f, DeathCameraFocusHeightOffset);
		}
	}

	return GetActorLocation() + FVector(0.0f, 0.0f, 50.0f + DeathCameraFocusHeightOffset);
}

void AMyGASPCharacter::PlayDamageFeedback(const bool bFatal)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	if (USoundBase* FeedbackSound = bFatal ? DeathFeedbackSound : DamageTakenSound)
	{
		UGameplayStatics::PlaySound2D(this, FeedbackSound);
	}

	if (!bUseDamageScreenFade || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DamageScreenFadeResetTimerHandle);
	}

	if (bFatal)
	{
		return;
	}

	if (DamageScreenFadeAlpha <= 0.0f)
	{
		return;
	}

	PlayerController->PlayerCameraManager->StartCameraFade(
		0.0f,
		DamageScreenFadeAlpha,
		DamageScreenFadeInDuration,
		DamageScreenFadeColor,
		false,
		true);

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(
			DamageScreenFadeResetTimerHandle,
			this,
			&ThisClass::ClearDamageScreenFade,
			FMath::Max(DamageScreenFadeInDuration, 0.01f),
			false);
	}
}

void AMyGASPCharacter::ClearDamageScreenFade()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalController() || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	if (DamageScreenFadeAlpha <= 0.0f)
	{
		return;
	}

	PlayerController->PlayerCameraManager->StartCameraFade(
		DamageScreenFadeAlpha,
		0.0f,
		DamageScreenFadeOutDuration,
		DamageScreenFadeColor,
		false,
		false);
}

void AMyGASPCharacter::UpdateDeathCamera(const float DeltaSeconds)
{
	if (!bIsDead || !DeathCameraActor)
	{
		return;
	}

	const FVector FocusLocation = ResolveDeathCameraFocusLocation();
	const FVector DesiredLocation =
		FocusLocation
		- (DeathCameraPlanarForward * DeathCameraDistance)
		+ (DeathCameraPlanarRight * DeathCameraSideOffset)
		+ FVector(0.0f, 0.0f, DeathCameraHeightOffset);
	const FVector CurrentLocation = DeathCameraActor->GetActorLocation();
	const FVector NewLocation = DeltaSeconds > 0.0f
		? FMath::VInterpTo(CurrentLocation, DesiredLocation, DeltaSeconds, DeathCameraApproachInterpSpeed)
		: DesiredLocation;
	const FRotator DesiredRotation = (FocusLocation - NewLocation).Rotation();
	const FRotator NewRotation = DeltaSeconds > 0.0f
		? FMath::RInterpTo(DeathCameraActor->GetActorRotation(), DesiredRotation, DeltaSeconds, DeathCameraLookAtInterpSpeed)
		: DesiredRotation;

	DeathCameraActor->SetActorLocationAndRotation(NewLocation, NewRotation);
}

void AMyGASPCharacter::BeginDeathFadeOut()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalController() || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	PlayerController->PlayerCameraManager->StartCameraFade(
		0.0f,
		1.0f,
		DeathFadeOutDuration,
		FLinearColor::Black,
		false,
		true);
}

void AMyGASPCharacter::DropEquippedWeaponOnDeath()
{
	if (!bDropEquippedWeaponOnDeath)
	{
		return;
	}

	const EWeaponState CurrentWeaponState = WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed;
	if (CurrentWeaponState == EWeaponState::Unarmed)
	{
		return;
	}

	UWeaponDefinition* ActiveWeaponDefinition = GetActiveWeaponDefinition();
	if (!ActiveWeaponDefinition || !ActiveWeaponDefinition->PickupStaticMesh)
	{
		return;
	}

	USkeletalMeshComponent* PresentationMesh = GetWeaponPresentationMeshForState(CurrentWeaponState);
	if (!PresentationMesh || !PresentationMesh->IsVisible())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FTransform SpawnTransform = PresentationMesh->GetComponentTransform();
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	SpawnParameters.ObjectFlags |= RF_Transient;

	ADroppedWeaponActor* DroppedWeaponActor = World->SpawnActor<ADroppedWeaponActor>(
		ADroppedWeaponActor::StaticClass(),
		SpawnTransform,
		SpawnParameters);
	if (!DroppedWeaponActor)
	{
		return;
	}

	const FVector Forward = PresentationMesh->GetForwardVector().GetSafeNormal();
	const FVector Right = PresentationMesh->GetRightVector().GetSafeNormal();
	const FVector Up = FVector::UpVector;
	const FVector CharacterVelocity = GetVelocity();
	const float LateralDirection = FMath::FRandRange(-1.0f, 1.0f);
	const FVector DropImpulse =
		CharacterVelocity
		+ (Forward * DroppedWeaponForwardImpulse)
		+ (Right * DroppedWeaponRandomLateralImpulse * LateralDirection)
		+ (Up * DroppedWeaponUpImpulse);

	const FVector AngularImpulse(
		FMath::FRandRange(-DroppedWeaponRandomAngularImpulse, DroppedWeaponRandomAngularImpulse),
		FMath::FRandRange(-DroppedWeaponRandomAngularImpulse, DroppedWeaponRandomAngularImpulse),
		FMath::FRandRange(-DroppedWeaponRandomAngularImpulse, DroppedWeaponRandomAngularImpulse));
	DroppedWeaponActor->InitializeDroppedWeapon(
		ActiveWeaponDefinition->PickupStaticMesh,
		SpawnTransform,
		DropImpulse,
		AngularImpulse,
		DroppedWeaponLifeSpanSeconds);
}

void AMyGASPCharacter::DestroyDeathCameraActor()
{
	if (DeathCameraActor)
	{
		DeathCameraActor->Destroy();
		DeathCameraActor = nullptr;
	}
}

void AMyGASPCharacter::RespawnPlayer()
{
	const FTransform RespawnTransform = ResolveRespawnTransform();
	APlayerController* PlayerController = Cast<APlayerController>(GetController());

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(DeathFadeTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(DamageScreenFadeResetTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	if (LocomotionAction == LocomotionActionTags::Ragdoll)
	{
		StopRagdolling();
		if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInstance->Montage_Stop(0.0f);
		}
	}

	if (PlayerController && PlayerController->IsLocalController())
	{
		PlayerController->SetViewTarget(this);
	}

	DestroyDeathCameraActor();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->SetMovementMode(MOVE_Walking);
		MoveComp->StopMovementImmediately();
	}

	SetActorLocationAndRotation(
		RespawnTransform.GetLocation(),
		RespawnTransform.GetRotation(),
		false,
		nullptr,
		ETeleportType::TeleportPhysics);

	if (PlayerController)
	{
		PlayerController->SetControlRotation(RespawnTransform.GetRotation().Rotator());
	}

	SetCurrentHealthValue(MaxHealth);
	bIsDead = false;
	bSprintHeld = false;
	bAimHeld = false;
	bWeaponFireInputHeld = false;
	bQueuedWeaponFire = false;
	bTransientFireReady = false;
	bPreserveTransientFireReadyUntilReloadEnds = false;
	NextAllowedDamageHitReactionTime = -1000.0;
	bWasMovementBlockReactBlockedLastTick = false;
	bVehicleImpactRagdollActive = false;
	NextAllowedMovementBlockReactTime = -1000.0;
	LastMovementBlockReactMontage = nullptr;
	ClearActiveMovementBlockReact();
	SetCanBeDamaged(true);
	ConfigureDamageCollision();

	RefreshDesiredGait();
	RefreshRotationMode();
	ConfigureGameplayController();
	ApplyOverlayModeForWeaponState(WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed);
	ApplyWeaponPresentationState(WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed);
	SetGameplayInputEnabled(true);
	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();

	if (PlayerController && PlayerController->IsLocalController() && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(
			1.0f,
			0.0f,
			RespawnFadeInDuration,
			FLinearColor::Black,
			false,
			false);
	}
}

void AMyGASPCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (WeaponStateComponent)
	{
		WeaponStateComponent->OnWeaponStateChanged.RemoveDynamic(this, &ThisClass::HandleWeaponStateChanged);
	}

	if (WeaponInventoryComponent)
	{
		WeaponInventoryComponent->OnActiveWeaponChanged.RemoveDynamic(this, &ThisClass::HandleActiveWeaponChanged);
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->OnReloadStateChanged.RemoveAll(this);
	}

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(QueuedWeaponFireTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(TransientFireReadyTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(DamageScreenFadeResetTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(DeathFadeTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(AutoRespawnTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(VehicleImpactRagdollRecoveryTimerHandle);
	}

	if (CrosshairWidget)
	{
		CrosshairWidget->RemoveFromParent();
		CrosshairWidget = nullptr;
	}

	DestroyDeathCameraActor();
	UnbindVehicleMontageNotify();
	bWasMovementBlockReactBlockedLastTick = false;
	bVehicleImpactRagdollActive = false;
	LastMovementBlockReactMontage = nullptr;
	ClearActiveMovementBlockReact();

	Super::EndPlay(EndPlayReason);
}

void AMyGASPCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character PossessedBy character=%s controller=%s class=%s"), *GetName(), *VehicleInteractionDebug::GetObjectName(NewController), *VehicleInteractionDebug::GetClassName(NewController)));

	ConfigureGameplayController();
	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();
}

void AMyGASPCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character OnRep_Controller character=%s controller=%s"), *GetName(), *VehicleInteractionDebug::GetObjectName(Controller)));

	ConfigureGameplayController();
	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();
}

void AMyGASPCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character PawnClientRestart character=%s controller=%s"), *GetName(), *VehicleInteractionDebug::GetObjectName(Controller)));

	ConfigureGameplayController();
	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();
}

void AMyGASPCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsDead)
	{
		UpdateDeathCamera(DeltaSeconds);
		return;
	}

	if (bVehicleInteractionTransitionActive)
	{
		UpdateVehicleTransitionStability(DeltaSeconds);
	}
	MaintainSeatedVehicleAttachmentIntegrity();

	if (APlayerController* const PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		const APawn* const PlayerPawn = PlayerController->GetPawn();
		const bool bPlayerControllerDrivingVehicle = PlayerPawn && PlayerPawn->IsA<ACitySampleVehicleBase>();
		if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated || bPlayerControllerDrivingVehicle)
		{
			LogVehicleSeatAttachmentDebug(TEXT("TICK"));
		}
	}

	RefreshRotationMode();
	UpdateAimCamera(DeltaSeconds);
	UpdateMovementBlockReactState();
	TryTriggerMovementBlockReact();

	const bool bShouldInterruptWeaponFire =
		IsWeaponFireBlockedByMovement() &&
		(bWeaponFireInputHeld || bQueuedWeaponFire || (WeaponFireComponent && WeaponFireComponent->IsFireHeld()));
	if (bShouldInterruptWeaponFire)
	{
		InterruptWeaponFire();
	}
}

void AMyGASPCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character SetupPlayerInputComponent delegatedToController character=%s inputComponent=%s controller=%s"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(PlayerInputComponent),
			*VehicleInteractionDebug::GetObjectName(Controller)));
}

void AMyGASPCharacter::MoveInput(const FInputActionValue& Value)
{
	static int32 MoveLogCount = 0;

	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (!Controller)
	{
		return;
	}

	const FVector2D MovementValue = Value.Get<FVector2D>();
	const FVector2D MovementInputScale = GetMovementInputScaleValue(MovementValue);
	const bool bHasMovementIntent = !MovementInputScale.IsNearlyZero();

	if (LocomotionAction == LocomotionActionTags::Ragdoll)
	{
		if (bHasMovementIntent)
		{
			TryRecoverFromVehicleImpactRagdollInput();
		}
		return;
	}

	if (IsMovementBlockReactActive())
	{
		if (IsMovementBlockReactHeld())
		{
			if (bHasMovementIntent)
			{
				if (UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement())
				{
					CharacterMovementComponent->StopMovementImmediately();
				}
			}

			return;
		}

		if (bHasMovementIntent)
		{
			CancelMovementBlockReactIfAllowed();
		}
	}

	if (MoveLogCount < 5)
	{
		++MoveLogCount;
			}

	const FRotator ControlRotation = Controller->GetControlRotation();
	const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	if (!FMath::IsNearlyZero(MovementInputScale.X))
	{
		AddMovementInput(ForwardDirection, MovementInputScale.X);
	}

	if (!FMath::IsNearlyZero(MovementInputScale.Y))
	{
		AddMovementInput(RightDirection, MovementInputScale.Y);
	}
}

void AMyGASPCharacter::LookInput(const FInputActionValue& Value)
{
	static int32 LookLogCount = 0;

	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	const FVector2D LookValue = Value.Get<FVector2D>();

	if (LookLogCount < 5)
	{
		++LookLogCount;
			}

	AddControllerYawInput(LookValue.X);
	AddControllerPitchInput(-LookValue.Y);
}

void AMyGASPCharacter::StartJumpInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (LocomotionAction == LocomotionActionTags::Ragdoll)
	{
		if (!TryRecoverFromVehicleImpactRagdollInput())
		{
			StopRagdolling();
		}
		return;
	}

	if (IsDoingTraversal())
	{
		InterruptWeaponFire();
		return;
	}

	const FTraversalResult TraversalResult = TryTraversalAction();
	const bool bTraversalStarted = !TraversalResult.bTraversalCheckFailed && !TraversalResult.bMontageSelectionFailed;
	if (bTraversalStarted)
	{
		InterruptWeaponFire();
		return;
	}

	if (CanJump())
	{
		InterruptWeaponFire();
		Jump();
	}
}

void AMyGASPCharacter::InteractVehicleInput(const FInputActionValue& Value)
{
	(void)Value;

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character InteractVehicleInput character=%s transition=%d seated=%d candidateVehicle=%s candidateSide=%d activeVehicle=%s activeSide=%d"),
			*GetName(),
			bVehicleInteractionTransitionActive ? 1 : 0,
			bVehicleInteractionSeated ? 1 : 0,
			*VehicleInteractionDebug::GetObjectName(VehicleInteractionCandidate.Vehicle),
			static_cast<int32>(VehicleInteractionCandidate.SeatSide),
			*VehicleInteractionDebug::GetObjectName(ActiveVehicleInteraction.Vehicle),
			static_cast<int32>(ActiveVehicleInteraction.SeatSide)));

	if (bVehicleInteractionTransitionActive)
	{
		return;
	}

	if (bVehicleInteractionSeated && ActiveVehicleInteraction.Vehicle)
	{
		ActiveVehicleInteraction.Vehicle->RequestAnimatedVehicleExit();
		return;
	}

	BeginAnimatedVehicleEntry();
}

void AMyGASPCharacter::StopJumpInput(const FInputActionValue& Value)
{
	StopJumping();
}

void AMyGASPCharacter::StartSprintInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	bSprintHeld = true;
	RefreshDesiredGait();
}

void AMyGASPCharacter::StopSprintInput(const FInputActionValue& Value)
{
	bSprintHeld = false;
	RefreshDesiredGait();
}

void AMyGASPCharacter::ToggleCrouchInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	UCharacterMovementComponent* const CharMoveComp = GetCharacterMovement();
	if (!CharMoveComp)
	{
		return;
	}

	if (CharMoveComp->IsCrouching())
	{
		UnCrouch();
	}
	else if (CharMoveComp->IsMovingOnGround())
	{
		Crouch();
	}
}

void AMyGASPCharacter::StartAimInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (!HasArmedWeapon())
	{
		bAimHeld = false;
		return;
	}

	bAimHeld = true;
	ClearTransientFireReady();
	RefreshRotationMode();
	RefreshDesiredGait();
}

void AMyGASPCharacter::StopAimInput(const FInputActionValue& Value)
{
	bAimHeld = false;
	RefreshRotationMode();
	RefreshDesiredGait();
}

void AMyGASPCharacter::ToggleStrafeInput(const FInputActionValue& Value)
{
	bStrafeModeEnabled = !bStrafeModeEnabled;
	RefreshRotationMode();
}

void AMyGASPCharacter::StartWeaponFireInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (IsWeaponFireBlockedByMovement())
	{
		InterruptWeaponFire();
		return;
	}

	if (MineThrowComponent && MineThrowComponent->IsActiveMineEquipped())
	{
		bWeaponFireInputHeld = true;
		CancelQueuedWeaponFire();
		MineThrowComponent->StartThrowPreview();
		return;
	}

	bWeaponFireInputHeld = true;

	const bool bHasArmedWeapon = HasArmedWeapon();
	const bool bHadWeaponReadyBeforeInput = IsWeaponReadyActive();
	const UCharacterMovementComponent* CharacterMovementComponentRef = GetCharacterMovement();
	const bool bIsAirborne = CharacterMovementComponentRef && CharacterMovementComponentRef->IsFalling();

	if (!bAimHeld && bHasArmedWeapon)
	{
		ActivateTransientFireReady();
	}

	const bool bShouldDelayShotForFireReady = !bAimHeld &&
		bHasArmedWeapon &&
		!bHadWeaponReadyBeforeInput &&
		!bIsAirborne &&
		FireReadyShotDelay > 0.0f;
	if (bShouldDelayShotForFireReady)
	{
		CancelQueuedWeaponFire();
		bQueuedWeaponFire = true;

		if (!GetWorld())
		{
			BeginQueuedWeaponFire();
			return;
		}

		GetWorld()->GetTimerManager().SetTimer(
			QueuedWeaponFireTimerHandle,
			this,
			&ThisClass::BeginQueuedWeaponFire,
			FireReadyShotDelay,
			false);
		return;
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StartFireInput();
	}
}

void AMyGASPCharacter::StopWeaponFireInput(const FInputActionValue& Value)
{
	bWeaponFireInputHeld = false;
	CancelQueuedWeaponFire();

	if (MineThrowComponent && MineThrowComponent->IsThrowPreviewActive())
	{
		MineThrowComponent->ReleaseThrow();
		return;
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StopFireInput();
	}

	if (!bAimHeld)
	{
		ScheduleTransientFireReadyRelease();
	}
}

void AMyGASPCharacter::ReloadWeaponInput(const FInputActionValue& Value)
{
	if (WeaponFireComponent)
	{
		WeaponFireComponent->ReloadInput();
	}
}

void AMyGASPCharacter::SelectPistolInput(const FInputActionValue& Value)
{
	SelectWeaponSlot(0);
}

void AMyGASPCharacter::SelectRifleInput(const FInputActionValue& Value)
{
	SelectWeaponSlot(1);
}

void AMyGASPCharacter::SelectShotgunInput(const FInputActionValue& Value)
{
	SelectWeaponSlot(2);
}

void AMyGASPCharacter::SelectMineInput(const FInputActionValue& Value)
{
	SelectWeaponSlot(3);
}

void AMyGASPCharacter::DetonateMineInput(const FInputActionValue& Value)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (MineThrowComponent)
	{
		MineThrowComponent->DetonateActiveMines();
	}
}

void AMyGASPCharacter::NextWeaponInput(const FInputActionValue& Value)
{
	SelectNextWeapon();
}

void AMyGASPCharacter::PreviousWeaponInput(const FInputActionValue& Value)
{
	SelectPreviousWeapon();
}

void AMyGASPCharacter::SelectWeaponSlot(int32 SlotIndex)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (WeaponInventoryComponent)
	{
		WeaponInventoryComponent->SelectSlot(SlotIndex);
	}
}

void AMyGASPCharacter::RefreshDesiredGait()
{
	if (bSlowMovementWhileFireReady && bTransientFireReady && HasArmedWeapon() && !bAimHeld)
	{
		SetDesiredGait(GaitTags::Walk);
		return;
	}

	if (bSprintHeld && CanSprint())
	{
		SetDesiredGait(GaitTags::Sprint);
		return;
	}

	const AMyGamePlayerController* const MyController = Cast<AMyGamePlayerController>(Controller);
	SetDesiredGait(MyController && MyController->IsWalkModeEnabled() ? GaitTags::Walk : GaitTags::Run);
}

void AMyGASPCharacter::RefreshRotationMode()
{
	if (IsWeaponReadyActive())
	{
		SetRotationMode(RotationTags::Aim);
		return;
	}

	SetRotationMode((bStrafeModeEnabled || ShouldUseIdleTurnInPlace()) ? RotationTags::Strafe : RotationTags::OrientToMovement);
}

bool AMyGASPCharacter::ShouldUseIdleTurnInPlace() const
{
	if (!bEnableIdleTurnInPlace || MovementMode != MovementModeTags::Grounded || MovementState != MovementStateTags::Idle)
	{
		return false;
	}

	if (WeaponFireComponent && WeaponFireComponent->IsReloading())
	{
		return false;
	}

	const UCharacterMovementComponent* CharacterMovementComponentRef = GetCharacterMovement();
	return GetPendingMovementInputVector().IsNearlyZero() &&
		(!CharacterMovementComponentRef || CharacterMovementComponentRef->GetCurrentAcceleration().IsNearlyZero());
}

void AMyGASPCharacter::ConfigureGameplayController()
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController)
	{
		return;
	}

	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = false;
	PlayerController->bEnableClickEvents = false;
	PlayerController->bEnableMouseOverEvents = false;
	const bool bVehicleInputLocked = IsVehicleInteractionInputLocked();
	if (AMyGamePlayerController* const MyGamePlayerController = Cast<AMyGamePlayerController>(PlayerController))
	{
		MyGamePlayerController->SetVehicleInteractionInputLock(bVehicleInputLocked);
	}
	else if (bVehicleInputLocked)
	{
		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);
	}
	else
	{
		PlayerController->ResetIgnoreMoveInput();
		PlayerController->ResetIgnoreLookInput();
	}
}

void AMyGASPCharacter::LoadDefaultPresentationAssets()
{
	ResolveRuntimePresentationAssets();
}

void AMyGASPCharacter::LoadDefaultTraversalAssets()
{
	DefaultTraversalChooserTable = TSoftObjectPtr<UChooserTable>(FSoftObjectPath(MyGASPCharacterPaths::DefaultTraversalChooserTable));

	FSoftObjectPath CurrentChooserPath;
	if (TraversalComponent && GetTraversalChooserPath(TraversalComponent, CurrentChooserPath) &&
		(CurrentChooserPath.IsNull() || IsLegacyGASPALSPath(CurrentChooserPath)))
	{
		SetTraversalChooserPath(TraversalComponent, DefaultTraversalChooserTable);
	}
}

void AMyGASPCharacter::ResolveRuntimeTraversalAssets()
{
	if (!DefaultTraversalChooserTable.IsNull() && !TraversalComponent)
	{
		return;
	}

	if (DefaultTraversalChooserTable.IsNull())
	{
		DefaultTraversalChooserTable = TSoftObjectPtr<UChooserTable>(FSoftObjectPath(MyGASPCharacterPaths::DefaultTraversalChooserTable));
	}

	FSoftObjectPath CurrentChooserPath;
	if (TraversalComponent && GetTraversalChooserPath(TraversalComponent, CurrentChooserPath) &&
		(CurrentChooserPath.IsNull() || IsLegacyGASPALSPath(CurrentChooserPath)))
	{
		SetTraversalChooserPath(TraversalComponent, DefaultTraversalChooserTable);
			}

	if (TraversalComponent && GetTraversalChooserPath(TraversalComponent, CurrentChooserPath) && CurrentChooserPath.IsNull())
	{
			}
}

void AMyGASPCharacter::ResolveRuntimePresentationAssets()
{
	if (UObject* ResolvedOverlayChooser = LoadObject<UObject>(nullptr, MyGASPCharacterPaths::DefaultOverlayTable))
	{
		OverlayTable = reinterpret_cast<UChooserTable*>(ResolvedOverlayChooser);
	}

	if (UObject* ResolvedPoseChooser = LoadObject<UObject>(nullptr, MyGASPCharacterPaths::DefaultPoseTable))
	{
		PosesTable = reinterpret_cast<UChooserTable*>(ResolvedPoseChooser);
	}

	if (!DefaultPresentationMesh)
	{
		if (USkeletalMesh* ResolvedMesh = LoadObject<USkeletalMesh>(nullptr, MyGASPCharacterPaths::DefaultUEFNSkeletalMesh))
		{
			DefaultPresentationMesh = ResolvedMesh;
		}
	}

	if (!DefaultPresentationAnimClass)
	{
		if (UClass* ResolvedAnimClass = LoadClass<UAnimInstance>(nullptr, MyGASPCharacterPaths::DefaultMainAnimClass))
		{
			DefaultPresentationAnimClass = ResolvedAnimClass;
		}
	}

	if (!DefaultPresentationPostProcessAnimClass)
	{
		if (UClass* ResolvedPostProcessClass = LoadClass<UAnimInstance>(nullptr, MyGASPCharacterPaths::DefaultPostProcessAnimClass))
		{
			DefaultPresentationPostProcessAnimClass = ResolvedPostProcessClass;
		}
	}

	if (!DefaultPresentationPhysicsAsset)
	{
		if (UPhysicsAsset* ResolvedPhysicsAsset = LoadObject<UPhysicsAsset>(nullptr, MyGASPCharacterPaths::DefaultPhysicsAsset))
		{
			DefaultPresentationPhysicsAsset = ResolvedPhysicsAsset;
		}
	}

	ApplyPresentationDefaults(true);
}

void AMyGASPCharacter::LoadDefaultWeaponPresentationAssets()
{
	ResolveRuntimeWeaponPresentationAssets();
}

void AMyGASPCharacter::ResolveRuntimeWeaponPresentationAssets()
{
	if (!DefaultRiflePresentationMesh)
	{
		if (USkeletalMesh* ResolvedRifleMesh = LoadObject<USkeletalMesh>(nullptr, MyGASPCharacterPaths::DefaultRifleWeaponMesh))
		{
			DefaultRiflePresentationMesh = ResolvedRifleMesh;
		}
	}

	if (!DefaultPistolPresentationMesh)
	{
		if (USkeletalMesh* ResolvedPistolMesh = LoadObject<USkeletalMesh>(nullptr, MyGASPCharacterPaths::DefaultPistolWeaponMesh))
		{
			DefaultPistolPresentationMesh = ResolvedPistolMesh;
		}
	}

	ConfigureWeaponPresentationMesh(RiflePresentationMesh, DefaultRiflePresentationMesh);
	ConfigureWeaponPresentationMesh(PistolPresentationMesh, DefaultPistolPresentationMesh);
}

void AMyGASPCharacter::ApplyPresentationDefaults(bool bReplaceLegacyAssets)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	const USkeletalMesh* CurrentMesh = MeshComponent->GetSkeletalMeshAsset();
	const bool bNeedsMesh = !CurrentMesh || (bReplaceLegacyAssets && IsLegacyGASPALSAsset(CurrentMesh));
	if (bNeedsMesh && DefaultPresentationMesh)
	{
		MeshComponent->SetSkeletalMesh(DefaultPresentationMesh, false);
			}

	const UClass* CurrentAnimClass = MeshComponent->GetAnimClass();
	const bool bNeedsMainAnimClass =
		!IsGASPCompatibleAnimClass(CurrentAnimClass) || (bReplaceLegacyAssets && IsLegacyGASPALSAsset(CurrentAnimClass));
	if (bNeedsMainAnimClass && DefaultPresentationAnimClass)
	{
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComponent->SetAnimInstanceClass(DefaultPresentationAnimClass.Get());
			}

	const UClass* CurrentPostProcessClass = MeshComponent->GetPostProcessInstance()
		                                        ? MeshComponent->GetPostProcessInstance()->GetClass()
		                                        : MeshComponent->GetPostProcessAnimBPClassToBeUsed().Get();
	const bool bNeedsPostProcess =
		!CurrentPostProcessClass || (bReplaceLegacyAssets && IsLegacyGASPALSAsset(CurrentPostProcessClass));
	if (bNeedsPostProcess && DefaultPresentationPostProcessAnimClass)
	{
		MeshComponent->SetOverridePostProcessAnimBP(DefaultPresentationPostProcessAnimClass.Get(), true);
			}

	const UPhysicsAsset* CurrentPhysicsAsset = MeshComponent->GetPhysicsAsset();
	const bool bNeedsPhysicsAsset =
		!CurrentPhysicsAsset || (bReplaceLegacyAssets && IsLegacyGASPALSAsset(CurrentPhysicsAsset));
	if (bNeedsPhysicsAsset && DefaultPresentationPhysicsAsset)
	{
		MeshComponent->SetPhysicsAsset(DefaultPresentationPhysicsAsset, true);
			}

	HideDefaultUEFNMannequinMesh(MeshComponent);
}

void AMyGASPCharacter::ApplyWeaponPresentationState(EWeaponState NewWeaponState)
{
	const UWeaponDefinition* ActiveWeaponDefinition = GetActiveWeaponDefinition();
	const USkeletalMesh* RifleMeshAsset =
		(ActiveWeaponDefinition && ActiveWeaponDefinition->PresentationState == EWeaponState::Rifle &&
		 ActiveWeaponDefinition->EquippedSkeletalMesh)
			? ActiveWeaponDefinition->EquippedSkeletalMesh.Get()
			: DefaultRiflePresentationMesh.Get();
	const USkeletalMesh* PistolMeshAsset =
		(ActiveWeaponDefinition && ActiveWeaponDefinition->PresentationState == EWeaponState::Pistol &&
		 ActiveWeaponDefinition->EquippedSkeletalMesh)
			? ActiveWeaponDefinition->EquippedSkeletalMesh.Get()
			: DefaultPistolPresentationMesh.Get();

	ConfigureWeaponPresentationMesh(RiflePresentationMesh, const_cast<USkeletalMesh*>(RifleMeshAsset));
	ConfigureWeaponPresentationMesh(PistolPresentationMesh, const_cast<USkeletalMesh*>(PistolMeshAsset));

	SetWeaponPresentationVisible(RiflePresentationMesh, false);
	SetWeaponPresentationVisible(PistolPresentationMesh, false);

	switch (NewWeaponState)
	{
	case EWeaponState::Rifle:
		AttachWeaponPresentationMesh(RiflePresentationMesh, RiflePresentationSocketName);
		SetWeaponPresentationVisible(RiflePresentationMesh, true);
		break;

	case EWeaponState::Pistol:
		AttachWeaponPresentationMesh(PistolPresentationMesh, PistolPresentationSocketName);
		SetWeaponPresentationVisible(PistolPresentationMesh, true);
		break;

	case EWeaponState::Unarmed:
	default:
		break;
	}

	}

void AMyGASPCharacter::ConfigureWeaponPresentationMesh(USkeletalMeshComponent* MeshComponent, USkeletalMesh* MeshAsset) const
{
	if (!MeshComponent)
	{
		return;
	}

	if (MeshAsset && MeshComponent->GetSkeletalMeshAsset() != MeshAsset)
	{
		MeshComponent->SetSkeletalMesh(MeshAsset, false);
	}

	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetGenerateOverlapEvents(false);
	MeshComponent->SetVisibility(false, true);
	MeshComponent->SetHiddenInGame(true, true);
	MeshComponent->SetComponentTickEnabled(false);
}

void AMyGASPCharacter::AttachWeaponPresentationMesh(USkeletalMeshComponent* MeshComponent, FName SocketName) const
{
	if (!MeshComponent || !GetMesh())
	{
		return;
	}

	const FName ResolvedSocketName = GetMesh()->DoesSocketExist(SocketName) ? SocketName : NAME_None;
	if (ResolvedSocketName.IsNone())
	{
			}

	MeshComponent->AttachToComponent(
		GetMesh(),
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		ResolvedSocketName);
}

void AMyGASPCharacter::SetWeaponPresentationVisible(USkeletalMeshComponent* MeshComponent, bool bVisible) const
{
	if (!MeshComponent)
	{
		return;
	}

	MeshComponent->SetHiddenInGame(!bVisible, true);
	MeshComponent->SetVisibility(bVisible, true);
	MeshComponent->SetComponentTickEnabled(bVisible);
}

USkeletalMeshComponent* AMyGASPCharacter::GetWeaponPresentationMeshForState(EWeaponState WeaponState) const
{
	switch (WeaponState)
	{
	case EWeaponState::Rifle:
		return RiflePresentationMesh;

	case EWeaponState::Pistol:
		return PistolPresentationMesh;

	case EWeaponState::Unarmed:
	default:
		return nullptr;
	}
}

bool AMyGASPCharacter::BeginVehicleExitFromVehicle(ACitySampleVehicleBase* Vehicle, UDrivableVehicleComponent* DrivableComponent)
{
	(void)DrivableComponent;

	if (!IsValid(Vehicle) || ActiveVehicleInteraction.Vehicle != Vehicle)
	{
		return false;
	}

	FinalizeAnimatedVehicleExit(Vehicle);
	return true;
}

void AMyGASPCharacter::RequestWeaponState(EWeaponState NewWeaponState)
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (!WeaponStateComponent)
	{
		return;
	}

	WeaponStateComponent->RequestWeaponState(NewWeaponState);
}

void AMyGASPCharacter::SelectNextWeapon()
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (!WeaponInventoryComponent)
	{
		return;
	}

	WeaponInventoryComponent->SelectNextWeapon();
}

void AMyGASPCharacter::SelectPreviousWeapon()
{
	if (bVehicleInteractionTransitionActive || bVehicleInteractionSeated)
	{
		return;
	}

	if (!WeaponInventoryComponent)
	{
		return;
	}

	WeaponInventoryComponent->SelectPreviousWeapon();
}

UWeaponDefinition* AMyGASPCharacter::GetActiveWeaponDefinition() const
{
	return WeaponInventoryComponent ? WeaponInventoryComponent->GetActiveWeapon() : nullptr;
}

void AMyGASPCharacter::EnsureCrosshairWidget()
{
	if (CrosshairWidget || !CrosshairWidgetClass)
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	CrosshairWidget = CreateWidget<UUserWidget>(PlayerController, CrosshairWidgetClass);
	if (CrosshairWidget)
	{
		CrosshairWidget->AddToViewport(CrosshairWidgetZOrder);
		CrosshairWidget->SetVisibility(ESlateVisibility::Hidden);
		UpdateCrosshairVisibility();
	}
}

void AMyGASPCharacter::UpdateCrosshairVisibility() const
{
	if (!CrosshairWidget)
	{
		return;
	}

	const bool bShouldShowCrosshair =
		HasArmedWeapon() &&
		!bIsDead &&
		!bVehicleInteractionTransitionActive &&
		!bVehicleInteractionSeated;
	CrosshairWidget->SetVisibility(bShouldShowCrosshair ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

float AMyGASPCharacter::ResolveAimCameraBoomArmLength() const
{
	const UWeaponDefinition* ActiveWeaponDefinition = GetActiveWeaponDefinition();
	return ActiveWeaponDefinition
		? FMath::Max(0.0f, ActiveWeaponDefinition->AimCameraBoomArmLength)
		: AimCameraBoomArmLength;
}

float AMyGASPCharacter::ResolveAimCameraInterpSpeed() const
{
	const UWeaponDefinition* ActiveWeaponDefinition = GetActiveWeaponDefinition();
	return ActiveWeaponDefinition
		? FMath::Max(0.1f, ActiveWeaponDefinition->AimCameraInterpSpeed)
		: AimCameraInterpSpeed;
}

void AMyGASPCharacter::UpdateAimCamera(float DeltaSeconds)
{
	if (!CameraBoom)
	{
		return;
	}

	const bool bUseWeaponAimCamera = bAimHeld && HasArmedWeapon();
	const float TargetArmLength = bUseWeaponAimCamera ? ResolveAimCameraBoomArmLength() : DefaultCameraBoomArmLength;
	const float InterpSpeed = bUseWeaponAimCamera ? ResolveAimCameraInterpSpeed() : AimCameraInterpSpeed;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLength, DeltaSeconds, InterpSpeed);
}

void AMyGASPCharacter::BeginQueuedWeaponFire()
{
	bQueuedWeaponFire = false;

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(QueuedWeaponFireTimerHandle);
	}

	if (!bWeaponFireInputHeld || !HasArmedWeapon())
	{
		return;
	}

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StartFireInput();
	}
}

void AMyGASPCharacter::CancelQueuedWeaponFire()
{
	bQueuedWeaponFire = false;

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(QueuedWeaponFireTimerHandle);
	}
}

void AMyGASPCharacter::InterruptWeaponFire()
{
	const bool bHadFireIntent =
		bWeaponFireInputHeld ||
		bQueuedWeaponFire ||
		(WeaponFireComponent && WeaponFireComponent->IsFireHeld());

	bWeaponFireInputHeld = false;
	CancelQueuedWeaponFire();

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StopFireInput();
	}

	if (MineThrowComponent)
	{
		MineThrowComponent->CancelThrowPreview();
	}

	if (bHadFireIntent && !bAimHeld)
	{
		ScheduleTransientFireReadyRelease();
	}
}

void AMyGASPCharacter::HandleReloadStateChanged(const bool bIsReloading)
{
	if (bIsReloading)
	{
		if (!bAimHeld && bTransientFireReady)
		{
			bPreserveTransientFireReadyUntilReloadEnds = true;

			if (GetWorld())
			{
				GetWorld()->GetTimerManager().ClearTimer(TransientFireReadyTimerHandle);
			}
		}

		return;
	}

	if (!bPreserveTransientFireReadyUntilReloadEnds)
	{
		return;
	}

	bPreserveTransientFireReadyUntilReloadEnds = false;

	if (bAimHeld)
	{
		bTransientFireReady = false;
		RefreshRotationMode();
		RefreshDesiredGait();
		return;
	}

	if (bWeaponFireInputHeld)
	{
		ActivateTransientFireReady();
		return;
	}

	ClearTransientFireReady();
}

void AMyGASPCharacter::ActivateTransientFireReady()
{
	bTransientFireReady = true;

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TransientFireReadyTimerHandle);
	}

	RefreshRotationMode();
	RefreshDesiredGait();
}

void AMyGASPCharacter::ScheduleTransientFireReadyRelease()
{
	if (!bTransientFireReady)
	{
		return;
	}

	if (bPreserveTransientFireReadyUntilReloadEnds && WeaponFireComponent && WeaponFireComponent->IsReloading())
	{
		return;
	}

	if (!GetWorld())
	{
		ClearTransientFireReady();
		return;
	}

	if (FireReadyReleaseDelay <= 0.0f)
	{
		ClearTransientFireReady();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		TransientFireReadyTimerHandle,
		this,
		&ThisClass::ClearTransientFireReady,
		FireReadyReleaseDelay,
		false);
}

void AMyGASPCharacter::ClearTransientFireReady()
{
	if (bPreserveTransientFireReadyUntilReloadEnds && WeaponFireComponent && WeaponFireComponent->IsReloading())
	{
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().ClearTimer(TransientFireReadyTimerHandle);
		}

		return;
	}

	bTransientFireReady = false;

	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TransientFireReadyTimerHandle);
	}

	RefreshRotationMode();
	RefreshDesiredGait();
}

bool AMyGASPCharacter::HasArmedWeapon() const
{
	return WeaponInventoryComponent && WeaponInventoryComponent->HasActiveWeapon();
}

bool AMyGASPCharacter::IsCrowdThreatActive() const
{
	const EWeaponState CurrentWeaponState = WeaponStateComponent
		? WeaponStateComponent->GetCurrentWeaponState()
		: EWeaponState::Unarmed;
	const bool bWeaponPresented = CurrentWeaponState != EWeaponState::Unarmed;
	return bWeaponPresented || IsWeaponReadyActive();
}

bool AMyGASPCharacter::IsWeaponReadyActive() const
{
	return HasArmedWeapon() && (bAimHeld || bTransientFireReady);
}

bool AMyGASPCharacter::IsWeaponFireBlockedByMovement() const
{
	const UCharacterMovementComponent* CharacterMovementComponentRef = GetCharacterMovement();
	return IsDoingTraversal() || (CharacterMovementComponentRef && CharacterMovementComponentRef->IsFalling());
}

void AMyGASPCharacter::ApplyOverlayModeForWeaponState(EWeaponState NewWeaponState)
{
	FGameplayTag TargetOverlayMode = OverlayModeTags::Default;

	switch (NewWeaponState)
	{
	case EWeaponState::Rifle:
		TargetOverlayMode = OverlayModeTags::Rifle;
		break;

	case EWeaponState::Pistol:
		TargetOverlayMode = OverlayModeTags::PistolTwoHanded;
		break;

	case EWeaponState::Unarmed:
	default:
		TargetOverlayMode = OverlayModeTags::Default;
		break;
	}

	SetOverlayMode(TargetOverlayMode);

	}

void AMyGASPCharacter::RefreshWeaponOverlayAndPresentationState()
{
	const EWeaponState CurrentWeaponState =
		WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed;
	ApplyOverlayModeForWeaponState(CurrentWeaponState);
	ApplyWeaponPresentationState(CurrentWeaponState);
	UpdateCrosshairVisibility();
}

void AMyGASPCharacter::SetWeaponAimIntentActive(const bool bAimActive)
{
	const EWeaponState CurrentWeaponState =
		WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed;
	const UWeaponDefinition* ActiveWeaponDefinition = GetActiveWeaponDefinition();
	const bool bHasWeaponIntent =
		CurrentWeaponState != EWeaponState::Unarmed ||
		(ActiveWeaponDefinition && ActiveWeaponDefinition->PresentationState != EWeaponState::Unarmed);

	bAimHeld = bAimActive && bHasWeaponIntent;
	ClearTransientFireReady();
	RefreshRotationMode();
	RefreshDesiredGait();
}

void AMyGASPCharacter::HandleWeaponStateChanged(EWeaponState OldWeaponState, EWeaponState NewWeaponState)
{
	ApplyOverlayModeForWeaponState(NewWeaponState);
	ApplyWeaponPresentationState(NewWeaponState);
	UpdateCrosshairVisibility();

	const bool bWasUnarmed = (OldWeaponState == EWeaponState::Unarmed);
	const bool bWasArmed = (OldWeaponState == EWeaponState::Pistol) || (OldWeaponState == EWeaponState::Rifle);
	const bool bNowArmed = (NewWeaponState == EWeaponState::Pistol) || (NewWeaponState == EWeaponState::Rifle);
	const bool bNowUnarmed = (NewWeaponState == EWeaponState::Unarmed);
	if (bWasUnarmed && bNowArmed)
	{
		if (UWorld* World = GetWorld())
		{
			if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
			{
				FCrimeEvent CrimeEvent;
				CrimeEvent.Type = ECrimeEventType::WeaponDrawnInPublic;
				CrimeEvent.InstigatorActor = this;
				CrimeEvent.Location = GetActorLocation();
				CrimeEvent.Severity = 6.0f;
				CrimeEvent.TimeSeconds = World->GetTimeSeconds();
				CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);
			}
		}
	}
	else if (bWasArmed && bNowUnarmed)
	{
		if (UWorld* World = GetWorld())
		{
			if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
			{
				FCrimeEvent CrimeEvent;
				CrimeEvent.Type = ECrimeEventType::WeaponHolsteredInPublic;
				CrimeEvent.InstigatorActor = this;
				CrimeEvent.Location = GetActorLocation();
				CrimeEvent.Severity = 0.0f;
				CrimeEvent.TimeSeconds = World->GetTimeSeconds();
				CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);
			}
		}
	}
}

void AMyGASPCharacter::HandleActiveWeaponChanged(UWeaponDefinition* OldWeapon, UWeaponDefinition* NewWeapon, int32 NewActiveSlotIndex)
{
	CancelQueuedWeaponFire();

	if (WeaponFireComponent)
	{
		WeaponFireComponent->StopFireInput();
	}

	if (MineThrowComponent)
	{
		MineThrowComponent->CancelThrowPreview();
	}

	if (!NewWeapon)
	{
		bAimHeld = false;
		ClearTransientFireReady();
	}

	EnsureCrosshairWidget();
	UpdateCrosshairVisibility();

	const EWeaponState TargetWeaponState = NewWeapon ? NewWeapon->PresentationState : EWeaponState::Unarmed;
	const EWeaponState CurrentWeaponState = WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed;

	if (WeaponStateComponent && CurrentWeaponState != TargetWeaponState)
	{
		RequestWeaponState(TargetWeaponState);
		return;
	}

	ApplyOverlayModeForWeaponState(TargetWeaponState);
	ApplyWeaponPresentationState(TargetWeaponState);
}

void AMyGASPCharacter::HandleMovementBlockReactMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage && Montage == ActiveMovementBlockReactMontage)
	{
		ClearActiveMovementBlockReact();
	}
}

void AMyGASPCharacter::ValidateRuntimeAnimationSetup() const
{
	const USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Character ValidateRuntimeAnimationSetup skipped character=%s reason=NoMesh"), *GetName()));
		return;
	}

	const UClass* CurrentAnimClass = const_cast<USkeletalMeshComponent*>(MeshComponent)->GetAnimClass();
	const UMeshComponent* HeldObject =
		GetWeaponPresentationMeshForState(WeaponStateComponent ? WeaponStateComponent->GetCurrentWeaponState() : EWeaponState::Unarmed);

	const UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance();
	if (!AnimInstance)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character ValidateRuntimeAnimationSetup skipped character=%s mesh=%s animClass=%s heldObject=%s reason=NoAnimInstance"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(MeshComponent),
				CurrentAnimClass ? *CurrentAnimClass->GetName() : TEXT("None"),
				*VehicleInteractionDebug::GetObjectName(HeldObject)));
		return;
	}

	const UClass* AnimInstanceClass = AnimInstance->GetClass();
	const FObjectProperty* LocomotionTableProperty =
		CastField<FObjectProperty>(AnimInstanceClass->FindPropertyByName(TEXT("LocomotionTable")));
	const FObjectProperty* StateMachineTableProperty =
		CastField<FObjectProperty>(AnimInstanceClass->FindPropertyByName(TEXT("StateMachineTable")));
	if (!LocomotionTableProperty || !StateMachineTableProperty)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character ValidateRuntimeAnimationSetup incompatibleAnimClass character=%s animInstanceClass=%s locomotionProperty=%d stateMachineProperty=%d"),
				*GetName(),
				AnimInstanceClass ? *AnimInstanceClass->GetName() : TEXT("None"),
				LocomotionTableProperty ? 1 : 0,
				StateMachineTableProperty ? 1 : 0));
		return;
	}

	const UObject* LocomotionTableObject =
		LocomotionTableProperty ? LocomotionTableProperty->GetObjectPropertyValue_InContainer(AnimInstance) : nullptr;
	const UObject* StateMachineTableObject =
		StateMachineTableProperty ? StateMachineTableProperty->GetObjectPropertyValue_InContainer(AnimInstance) : nullptr;

	if (!LocomotionTableObject || !StateMachineTableObject)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Character ValidateRuntimeAnimationSetup missingTables character=%s animClass=%s locomotionTable=%s stateMachineTable=%s"),
				*GetName(),
				CurrentAnimClass ? *CurrentAnimClass->GetName() : TEXT("None"),
				*VehicleInteractionDebug::GetObjectName(LocomotionTableObject),
				*VehicleInteractionDebug::GetObjectName(StateMachineTableObject)));
		return;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Character ValidateRuntimeAnimationSetup ok character=%s animClass=%s animInstance=%s locomotionTable=%s stateMachineTable=%s heldObject=%s"),
			*GetName(),
			CurrentAnimClass ? *CurrentAnimClass->GetName() : TEXT("None"),
			*VehicleInteractionDebug::GetClassName(AnimInstance),
			*VehicleInteractionDebug::GetObjectName(LocomotionTableObject),
			*VehicleInteractionDebug::GetObjectName(StateMachineTableObject),
			*VehicleInteractionDebug::GetObjectName(HeldObject)));
}

bool AMyGASPCharacter::IsGASPCompatibleAnimClass(const UClass* AnimClass) const
{
	return AnimClass &&
		AnimClass->FindPropertyByName(TEXT("LocomotionTable")) &&
		AnimClass->FindPropertyByName(TEXT("StateMachineTable"));
}

bool AMyGASPCharacter::IsLegacyGASPALSAsset(const UObject* Asset)
{
	return Asset && Asset->GetPathName().StartsWith(TEXT("/GASPALS/"));
}
