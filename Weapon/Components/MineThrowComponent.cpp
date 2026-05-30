#include "MyGame/Weapon/Components/MineThrowComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MyGame/Weapon/Actors/MineActor.h"
#include "MyGame/Weapon/Actors/MineTrajectoryPreviewActor.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"

namespace
{
	bool HasMontageSection(const UAnimMontage* Montage, const FName SectionName)
	{
		return Montage && SectionName != NAME_None && Montage->GetSectionIndex(SectionName) != INDEX_NONE;
	}
}

UMineThrowComponent::UMineThrowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UMineThrowComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	WeaponInventoryComponent = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponInventoryComponent>() : nullptr;
}

void UMineThrowComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelThrowPreviewInternal(true);
	DestroyPreviewActor();
	ActiveMines.Reset();
	Super::EndPlay(EndPlayReason);
}

void UMineThrowComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bPreviewActive)
	{
		UpdatePreview();
	}

	if (bThrowReleaseRequested && ActiveThrowMontage && !bThrowCommitted)
	{
		if (IsCurrentThrowReleaseSection())
		{
			bThrowReleaseRequested = false;
			bThrowReleaseSectionStarted = true;
		}
		else if (CanJumpToThrowReleaseSection())
		{
			JumpToThrowReleaseSection();
		}
	}
}

bool UMineThrowComponent::IsActiveMineEquipped() const
{
	return GetActiveMineDefinition() != nullptr;
}

bool UMineThrowComponent::StartThrowPreview()
{
	UWeaponDefinition* MineDefinition = GetActiveMineDefinition();
	if (!IsValid(MineDefinition) || !HasMineAmmo())
	{
		CancelThrowPreview();
		return false;
	}

	if (bPreviewActive)
	{
		return true;
	}

	PreviewWeaponDefinition = MineDefinition;
	bThrowReleaseRequested = false;
	bThrowReleaseSectionStarted = false;
	bThrowHoldReadyReached = false;
	bThrowCommitted = false;
	bPreviewActive = true;
	SetComponentTickEnabled(true);
	UpdatePreview();
	TryStartThrowMontage(MineDefinition->MineConfig);
	return bPreviewActive;
}

bool UMineThrowComponent::ReleaseThrow()
{
	if (!bPreviewActive)
	{
		return false;
	}

	if (ActiveThrowMontage)
	{
		return RequestThrowMontageRelease();
	}

	return CommitThrow(true);
}

bool UMineThrowComponent::CommitThrow(const bool bStopMontageAfterCommit)
{
	if (!bPreviewActive || bThrowCommitted)
	{
		return false;
	}

	UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	if (!IsValid(MineDefinition) || !MineDefinition->IsThrowableMine() || !WeaponInventoryComponent || !OwnerCharacter)
	{
		CancelThrowPreviewInternal(bStopMontageAfterCommit);
		return false;
	}

	const FWeaponMineConfig MineConfig = MineDefinition->MineConfig;
	UpdatePreview();

	if (!HasMineAmmo() || !WeaponInventoryComponent->ConsumeAmmoForShot())
	{
		CancelThrowPreviewInternal(bStopMontageAfterCommit);
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		CancelThrowPreviewInternal(bStopMontageAfterCommit);
		return false;
	}

	TSubclassOf<AMineActor> MineActorClass = MineConfig.MineActorClass;
	if (!MineActorClass)
	{
		MineActorClass = AMineActor::StaticClass();
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerCharacter;
	SpawnParameters.Instigator = OwnerCharacter;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMineActor* MineActor = World->SpawnActor<AMineActor>(
		MineActorClass,
		LastLaunchLocation,
		LastLaunchVelocity.Rotation(),
		SpawnParameters);

	if (MineActor)
	{
		MineActor->InitializeMine(
			MineDefinition,
			MineConfig,
			LastLaunchVelocity,
			OwnerCharacter,
			OwnerCharacter->GetController());
		ActiveMines.Add(MineActor);
	}

	bThrowCommitted = MineActor != nullptr;
	CancelThrowPreviewInternal(bStopMontageAfterCommit);
	return MineActor != nullptr;
}

void UMineThrowComponent::CancelThrowPreview()
{
	CancelThrowPreviewInternal(true);
}

void UMineThrowComponent::CancelThrowPreviewInternal(const bool bStopThrowMontage)
{
	float ThrowMontageBlendOutSeconds = 0.12f;
	if (PreviewWeaponDefinition && PreviewWeaponDefinition->IsThrowableMine())
	{
		ThrowMontageBlendOutSeconds = FMath::Max(0.0f, PreviewWeaponDefinition->MineConfig.ThrowMontageCancelBlendOutSeconds);
	}

	bPreviewActive = false;
	bLastPathValid = false;
	PreviewWeaponDefinition = nullptr;
	LastPathResult = FPredictProjectilePathResult();
	LastLaunchLocation = FVector::ZeroVector;
	LastLaunchVelocity = FVector::ZeroVector;

	if (PreviewActor)
	{
		PreviewActor->HidePreview();
	}

	SetComponentTickEnabled(false);

	if (bStopThrowMontage && ActiveThrowMontage)
	{
		StopActiveThrowMontage(ThrowMontageBlendOutSeconds);
	}
}

void UMineThrowComponent::HandleThrowAnimNotify(const EMineThrowAnimNotifyEvent EventType)
{
	switch (EventType)
	{
	case EMineThrowAnimNotifyEvent::HoldReady:
		bThrowHoldReadyReached = true;
		if (bThrowReleaseRequested && ActiveThrowMontage && !bThrowCommitted)
		{
			if (!JumpToThrowReleaseSection())
			{
				CommitThrow(true);
			}
		}
		break;

	case EMineThrowAnimNotifyEvent::Throw:
		if (bPreviewActive && !bThrowCommitted)
		{
			CommitThrow(false);
		}
		break;

	case EMineThrowAnimNotifyEvent::End:
		if (bPreviewActive && !bThrowCommitted)
		{
			CancelThrowPreviewInternal(false);
		}
		ClearThrowMontageState();
		break;

	default:
		break;
	}
}

int32 UMineThrowComponent::DetonateActiveMines()
{
	CompactActiveMines();

	int32 DetonatedCount = 0;
	for (TWeakObjectPtr<AMineActor>& MineActorPtr : ActiveMines)
	{
		AMineActor* MineActor = MineActorPtr.Get();
		if (!IsValid(MineActor))
		{
			continue;
		}

		MineActor->Detonate();
		++DetonatedCount;
	}

	ActiveMines.Reset();
	return DetonatedCount;
}

int32 UMineThrowComponent::GetActiveMineCount() const
{
	int32 ActiveCount = 0;
	for (const TWeakObjectPtr<AMineActor>& MineActorPtr : ActiveMines)
	{
		if (MineActorPtr.IsValid())
		{
			++ActiveCount;
		}
	}

	return ActiveCount;
}

UWeaponDefinition* UMineThrowComponent::GetActiveMineDefinition() const
{
	UWeaponDefinition* ActiveWeapon = WeaponInventoryComponent ? WeaponInventoryComponent->GetActiveWeapon() : nullptr;
	return IsValid(ActiveWeapon) && ActiveWeapon->IsThrowableMine() ? ActiveWeapon : nullptr;
}

const FWeaponMineConfig* UMineThrowComponent::GetActiveMineConfig() const
{
	UWeaponDefinition* MineDefinition = GetActiveMineDefinition();
	return MineDefinition ? &MineDefinition->MineConfig : nullptr;
}

bool UMineThrowComponent::HasMineAmmo() const
{
	if (!WeaponInventoryComponent)
	{
		return false;
	}

	return WeaponInventoryComponent->GetActiveMagazineAmmo() > 0;
}

bool UMineThrowComponent::BuildLaunchData(
	const FWeaponMineConfig& Config,
	FVector& OutLaunchLocation,
	FVector& OutLaunchVelocity) const
{
	if (!OwnerCharacter)
	{
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;

	if (APlayerController* PlayerController = Cast<APlayerController>(OwnerCharacter->GetController()))
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		OwnerCharacter->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FVector AimDirection = ViewRotation.Vector().GetSafeNormal();
	if (AimDirection.IsNearlyZero())
	{
		return false;
	}

	const FVector CharacterLocation = OwnerCharacter->GetActorLocation();
	const FVector CharacterRight = OwnerCharacter->GetActorRightVector();
	OutLaunchLocation =
		CharacterLocation
		+ (AimDirection * Config.LaunchForwardOffset)
		+ (CharacterRight * Config.LaunchRightOffset)
		+ FVector(0.0f, 0.0f, Config.LaunchUpOffset);
	OutLaunchVelocity = AimDirection * FMath::Max(100.0f, Config.ThrowSpeed);
	return true;
}

bool UMineThrowComponent::PredictMinePath(
	const FWeaponMineConfig& Config,
	const FVector& LaunchLocation,
	const FVector& LaunchVelocity,
	FPredictProjectilePathResult& OutResult) const
{
	UWorld* World = GetWorld();
	if (!World || !OwnerCharacter)
	{
		return false;
	}

	FPredictProjectilePathParams PredictParams;
	PredictParams.StartLocation = LaunchLocation;
	PredictParams.LaunchVelocity = LaunchVelocity;
	PredictParams.ProjectileRadius = FMath::Max(0.1f, Config.CollisionRadius);
	PredictParams.MaxSimTime = FMath::Max(0.05f, Config.MaxPreviewSimTime);
	PredictParams.SimFrequency = FMath::Max(1.0f, Config.PreviewSimFrequency);
	PredictParams.TraceChannel = Config.TrajectoryTraceChannel;
	PredictParams.bTraceWithCollision = true;
	PredictParams.bTraceComplex = Config.bTraceComplexTrajectory;
	PredictParams.DrawDebugType = EDrawDebugTrace::None;
	PredictParams.OverrideGravityZ = World->GetGravityZ() * FMath::Max(0.0f, Config.GravityScale);
	PredictParams.ActorsToIgnore.Add(OwnerCharacter);

	return UGameplayStatics::PredictProjectilePath(World, PredictParams, OutResult);
}

void UMineThrowComponent::UpdatePreview()
{
	UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	if (!IsValid(MineDefinition) || !MineDefinition->IsThrowableMine())
	{
		CancelThrowPreview();
		return;
	}

	const FWeaponMineConfig& Config = MineDefinition->MineConfig;
	if (!BuildLaunchData(Config, LastLaunchLocation, LastLaunchVelocity))
	{
		CancelThrowPreview();
		return;
	}

	LastPathResult = FPredictProjectilePathResult();
	bLastPathValid = PredictMinePath(Config, LastLaunchLocation, LastLaunchVelocity, LastPathResult) &&
		LastPathResult.HitResult.bBlockingHit;

	AMineTrajectoryPreviewActor* ActivePreviewActor = GetOrSpawnPreviewActor(Config);
	if (ActivePreviewActor)
	{
		ActivePreviewActor->UpdatePreview(Config, LastPathResult, bLastPathValid);
	}
}

AMineTrajectoryPreviewActor* UMineThrowComponent::GetOrSpawnPreviewActor(const FWeaponMineConfig& Config)
{
	if (PreviewActor)
	{
		return PreviewActor;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	TSubclassOf<AMineTrajectoryPreviewActor> PreviewActorClass = Config.PreviewActorClass;
	if (!PreviewActorClass)
	{
		PreviewActorClass = AMineTrajectoryPreviewActor::StaticClass();
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = OwnerCharacter;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.ObjectFlags |= RF_Transient;

	PreviewActor = World->SpawnActor<AMineTrajectoryPreviewActor>(
		PreviewActorClass,
		FTransform::Identity,
		SpawnParameters);

	return PreviewActor;
}

void UMineThrowComponent::DestroyPreviewActor()
{
	if (PreviewActor)
	{
		PreviewActor->Destroy();
		PreviewActor = nullptr;
	}
}

void UMineThrowComponent::CompactActiveMines()
{
	ActiveMines.RemoveAll([](const TWeakObjectPtr<AMineActor>& MineActorPtr)
	{
		return !MineActorPtr.IsValid();
	});
}

bool UMineThrowComponent::TryStartThrowMontage(const FWeaponMineConfig& Config)
{
	if (!Config.bUseThrowMontage || !Config.ThrowMontage || ActiveThrowMontage)
	{
		return false;
	}

	UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (!AnimInstance)
	{
		return false;
	}

	const float PlayedDuration = AnimInstance->Montage_Play(Config.ThrowMontage, FMath::Max(0.01f, Config.ThrowMontagePlayRate));
	if (PlayedDuration <= 0.0f)
	{
		return false;
	}

	ActiveThrowMontage = Config.ThrowMontage;
	bThrowReleaseRequested = false;
	bThrowReleaseSectionStarted = false;
	bThrowHoldReadyReached = false;
	bThrowCommitted = false;

	if (HasMontageSection(ActiveThrowMontage, Config.ThrowStartSectionName))
	{
		AnimInstance->Montage_JumpToSection(Config.ThrowStartSectionName, ActiveThrowMontage);
	}

	if (HasMontageSection(ActiveThrowMontage, Config.ThrowStartSectionName) &&
		HasMontageSection(ActiveThrowMontage, Config.ThrowHoldLoopSectionName))
	{
		AnimInstance->Montage_SetNextSection(Config.ThrowStartSectionName, Config.ThrowHoldLoopSectionName, ActiveThrowMontage);
	}

	if (HasMontageSection(ActiveThrowMontage, Config.ThrowHoldLoopSectionName))
	{
		AnimInstance->Montage_SetNextSection(Config.ThrowHoldLoopSectionName, Config.ThrowHoldLoopSectionName, ActiveThrowMontage);
	}

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &ThisClass::HandleThrowMontageEnded);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, ActiveThrowMontage);
	return true;
}

bool UMineThrowComponent::RequestThrowMontageRelease()
{
	bThrowReleaseRequested = true;

	if (IsCurrentThrowReleaseSection())
	{
		bThrowReleaseRequested = false;
		bThrowReleaseSectionStarted = true;
		return true;
	}

	if (CanJumpToThrowReleaseSection())
	{
		return JumpToThrowReleaseSection();
	}

	const UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	const FWeaponMineConfig* Config = MineDefinition && MineDefinition->IsThrowableMine() ? &MineDefinition->MineConfig : nullptr;
	if (Config && !HasMontageSection(ActiveThrowMontage, Config->ThrowReleaseSectionName))
	{
		return CommitThrow(true);
	}

	RoutePendingReleaseThroughNextSection();
	return true;
}

bool UMineThrowComponent::CanJumpToThrowReleaseSection() const
{
	if (!ActiveThrowMontage)
	{
		return false;
	}

	const UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	const FWeaponMineConfig* Config = MineDefinition && MineDefinition->IsThrowableMine() ? &MineDefinition->MineConfig : nullptr;
	if (!Config || !HasMontageSection(ActiveThrowMontage, Config->ThrowReleaseSectionName))
	{
		return false;
	}

	if (bThrowHoldReadyReached)
	{
		return true;
	}

	const UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (!AnimInstance)
	{
		return false;
	}

	const FName CurrentSection = AnimInstance->Montage_GetCurrentSection(ActiveThrowMontage);
	return CurrentSection == Config->ThrowHoldLoopSectionName;
}

bool UMineThrowComponent::JumpToThrowReleaseSection()
{
	if (!ActiveThrowMontage)
	{
		return false;
	}

	const UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	const FWeaponMineConfig* Config = MineDefinition && MineDefinition->IsThrowableMine() ? &MineDefinition->MineConfig : nullptr;
	UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (!Config || !AnimInstance || !HasMontageSection(ActiveThrowMontage, Config->ThrowReleaseSectionName))
	{
		return false;
	}

	if (HasMontageSection(ActiveThrowMontage, Config->ThrowHoldLoopSectionName))
	{
		AnimInstance->Montage_SetNextSection(Config->ThrowHoldLoopSectionName, Config->ThrowReleaseSectionName, ActiveThrowMontage);
	}

	AnimInstance->Montage_JumpToSection(Config->ThrowReleaseSectionName, ActiveThrowMontage);
	bThrowReleaseRequested = false;
	bThrowReleaseSectionStarted = true;
	return true;
}

bool UMineThrowComponent::IsCurrentThrowReleaseSection() const
{
	if (!ActiveThrowMontage)
	{
		return false;
	}

	const UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	const FWeaponMineConfig* Config = MineDefinition && MineDefinition->IsThrowableMine() ? &MineDefinition->MineConfig : nullptr;
	const UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (!Config || !AnimInstance || !HasMontageSection(ActiveThrowMontage, Config->ThrowReleaseSectionName))
	{
		return false;
	}

	return AnimInstance->Montage_GetCurrentSection(ActiveThrowMontage) == Config->ThrowReleaseSectionName;
}

void UMineThrowComponent::RoutePendingReleaseThroughNextSection()
{
	if (!ActiveThrowMontage)
	{
		return;
	}

	const UWeaponDefinition* MineDefinition = PreviewWeaponDefinition ? PreviewWeaponDefinition.Get() : GetActiveMineDefinition();
	const FWeaponMineConfig* Config = MineDefinition && MineDefinition->IsThrowableMine() ? &MineDefinition->MineConfig : nullptr;
	UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (!Config || !AnimInstance || !HasMontageSection(ActiveThrowMontage, Config->ThrowReleaseSectionName))
	{
		return;
	}

	if (HasMontageSection(ActiveThrowMontage, Config->ThrowStartSectionName))
	{
		AnimInstance->Montage_SetNextSection(Config->ThrowStartSectionName, Config->ThrowReleaseSectionName, ActiveThrowMontage);
	}

	if (HasMontageSection(ActiveThrowMontage, Config->ThrowHoldLoopSectionName))
	{
		AnimInstance->Montage_SetNextSection(Config->ThrowHoldLoopSectionName, Config->ThrowReleaseSectionName, ActiveThrowMontage);
	}
}

void UMineThrowComponent::StopActiveThrowMontage(const float BlendOutSeconds)
{
	UAnimMontage* MontageToStop = ActiveThrowMontage;
	UAnimInstance* AnimInstance = GetOwnerAnimInstance();
	if (AnimInstance && MontageToStop && AnimInstance->Montage_IsPlaying(MontageToStop))
	{
		AnimInstance->Montage_Stop(FMath::Max(0.0f, BlendOutSeconds), MontageToStop);
	}

	ClearThrowMontageState();
}

void UMineThrowComponent::ClearThrowMontageState()
{
	ActiveThrowMontage = nullptr;
	bThrowReleaseRequested = false;
	bThrowReleaseSectionStarted = false;
	bThrowHoldReadyReached = false;
	bThrowCommitted = false;
}

void UMineThrowComponent::HandleThrowMontageEnded(UAnimMontage* Montage, const bool bInterrupted)
{
	if (!Montage || Montage != ActiveThrowMontage)
	{
		return;
	}

	if (bPreviewActive && !bThrowCommitted)
	{
		CancelThrowPreviewInternal(false);
	}

	ClearThrowMontageState();
}

UAnimInstance* UMineThrowComponent::GetOwnerAnimInstance() const
{
	const USkeletalMeshComponent* MeshComponent = OwnerCharacter ? OwnerCharacter->GetMesh() : nullptr;
	return MeshComponent ? MeshComponent->GetAnimInstance() : nullptr;
}
