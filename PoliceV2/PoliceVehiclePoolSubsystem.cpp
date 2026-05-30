#include "MyGame/PoliceV2/PoliceVehiclePoolSubsystem.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "MassActorPoolableInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "MyGame/PoliceV2/PoliceVehiclePoolProfile.h"
#include "MyGame/PoliceV2/PoliceVehicleSpatialValidation.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace
{
constexpr float PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds = 4.0f;
}

void UPoliceVehiclePoolSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (!GetWorld() || !DoesSupportWorldType(GetWorld()->WorldType))
	{
		return;
	}

	if (const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile())
	{
		DesiredWarmPoolCount = Profile->bEnableVehiclePool ? Profile->WarmPoolCount : 0;
	}
}

void UPoliceVehiclePoolSubsystem::Deinitialize()
{
	for (FPoliceVehiclePoolEntry& Entry : PoolEntries)
	{
		if (IsValid(Entry.Vehicle))
		{
			Entry.Vehicle->Destroy();
		}
	}
	PoolEntries.Reset();
	for (FPoliceDestroyedVehicleWreck& Wreck : DestroyedVehicleWrecks)
	{
		if (IsValid(Wreck.Vehicle))
		{
			Wreck.Vehicle->Destroy();
		}
	}
	DestroyedVehicleWrecks.Reset();

	Super::Deinitialize();
}

void UPoliceVehiclePoolSubsystem::Tick(float)
{
	if (!IsPoolEnabled())
	{
		return;
	}

	const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile();
	if (!Profile || !GetWorld())
	{
		return;
	}

	EnsureWarmPool(DesiredWarmPoolCount);

	const float CurrentTimeSeconds = GetWorld()->GetTimeSeconds();
	TickDestroyedVehicleWrecks(CurrentTimeSeconds, *Profile);

	for (int32 Index = PoolEntries.Num() - 1; Index >= 0; --Index)
	{
		FPoliceVehiclePoolEntry& Entry = PoolEntries[Index];
		if (Entry.State != EPoliceVehiclePoolEntryState::RetireVisualPending)
		{
			continue;
		}

		if (!IsValid(Entry.Vehicle))
		{
			PoolEntries.RemoveAtSwap(Index);
			continue;
		}

		if (CurrentTimeSeconds >= Entry.RetireFinishTimeSeconds)
		{
			CompleteVisualRetireToPool(Index, *Profile);
		}
	}
}

TStatId UPoliceVehiclePoolSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPoliceVehiclePoolSubsystem, STATGROUP_Tickables);
}

bool UPoliceVehiclePoolSubsystem::IsTickable() const
{
	return IsPoolEnabled();
}

bool UPoliceVehiclePoolSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPoliceVehiclePoolSubsystem::PrewarmForWantedLevel(const int32 WantedLevel)
{
	if (const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile())
	{
		DesiredWarmPoolCount = Profile->bEnableVehiclePool ? Profile->GetWarmPoolCountForWantedLevel(WantedLevel) : 0;
		if (CanManagePoolActors())
		{
			EnsureWarmPool(DesiredWarmPoolCount);
		}
	}
}

ACitySampleVehicleBase* UPoliceVehiclePoolSubsystem::AcquireVehicle(
	const FTransform& SpawnTransform,
	const FPolicePursuitV2SpawnLaneGraphInfo& SpawnLaneGraphInfo,
	FString* OutReason,
	FPolicePursuitV2SpawnLaneGraphInfo* OutAcquiredLaneGraphInfo)
{
	const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile();
	if (!Profile || !Profile->bEnableVehiclePool || !CanManagePoolActors())
	{
		if (OutReason)
		{
			*OutReason = CanManagePoolActors() ? TEXT("poolDisabled") : TEXT("poolWaitingForBeginPlay");
		}
		return nullptr;
	}

	EnsureWarmPool(DesiredWarmPoolCount);

	const float CurrentTimeSeconds = GetWorld()->GetTimeSeconds();
	FString PendingStageReason;
	for (FPoliceVehiclePoolEntry& Entry : PoolEntries)
	{
		if (Entry.State != EPoliceVehiclePoolEntryState::Staging || !IsValid(Entry.Vehicle))
		{
			continue;
		}

		const float ElapsedSeconds = CurrentTimeSeconds - Entry.StageStartTimeSeconds;
		if (ElapsedSeconds < Profile->MinStageSettleSeconds)
		{
			if (PendingStageReason.IsEmpty())
			{
				PendingStageReason = FString::Printf(TEXT("stagingSettle vehicle=%s elapsed=%.2f"), *GetNameSafe(Entry.Vehicle), ElapsedSeconds);
			}
			continue;
		}

		FString ReadyReason;
		if (IsVehicleReadyForCheckout(*Entry.Vehicle, *Profile, &ReadyReason))
		{
			FPoliceVehicleSpawnValidationResult CheckoutValidation;
			if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
				GetWorld(),
				Entry.Vehicle,
				Entry.Vehicle->GetActorTransform(),
				TEXT("PoolCheckout"),
				0,
				nullptr,
				CheckoutValidation))
			{
				AppendPoolLog(FString::Printf(
					TEXT("PoolCheckoutRejected vehicle=%s reason=%s actor=%s component=%s"),
					*GetNameSafe(Entry.Vehicle),
					*CheckoutValidation.RejectionReason,
					*CheckoutValidation.BlockingActorName,
					*CheckoutValidation.BlockingComponentName));
				HideVehicleInPool(Entry, *Profile, TEXT("CheckoutValidationFailed"));
				continue;
			}

			Entry.State = EPoliceVehiclePoolEntryState::Active;
			if (OutAcquiredLaneGraphInfo)
			{
				*OutAcquiredLaneGraphInfo = Entry.StageLaneGraphInfo;
			}
			AppendPoolLog(FString::Printf(
				TEXT("PoolCheckoutReady vehicle=%s elapsed=%.2f reason=%s lane=%s loc=%s"),
				*GetNameSafe(Entry.Vehicle),
				ElapsedSeconds,
				*ReadyReason,
				*Entry.StageLaneGraphInfo.ToDebugString(),
				*Entry.Vehicle->GetActorLocation().ToCompactString()));
			if (OutReason)
			{
				*OutReason = ReadyReason;
			}
			return Entry.Vehicle;
		}

		if (ElapsedSeconds > Profile->ReadyCheckTimeoutSeconds)
		{
			AppendPoolLog(FString::Printf(
				TEXT("PoolStageTimeout vehicle=%s elapsed=%.2f reason=%s"),
				*GetNameSafe(Entry.Vehicle),
				ElapsedSeconds,
				*ReadyReason));
			HideVehicleInPool(Entry, *Profile, TEXT("StageTimeout"));
			continue;
		}

		if (OutReason)
		{
			PendingStageReason = PendingStageReason.IsEmpty()
				? FString::Printf(TEXT("stagingNotReady vehicle=%s elapsed=%.2f reason=%s"), *GetNameSafe(Entry.Vehicle), ElapsedSeconds, *ReadyReason)
				: PendingStageReason;
		}
	}

	FPoliceVehiclePoolEntry* AvailableEntry = FindAvailableEntry(*Profile);
	if (!AvailableEntry || !IsValid(AvailableEntry->Vehicle))
	{
		if (OutReason)
		{
			*OutReason = PendingStageReason.IsEmpty() ? TEXT("poolUnavailable") : PendingStageReason;
		}
		return nullptr;
	}

	FString StageReason;
	if (!StageVehicleForUse(*AvailableEntry, SpawnTransform, SpawnLaneGraphInfo, *Profile, &StageReason))
	{
		if (OutReason)
		{
			*OutReason = StageReason;
		}
		return nullptr;
	}
	const FString CheckoutReason = StageReason.IsEmpty() ? TEXT("stageSucceeded") : StageReason;
	if (OutReason)
	{
		*OutReason = FString::Printf(TEXT("stageImmediateCheckout vehicle=%s reason=%s"), *GetNameSafe(AvailableEntry->Vehicle), *CheckoutReason);
	}
	AvailableEntry->State = EPoliceVehiclePoolEntryState::Active;
	if (OutAcquiredLaneGraphInfo)
	{
		*OutAcquiredLaneGraphInfo = AvailableEntry->StageLaneGraphInfo;
	}
	AppendPoolLog(FString::Printf(
		TEXT("PoolCheckoutImmediateAfterStage vehicle=%s reason=%s lane=%s loc=%s"),
		*GetNameSafe(AvailableEntry->Vehicle),
		*CheckoutReason,
		*AvailableEntry->StageLaneGraphInfo.ToDebugString(),
		*AvailableEntry->Vehicle->GetActorLocation().ToCompactString()));
	return AvailableEntry->Vehicle;
}

void UPoliceVehiclePoolSubsystem::ReturnVehicle(ACitySampleVehicleBase* Vehicle, const FString& Reason)
{
	const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile();
	if (!Profile || !IsValid(Vehicle))
	{
		return;
	}

	const int32 EntryIndex = FindEntryIndex(Vehicle);
	if (PoolEntries.IsValidIndex(EntryIndex))
	{
		FPoliceVehiclePoolEntry& Entry = PoolEntries[EntryIndex];
		if (Entry.State == EPoliceVehiclePoolEntryState::RetireVisualPending)
		{
			AppendPoolLog(FString::Printf(
				TEXT("PoolReturnAlreadyPending vehicle=%s reason=%s originalReason=%s"),
				*GetNameSafe(Vehicle),
				*Reason,
				*Entry.PendingReturnReason));
			return;
		}

		if (IsDestroyedVehicleRetireReason(Reason))
		{
			BeginDestroyedVehicleRetireToPool(Entry, *Profile, Reason);
			PoolEntries.RemoveAtSwap(EntryIndex);
			EnsureWarmPool(DesiredWarmPoolCount);
		}
		else if (ShouldUseVisualRetireForReason(*Profile, Reason))
		{
			BeginVisualRetireToPool(Entry, *Profile, Reason);
		}
		else
		{
			HideVehicleInPool(Entry, *Profile, Reason);
		}
	}
	else if (IsDestroyedVehicleWreck(Vehicle))
	{
		AppendPoolLog(FString::Printf(
			TEXT("PoolReturnIgnoredDestroyedWreck vehicle=%s reason=%s"),
			*GetNameSafe(Vehicle),
			*Reason));
	}
}

bool UPoliceVehiclePoolSubsystem::IsPoolVehicle(const ACitySampleVehicleBase* Vehicle) const
{
	return FindEntry(Vehicle) != nullptr;
}

const UPoliceVehiclePoolProfile* UPoliceVehiclePoolSubsystem::ResolvePoolProfile() const
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	return Settings ? Settings->ResolveVehiclePoolProfile() : GetDefault<UPoliceVehiclePoolProfile>();
}

bool UPoliceVehiclePoolSubsystem::IsPoolEnabled() const
{
	const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile();
	return Profile && Profile->bEnableVehiclePool && CanManagePoolActors();
}

bool UPoliceVehiclePoolSubsystem::CanManagePoolActors() const
{
	const UWorld* World = GetWorld();
	return World && DoesSupportWorldType(World->WorldType) && World->HasBegunPlay();
}

void UPoliceVehiclePoolSubsystem::EnsureWarmPool(const int32 DesiredCount)
{
	const UPoliceVehiclePoolProfile* Profile = ResolvePoolProfile();
	if (!Profile || !Profile->bEnableVehiclePool || !CanManagePoolActors())
	{
		return;
	}

	for (int32 Index = PoolEntries.Num() - 1; Index >= 0; --Index)
	{
		if (!IsValid(PoolEntries[Index].Vehicle))
		{
			PoolEntries.RemoveAtSwap(Index);
		}
	}

	const int32 ClampedDesiredCount = FMath::Clamp(DesiredCount, 0, FMath::Max(0, Profile->MaxPoolCapacity));
	while (PoolEntries.Num() < ClampedDesiredCount)
	{
		ACitySampleVehicleBase* Vehicle = CreatePoolVehicle(*Profile);
		if (!Vehicle)
		{
			break;
		}

		FPoliceVehiclePoolEntry& Entry = PoolEntries.AddDefaulted_GetRef();
		Entry.Vehicle = Vehicle;
		HideVehicleInPool(Entry, *Profile, TEXT("WarmCreate"));
	}
}

ACitySampleVehicleBase* UPoliceVehiclePoolSubsystem::CreatePoolVehicle(const UPoliceVehiclePoolProfile& Profile)
{
	TSubclassOf<ACitySampleVehicleBase> VehicleClass = Profile.VehicleClass.LoadSynchronous();
	if (!VehicleClass)
	{
		if (const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get())
		{
			VehicleClass = Settings->DefaultPoliceVehicleClass.LoadSynchronous();
		}
	}

	if (!VehicleClass || !GetWorld())
	{
		AppendPoolLog(TEXT("PoolCreateFailed reason=MissingVehicleClass"));
		return nullptr;
	}

	const FTransform PoolTransform(FRotator::ZeroRotator, Profile.HiddenPoolLocation);
	ACitySampleVehicleBase* Vehicle = GetWorld()->SpawnActorDeferred<ACitySampleVehicleBase>(
		VehicleClass,
		PoolTransform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Vehicle)
	{
		AppendPoolLog(TEXT("PoolCreateFailed reason=SpawnRejected"));
		return nullptr;
	}

	Vehicle->BeginPoliceVehiclePhysicsDebugActivation(TEXT("PoolCreateDeferred"));
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL FinishSpawningActor"),
		FString::Printf(TEXT("poolCreateLoc=%s"), *PoolTransform.GetLocation().ToCompactString()));
	UGameplayStatics::FinishSpawningActor(Vehicle, PoolTransform);
	Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterPoolFinishSpawningActor"), TEXT("PoolCreateDeferred"));
	SuppressVehicleInteractionCamera(Vehicle);
	AppendPoolLog(FString::Printf(
		TEXT("PoolCreate class=%s vehicle=%s loc=%s"),
		*GetPathNameSafe(VehicleClass),
		*GetNameSafe(Vehicle),
		*Vehicle->GetActorLocation().ToCompactString()));

	return Vehicle;
}

int32 UPoliceVehiclePoolSubsystem::FindEntryIndex(const ACitySampleVehicleBase* Vehicle) const
{
	if (!Vehicle)
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < PoolEntries.Num(); ++Index)
	{
		if (PoolEntries[Index].Vehicle == Vehicle)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

FPoliceVehiclePoolEntry* UPoliceVehiclePoolSubsystem::FindEntry(const ACitySampleVehicleBase* Vehicle)
{
	const int32 EntryIndex = FindEntryIndex(Vehicle);
	return PoolEntries.IsValidIndex(EntryIndex) ? &PoolEntries[EntryIndex] : nullptr;
}

const FPoliceVehiclePoolEntry* UPoliceVehiclePoolSubsystem::FindEntry(const ACitySampleVehicleBase* Vehicle) const
{
	const int32 EntryIndex = FindEntryIndex(Vehicle);
	return PoolEntries.IsValidIndex(EntryIndex) ? &PoolEntries[EntryIndex] : nullptr;
}

FPoliceVehiclePoolEntry* UPoliceVehiclePoolSubsystem::FindAvailableEntry(const UPoliceVehiclePoolProfile& Profile)
{
	for (FPoliceVehiclePoolEntry& Entry : PoolEntries)
	{
		if (Entry.State == EPoliceVehiclePoolEntryState::PooledHidden && IsValid(Entry.Vehicle))
		{
			return &Entry;
		}
	}

	if (PoolEntries.Num() >= Profile.MaxPoolCapacity)
	{
		return nullptr;
	}

	ACitySampleVehicleBase* Vehicle = CreatePoolVehicle(Profile);
	if (!Vehicle)
	{
		return nullptr;
	}

	FPoliceVehiclePoolEntry& Entry = PoolEntries.AddDefaulted_GetRef();
	Entry.Vehicle = Vehicle;
	HideVehicleInPool(Entry, Profile, TEXT("OnDemandCreate"));
	return &Entry;
}

bool UPoliceVehiclePoolSubsystem::StageVehicleForUse(
	FPoliceVehiclePoolEntry& Entry,
	const FTransform& SpawnTransform,
	const FPolicePursuitV2SpawnLaneGraphInfo& SpawnLaneGraphInfo,
	const UPoliceVehiclePoolProfile& Profile,
	FString* OutReason)
{
	ACitySampleVehicleBase* Vehicle = Entry.Vehicle;
	if (!IsValid(Vehicle))
	{
		if (OutReason)
		{
			*OutReason = TEXT("stageInvalidVehicle");
		}
		return false;
	}

	FPoliceVehicleSpawnValidationResult StageValidation;
	if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
		GetWorld(),
		Vehicle,
		SpawnTransform,
		TEXT("PoolStage"),
		0,
		nullptr,
		StageValidation))
	{
		AppendPoolLog(FString::Printf(
			TEXT("PoolStageRejected vehicle=%s reason=%s actor=%s component=%s loc=%s"),
			*GetNameSafe(Vehicle),
			*StageValidation.RejectionReason,
			*StageValidation.BlockingActorName,
			*StageValidation.BlockingComponentName,
			*SpawnTransform.GetLocation().ToCompactString()));
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("stageValidationFailed vehicle=%s reason=%s"), *GetNameSafe(Vehicle), *StageValidation.RejectionReason);
		}
		return false;
	}

	Vehicle->BeginPoliceVehiclePhysicsDebugActivation(TEXT("PoolStage"));
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->ResetPolicePursuitVehicleInputs();

	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("PHYSICS_STABILIZE_BEGIN"),
		TEXT("function=StageVehicleForUse"));
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("TELEPORT_TO_FINAL_TRANSFORM"),
		FString::Printf(
			TEXT("function=StageVehicleForUse loc=%s rot=%s teleport=TeleportPhysics"),
			*SpawnTransform.GetLocation().ToCompactString(),
			*SpawnTransform.Rotator().ToCompactString()));
	Vehicle->SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	Vehicle->SetActorHiddenInGame(false);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorEnableCollision"),
		FString::Printf(TEXT("function=StageVehicleForUse value=1 before=%d"), Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorEnableCollision(true);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("AFTER SetActorEnableCollision"),
		FString::Printf(TEXT("function=StageVehicleForUse value=1 after=%d"), Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorTickEnabled(true);

	if (UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		VehicleMoveComp->SetParked(false);
		VehicleMoveComp->SetRequiresControllerForInputs(false);
		VehicleMoveComp->SetUseAutomaticGears(true);
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("STOP_MOVEMENT_BEFORE_RESET"),
			TEXT("function=StageVehicleForUse movement=ChaosWheeled"));
		VehicleMoveComp->StopMovementImmediately();
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("AFTER StopMovementImmediately"),
			TEXT("function=StageVehicleForUse movement=ChaosWheeled"));
		Vehicle->ClearPoliceVehicleActivationPhysicsVelocity(TEXT("CLEAR_VELOCITY_BEFORE_RESET"), TEXT("StageVehicleForUse"));
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforePoolStageResetVehicle"), TEXT("PoolStage"));
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("RESET_VEHICLE_CALLED"),
			TEXT("function=StageVehicleForUse movement=ChaosWheeled possiblePhysicsStateRebuild=1"));
		VehicleMoveComp->ResetVehicle();
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("AFTER ResetVehicle"),
			TEXT("function=StageVehicleForUse movement=ChaosWheeled"));
		Vehicle->ClearPoliceVehicleActivationPhysicsVelocity(TEXT("CLEAR_VELOCITY_AFTER_RESET"), TEXT("StageVehicleForUse"));
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPoolStageResetVehicle"), TEXT("PoolStage"));
	}

	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforePoolStagePrepareForGame"), TEXT("PoolStage"));
	if (Vehicle->Implements<UMassActorPoolableInterface>())
	{
		IMassActorPoolableInterface::Execute_PrepareForGame(Vehicle);
	}
	else
	{
		Vehicle->PrepareForGame_Implementation();
	}
	SuppressVehicleInteractionCamera(Vehicle);
	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPoolStagePrepareForGame"), TEXT("PoolStage"));

	if (Profile.bRepairVisualAttachmentsOnStage)
	{
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforePoolStageVisualAttachmentRepair"), TEXT("PoolStage"));
		RepairVehicleVisualAttachments(Vehicle);
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPoolStageVisualAttachmentRepair"), TEXT("PoolStage"));
	}

	Vehicle->ResetPolicePursuitVehicleInputs();

	Entry.State = EPoliceVehiclePoolEntryState::Staging;
	Entry.StageStartTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	Entry.StageTransform = SpawnTransform;
	Entry.StageLaneGraphInfo = SpawnLaneGraphInfo;

	Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterActivation"), TEXT("PoolStage"));
	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterStageVehicleForUse"), TEXT("PoolStage"));
	AppendPoolLog(FString::Printf(
		TEXT("PoolStage vehicle=%s lane=%s loc=%s"),
		*GetNameSafe(Vehicle),
		*Entry.StageLaneGraphInfo.ToDebugString(),
		*Vehicle->GetActorLocation().ToCompactString()));
	return true;
}

void UPoliceVehiclePoolSubsystem::HideVehicleInPool(FPoliceVehiclePoolEntry& Entry, const UPoliceVehiclePoolProfile& Profile, const FString& Reason)
{
	ACitySampleVehicleBase* Vehicle = Entry.Vehicle;
	if (!IsValid(Vehicle))
	{
		return;
	}

	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->SetActorHiddenInGame(true);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorEnableCollision"),
		FString::Printf(TEXT("function=HideVehicleInPool value=0 reason=%s before=%d"), *Reason, Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorEnableCollision(false);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("AFTER SetActorEnableCollision"),
		FString::Printf(TEXT("function=HideVehicleInPool value=0 after=%d"), Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorTickEnabled(false);
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorLocation"),
		FString::Printf(TEXT("function=HideVehicleInPool loc=%s teleport=TeleportPhysics"), *Profile.HiddenPoolLocation.ToCompactString()));
	Vehicle->SetActorLocation(Profile.HiddenPoolLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (Vehicle->Implements<UMassActorPoolableInterface>())
	{
		IMassActorPoolableInterface::Execute_PrepareForPooling(Vehicle);
	}
	else
	{
		Vehicle->PrepareForPooling_Implementation();
	}

	if (UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("CALL StopMovementImmediately"),
			TEXT("function=HideVehicleInPool movement=ChaosWheeled"));
		VehicleMoveComp->StopMovementImmediately();
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("CALL ResetVehicle"),
			TEXT("function=HideVehicleInPool movement=ChaosWheeled possiblePhysicsStateRebuild=1"));
		VehicleMoveComp->ResetVehicle();
	}

	SuppressVehicleInteractionCamera(Vehicle);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorEnableCollision"),
		FString::Printf(TEXT("function=HideVehicleInPool secondPass value=0 before=%d"), Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorEnableCollision(false);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("AFTER SetActorEnableCollision"),
		FString::Printf(TEXT("function=HideVehicleInPool secondPass value=0 after=%d"), Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorHiddenInGame(true);
	Vehicle->SetActorTickEnabled(false);
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorLocation"),
		FString::Printf(TEXT("function=HideVehicleInPool secondPass loc=%s teleport=TeleportPhysics"), *Profile.HiddenPoolLocation.ToCompactString()));
	Vehicle->SetActorLocation(Profile.HiddenPoolLocation, false, nullptr, ETeleportType::TeleportPhysics);

	Entry.State = EPoliceVehiclePoolEntryState::PooledHidden;
	Entry.StageStartTimeSeconds = -1000.0f;
	Entry.StageTransform = FTransform::Identity;
	Entry.StageLaneGraphInfo.Reset();
	Entry.RetireFinishTimeSeconds = -1000.0f;
	Entry.PendingReturnReason.Reset();
	Entry.bDiscardOnVisualRetireComplete = false;

	Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterHideVehicleInPool"), TEXT("PoolHidden"));
	AppendPoolLog(FString::Printf(TEXT("PoolReturn vehicle=%s reason=%s"), *GetNameSafe(Vehicle), *Reason));
}

void UPoliceVehiclePoolSubsystem::BeginVisualRetireToPool(
	FPoliceVehiclePoolEntry& Entry,
	const UPoliceVehiclePoolProfile& Profile,
	const FString& Reason)
{
	ACitySampleVehicleBase* Vehicle = Entry.Vehicle;
	if (!IsValid(Vehicle))
	{
		return;
	}

	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->SetCanBeDamaged(false);
	Vehicle->SetActorTickEnabled(true);

	if (Profile.bDisableCollisionDuringVisualRetire)
	{
		Vehicle->SetActorEnableCollision(false);
	}

	if (UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		VehicleMoveComp->SetThrottleInput(0.0f);
		VehicleMoveComp->SetBrakeInput(0.0f);
		VehicleMoveComp->SetHandbrakeInput(true);
		VehicleMoveComp->StopMovementImmediately();
	}

	SuppressVehicleInteractionCamera(Vehicle);

	FString TriggeredFunctionName;
	const bool bTriggeredDissolve = TryTriggerVisualRetireFunction(Vehicle, Profile, TriggeredFunctionName);
	const float DelaySeconds = FMath::Max(0.0f, Profile.VisualRetireDelaySeconds);
	if (DelaySeconds <= KINDA_SMALL_NUMBER)
	{
		HideVehicleInPool(Entry, Profile, Reason);
		return;
	}

	Entry.State = EPoliceVehiclePoolEntryState::RetireVisualPending;
	Entry.StageStartTimeSeconds = -1000.0f;
	Entry.RetireFinishTimeSeconds = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f) + DelaySeconds;
	Entry.PendingReturnReason = Reason;
	Entry.bDiscardOnVisualRetireComplete = bTriggeredDissolve && Profile.bDiscardVehicleAfterTriggeredVisualRetire;

	AppendPoolLog(FString::Printf(
		TEXT("PoolRetireVisualPending vehicle=%s reason=%s delay=%.2f triggered=%d function=%s discard=%d collisionDisabled=%d"),
		*GetNameSafe(Vehicle),
		*Reason,
		DelaySeconds,
		bTriggeredDissolve ? 1 : 0,
		*TriggeredFunctionName,
		Entry.bDiscardOnVisualRetireComplete ? 1 : 0,
		Profile.bDisableCollisionDuringVisualRetire ? 1 : 0));
}

void UPoliceVehiclePoolSubsystem::BeginDestroyedVehicleRetireToPool(
	FPoliceVehiclePoolEntry& Entry,
	const UPoliceVehiclePoolProfile& Profile,
	const FString& Reason)
{
	ACitySampleVehicleBase* Vehicle = Entry.Vehicle;
	if (!IsValid(Vehicle))
	{
		return;
	}

	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->SetCanBeDamaged(false);
	Vehicle->SetActorTickEnabled(true);
	Vehicle->SetActorEnableCollision(false);
	SuppressVehicleInteractionCamera(Vehicle);

	if (UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		VehicleMoveComp->SetThrottleInput(0.0f);
		VehicleMoveComp->SetBrakeInput(0.0f);
		VehicleMoveComp->SetHandbrakeInput(true);
		VehicleMoveComp->StopMovementImmediately();
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const bool bOfficerKilledDisabled = Reason.Contains(TEXT("OfficerKilledDisabled"), ESearchCase::IgnoreCase);
	const float RequestedMinLifetimeSeconds = bOfficerKilledDisabled
		? PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds
		: 0.0f;
	const float MinLifetimeSeconds = bOfficerKilledDisabled
		? RequestedMinLifetimeSeconds
		: FMath::Max(RequestedMinLifetimeSeconds, Profile.DestroyedVehicleWreckMinLifetimeSeconds);
	const float ForceCleanupSeconds = bOfficerKilledDisabled
		? MinLifetimeSeconds
		: FMath::Max(MinLifetimeSeconds, Profile.DestroyedVehicleWreckForceCleanupSeconds);

	FPoliceDestroyedVehicleWreck& Wreck = DestroyedVehicleWrecks.AddDefaulted_GetRef();
	Wreck.Vehicle = Vehicle;
	Wreck.MinCleanupTimeSeconds = CurrentTimeSeconds + MinLifetimeSeconds;
	Wreck.ForceCleanupTimeSeconds = CurrentTimeSeconds + ForceCleanupSeconds;
	Wreck.Reason = Reason;

	Entry.Vehicle = nullptr;

	AppendPoolLog(FString::Printf(
		TEXT("PoolDestroyedWreckDetached vehicle=%s reason=%s minLifetime=%.2f forceCleanup=%.2f cleanupDistance=%.0f"),
		*GetNameSafe(Vehicle),
		*Reason,
		MinLifetimeSeconds,
		ForceCleanupSeconds,
		FMath::Max(0.0f, Profile.DestroyedVehicleWreckCleanupDistance)));
}

void UPoliceVehiclePoolSubsystem::CompleteVisualRetireToPool(const int32 EntryIndex, const UPoliceVehiclePoolProfile& Profile)
{
	if (!PoolEntries.IsValidIndex(EntryIndex))
	{
		return;
	}

	FPoliceVehiclePoolEntry& Entry = PoolEntries[EntryIndex];
	ACitySampleVehicleBase* Vehicle = Entry.Vehicle;
	const FString ReturnReason = Entry.PendingReturnReason.IsEmpty() ? TEXT("VisualRetireComplete") : Entry.PendingReturnReason;

	if (!IsValid(Vehicle))
	{
		PoolEntries.RemoveAtSwap(EntryIndex);
		return;
	}

	if (Entry.bDiscardOnVisualRetireComplete)
	{
		AppendPoolLog(FString::Printf(
			TEXT("PoolRetireVisualDiscard vehicle=%s reason=%s"),
			*GetNameSafe(Vehicle),
			*ReturnReason));

		Vehicle->ResetPolicePursuitVehicleInputs();
		Vehicle->SetCanBeDamaged(false);
		Vehicle->SetActorEnableCollision(false);
		Vehicle->SetActorHiddenInGame(true);
		Vehicle->SetActorTickEnabled(false);
		Vehicle->SetLifeSpan(0.10f);

		PoolEntries.RemoveAtSwap(EntryIndex);
		EnsureWarmPool(DesiredWarmPoolCount);
		return;
	}

	HideVehicleInPool(Entry, Profile, ReturnReason);
}

void UPoliceVehiclePoolSubsystem::TickDestroyedVehicleWrecks(const float CurrentTimeSeconds, const UPoliceVehiclePoolProfile& Profile)
{
	for (int32 Index = DestroyedVehicleWrecks.Num() - 1; Index >= 0; --Index)
	{
		FPoliceDestroyedVehicleWreck& Wreck = DestroyedVehicleWrecks[Index];
		if (!IsValid(Wreck.Vehicle))
		{
			DestroyedVehicleWrecks.RemoveAtSwap(Index);
			continue;
		}

		FString DiscardReason;
		if (IsDestroyedVehicleWreckReadyForDiscard(Wreck, Profile, CurrentTimeSeconds, &DiscardReason))
		{
			DiscardDestroyedVehicleWreck(Index, DiscardReason, Profile, CurrentTimeSeconds);
		}
	}
}

void UPoliceVehiclePoolSubsystem::DiscardDestroyedVehicleWreck(
	const int32 WreckIndex,
	const FString& TriggerReason,
	const UPoliceVehiclePoolProfile& Profile,
	const float CurrentTimeSeconds)
{
	if (!DestroyedVehicleWrecks.IsValidIndex(WreckIndex))
	{
		return;
	}

	FPoliceDestroyedVehicleWreck& Wreck = DestroyedVehicleWrecks[WreckIndex];
	ACitySampleVehicleBase* Vehicle = Wreck.Vehicle;
	if (IsValid(Vehicle))
	{
		if (Wreck.bVisualRetireStarted)
		{
			if (CurrentTimeSeconds < Wreck.VisualRetireFinishTimeSeconds)
			{
				return;
			}

			AppendPoolLog(FString::Printf(
				TEXT("PoolDestroyedWreckVisualRetireComplete vehicle=%s reason=%s function=%s trigger=%s"),
				*GetNameSafe(Vehicle),
				*Wreck.Reason,
				*Wreck.VisualRetireFunctionName,
				*TriggerReason));
		}
		else
		{
			Vehicle->ResetPolicePursuitVehicleInputs();
			Vehicle->SetLifeSpan(0.0f);
			Vehicle->SetCanBeDamaged(false);
			Vehicle->SetActorTickEnabled(true);
			Vehicle->SetActorEnableCollision(false);
			SuppressVehicleInteractionCamera(Vehicle);

			if (UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
			{
				VehicleMoveComp->SetThrottleInput(0.0f);
				VehicleMoveComp->SetBrakeInput(1.0f);
				VehicleMoveComp->SetHandbrakeInput(true);
				VehicleMoveComp->StopMovementImmediately();
			}

			FString TriggeredFunctionName;
			const bool bTriggeredDissolve = TryTriggerVisualRetireFunction(Vehicle, Profile, TriggeredFunctionName);
			const float VisualDelaySeconds = bTriggeredDissolve
				? FMath::Max(0.0f, Profile.VisualRetireDelaySeconds)
				: 0.0f;
			if (bTriggeredDissolve && VisualDelaySeconds > KINDA_SMALL_NUMBER)
			{
				Wreck.bVisualRetireStarted = true;
				Wreck.VisualRetireFinishTimeSeconds = CurrentTimeSeconds + VisualDelaySeconds;
				Wreck.VisualRetireFunctionName = TriggeredFunctionName;
				AppendPoolLog(FString::Printf(
					TEXT("PoolDestroyedWreckVisualRetirePending vehicle=%s reason=%s trigger=%s delay=%.2f function=%s"),
					*GetNameSafe(Vehicle),
					*Wreck.Reason,
					*TriggerReason,
					VisualDelaySeconds,
					*TriggeredFunctionName));
				return;
			}
		}

		AppendPoolLog(FString::Printf(
			TEXT("PoolDestroyedWreckDiscard vehicle=%s reason=%s trigger=%s"),
			*GetNameSafe(Vehicle),
			*Wreck.Reason,
			*TriggerReason));

		Vehicle->ResetPolicePursuitVehicleInputs();
		Vehicle->SetCanBeDamaged(false);
		Vehicle->SetActorEnableCollision(false);
		Vehicle->SetActorHiddenInGame(true);
		Vehicle->SetActorTickEnabled(false);
		Vehicle->SetLifeSpan(0.10f);
	}

	DestroyedVehicleWrecks.RemoveAtSwap(WreckIndex);
}

bool UPoliceVehiclePoolSubsystem::IsDestroyedVehicleWreckReadyForDiscard(
	const FPoliceDestroyedVehicleWreck& Wreck,
	const UPoliceVehiclePoolProfile& Profile,
	const float CurrentTimeSeconds,
	FString* OutReason) const
{
	if (Wreck.bVisualRetireStarted)
	{
		if (CurrentTimeSeconds >= Wreck.VisualRetireFinishTimeSeconds)
		{
			if (OutReason)
			{
				*OutReason = TEXT("visualRetireComplete");
			}
			return true;
		}
		return false;
	}

	if (CurrentTimeSeconds < Wreck.MinCleanupTimeSeconds)
	{
		return false;
	}

	const bool bForceCleanup = CurrentTimeSeconds >= Wreck.ForceCleanupTimeSeconds;
	if (bForceCleanup)
	{
		if (OutReason)
		{
			*OutReason = TEXT("forceLifetime");
		}
		return true;
	}

	const ACitySampleVehicleBase* Vehicle = Wreck.Vehicle;
	if (!IsValid(Vehicle))
	{
		if (OutReason)
		{
			*OutReason = TEXT("invalidVehicle");
		}
		return true;
	}

	if (const USkeletalMeshComponent* MeshComponent = Vehicle->GetMesh())
	{
		const float RenderGraceSeconds = FMath::Max(0.0f, Profile.DestroyedVehicleWreckRecentlyRenderedGraceSeconds);
		if (RenderGraceSeconds > 0.0f && MeshComponent->WasRecentlyRendered(RenderGraceSeconds))
		{
			return false;
		}
	}

	const float CleanupDistance = FMath::Max(0.0f, Profile.DestroyedVehicleWreckCleanupDistance);
	if (CleanupDistance <= 0.0f)
	{
		if (OutReason)
		{
			*OutReason = TEXT("minLifetime");
		}
		return true;
	}

	const APawn* PlayerPawn = GetWorld() ? UGameplayStatics::GetPlayerPawn(GetWorld(), 0) : nullptr;
	if (!IsValid(PlayerPawn))
	{
		if (OutReason)
		{
			*OutReason = TEXT("noPlayerPawn");
		}
		return true;
	}

	const float DistanceSquared = FVector::DistSquared(Vehicle->GetActorLocation(), PlayerPawn->GetActorLocation());
	if (DistanceSquared >= FMath::Square(CleanupDistance))
	{
		if (OutReason)
		{
			*OutReason = TEXT("farFromPlayer");
		}
		return true;
	}

	return false;
}

bool UPoliceVehiclePoolSubsystem::IsDestroyedVehicleWreck(const ACitySampleVehicleBase* Vehicle) const
{
	if (!Vehicle)
	{
		return false;
	}

	for (const FPoliceDestroyedVehicleWreck& Wreck : DestroyedVehicleWrecks)
	{
		if (Wreck.Vehicle == Vehicle)
		{
			return true;
		}
	}

	return false;
}

bool UPoliceVehiclePoolSubsystem::IsDestroyedVehicleRetireReason(const FString& Reason) const
{
	return Reason.Contains(TEXT("DamageDestroyed"), ESearchCase::IgnoreCase) ||
		Reason.Contains(TEXT("OfficerKilledDisabled"), ESearchCase::IgnoreCase);
}

bool UPoliceVehiclePoolSubsystem::ShouldUseVisualRetireForReason(const UPoliceVehiclePoolProfile& Profile, const FString& Reason) const
{
	if (!Profile.bUseVisualRetireForDisabledVehicles || Reason.IsEmpty())
	{
		return false;
	}

	for (const FName ReasonToken : Profile.VisualRetireReasonTokens)
	{
		if (!ReasonToken.IsNone() && Reason.Contains(ReasonToken.ToString(), ESearchCase::IgnoreCase))
		{
			return true;
		}
	}

	return false;
}

bool UPoliceVehiclePoolSubsystem::TryTriggerVisualRetireFunction(
	ACitySampleVehicleBase* Vehicle,
	const UPoliceVehiclePoolProfile& Profile,
	FString& OutFunctionName) const
{
	OutFunctionName = TEXT("none");
	if (!IsValid(Vehicle))
	{
		return false;
	}

	for (const FName FunctionName : Profile.VisualRetireFunctionNames)
	{
		if (FunctionName.IsNone())
		{
			continue;
		}

		UFunction* Function = Vehicle->FindFunction(FunctionName);
		if (!Function)
		{
			continue;
		}

		OutFunctionName = FunctionName.ToString();
		if (Function->NumParms != 0)
		{
			AppendPoolLog(FString::Printf(
				TEXT("PoolRetireVisualFunctionSkipped vehicle=%s function=%s reason=HasParameters"),
				*GetNameSafe(Vehicle),
				*OutFunctionName));
			continue;
		}

		Vehicle->ProcessEvent(Function, nullptr);
		return true;
	}

	return false;
}

bool UPoliceVehiclePoolSubsystem::IsVehicleReadyForCheckout(const ACitySampleVehicleBase& Vehicle, const UPoliceVehiclePoolProfile& Profile, FString* OutReason) const
{
	const USkeletalMeshComponent* MeshComponent = Vehicle.GetMesh();
	const FVector MeshExtent = MeshComponent ? MeshComponent->Bounds.BoxExtent : FVector::ZeroVector;
	if (Profile.bRequireMeshBoundsValid && (!MeshComponent || MeshExtent.IsNearlyZero(1.0f)))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("meshBounds=%s"), *MeshExtent.ToCompactString());
		}
		return false;
	}

	const UChaosWheeledVehicleMovementComponent* VehicleMoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle.GetVehicleMovementComponent());
	if (!VehicleMoveComp || VehicleMoveComp->GetNumWheels() <= 0)
	{
		if (OutReason)
		{
			*OutReason = TEXT("missingWheelMovement");
		}
		return false;
	}

	int32 ValidWheelCount = 0;
	int32 ContactWheelCount = 0;
	for (int32 WheelIndex = 0; WheelIndex < VehicleMoveComp->GetNumWheels(); ++WheelIndex)
	{
		const FWheelStatus& WheelStatus = VehicleMoveComp->GetWheelState(WheelIndex);
		if (WheelStatus.bIsValid)
		{
			++ValidWheelCount;
		}
		if (WheelStatus.bInContact)
		{
			++ContactWheelCount;
		}
	}

	const int32 RequiredContactCount = FMath::Clamp(Profile.RequiredWheelContactCount, 0, VehicleMoveComp->GetNumWheels());
	if (ValidWheelCount != VehicleMoveComp->GetNumWheels() || ContactWheelCount < RequiredContactCount)
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(
				TEXT("meshBounds=%s wheelsValid=%d/%d wheelsContact=%d/%d required=%d"),
				*MeshExtent.ToCompactString(),
				ValidWheelCount,
				VehicleMoveComp->GetNumWheels(),
				ContactWheelCount,
				VehicleMoveComp->GetNumWheels(),
				RequiredContactCount);
		}
		return false;
	}

	if (OutReason)
	{
		*OutReason = FString::Printf(
			TEXT("meshBounds=%s wheelsValid=%d/%d wheelsContact=%d/%d"),
			*MeshExtent.ToCompactString(),
			ValidWheelCount,
			VehicleMoveComp->GetNumWheels(),
			ContactWheelCount,
			VehicleMoveComp->GetNumWheels());
	}
	return true;
}

void UPoliceVehiclePoolSubsystem::SuppressVehicleInteractionCamera(ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	Vehicle->SetVehicleInteractionCameraEnabled(false);

	TArray<UCameraComponent*> CameraComponents;
	Vehicle->GetComponents(CameraComponents);
	for (UCameraComponent* CameraComponent : CameraComponents)
	{
		if (!IsValid(CameraComponent))
		{
			continue;
		}

		CameraComponent->Deactivate();
		CameraComponent->SetHiddenInGame(true, true);
		CameraComponent->SetVisibility(false, true);
	}

	TArray<USpringArmComponent*> SpringArmComponents;
	Vehicle->GetComponents(SpringArmComponents);
	for (USpringArmComponent* SpringArmComponent : SpringArmComponents)
	{
		if (!IsValid(SpringArmComponent))
		{
			continue;
		}

		SpringArmComponent->SetHiddenInGame(true, true);
		SpringArmComponent->SetVisibility(false, true);
	}

	TArray<UArrowComponent*> ArrowComponents;
	Vehicle->GetComponents(ArrowComponents);
	for (UArrowComponent* ArrowComponent : ArrowComponents)
	{
		if (!IsValid(ArrowComponent))
		{
			continue;
		}

		ArrowComponent->SetHiddenInGame(true, true);
		ArrowComponent->SetVisibility(false, true);
	}
}

void UPoliceVehiclePoolSubsystem::RepairVehicleVisualAttachments(ACitySampleVehicleBase* Vehicle)
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	USkeletalMeshComponent* VehicleMesh = Vehicle->GetMesh();
	if (!VehicleMesh)
	{
		AppendPoolLog(FString::Printf(TEXT("PoolVisualRepair skipped vehicle=%s reason=NoVehicleMesh"), *GetNameSafe(Vehicle)));
		return;
	}

	TArray<UStaticMeshComponent*> StaticMeshComponents;
	Vehicle->GetComponents(StaticMeshComponents);

	TMap<FString, UStaticMeshComponent*> ComponentsByName;
	for (UStaticMeshComponent* Component : StaticMeshComponents)
	{
		if (IsValid(Component))
		{
			ComponentsByName.Add(Component->GetName(), Component);
		}
	}

	auto FindComponentStartingWith = [&ComponentsByName](const TCHAR* NamePrefix) -> UStaticMeshComponent*
	{
		for (const TPair<FString, UStaticMeshComponent*>& Pair : ComponentsByName)
		{
			if (Pair.Key.StartsWith(NamePrefix) && IsValid(Pair.Value))
			{
				return Pair.Value;
			}
		}
		return nullptr;
	};

	auto ResolveSolidWheelBone = [](const FString& ComponentName) -> FName
	{
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Front_L")))
		{
			return TEXT("wheel_front_turn_l");
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Front_R")))
		{
			return TEXT("wheel_front_turn_r");
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Rear_L")))
		{
			return TEXT("wheel_rear_l");
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Rear_R")))
		{
			return TEXT("wheel_rear_r");
		}
		if (ComponentName.StartsWith(TEXT("SM_Brake_Pad_L")))
		{
			return TEXT("wheel_front_turn_l");
		}
		if (ComponentName.StartsWith(TEXT("SM_Brake_Pad_R")))
		{
			return TEXT("wheel_front_turn_r");
		}
		return NAME_None;
	};

	auto ResolveWheelVisualParent = [&FindComponentStartingWith, VehicleMesh, &ResolveSolidWheelBone](const FString& ComponentName, FName& OutSocketName) -> USceneComponent*
	{
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Front_Blur_L")))
		{
			OutSocketName = NAME_None;
			return FindComponentStartingWith(TEXT("SM_Wheel_Front_L"));
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Front_Blur_R")))
		{
			OutSocketName = NAME_None;
			return FindComponentStartingWith(TEXT("SM_Wheel_Front_R"));
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Rear_Blur_L")))
		{
			OutSocketName = NAME_None;
			return FindComponentStartingWith(TEXT("SM_Wheel_Rear_L"));
		}
		if (ComponentName.StartsWith(TEXT("SM_Wheel_Rear_Blur_R")))
		{
			OutSocketName = NAME_None;
			return FindComponentStartingWith(TEXT("SM_Wheel_Rear_R"));
		}

		OutSocketName = ResolveSolidWheelBone(ComponentName);
		if (!OutSocketName.IsNone())
		{
			return VehicleMesh;
		}
		return nullptr;
	};

	int32 RepairedCount = 0;
	for (UStaticMeshComponent* Component : StaticMeshComponents)
	{
		if (!IsValid(Component))
		{
			continue;
		}

		FName DesiredSocketName = NAME_None;
		USceneComponent* DesiredParent = ResolveWheelVisualParent(Component->GetName(), DesiredSocketName);
		if (!DesiredParent)
		{
			continue;
		}

		const bool bAttachToWheelBone = DesiredParent == VehicleMesh && !DesiredSocketName.IsNone() && VehicleMesh->DoesSocketExist(DesiredSocketName);
		Component->SetUsingAbsoluteLocation(false);
		Component->SetUsingAbsoluteRotation(false);
		Component->SetUsingAbsoluteScale(false);
		Component->AttachToComponent(
			DesiredParent,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale,
			bAttachToWheelBone ? DesiredSocketName : NAME_None);
		Component->SetHiddenInGame(false);
		Component->SetVisibility(true, true);
		Component->UpdateComponentToWorld();
		++RepairedCount;
	}

	AppendPoolLog(FString::Printf(TEXT("PoolVisualRepair vehicle=%s repaired=%d"), *GetNameSafe(Vehicle), RepairedCount));
}

void UPoliceVehiclePoolSubsystem::AppendPoolLog(const FString& Line) const
{
	const FString FullLine = FString::Printf(
		TEXT("%.2f\t%s"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*Line);

	if (PoliceRuntimeValidationLogging::IsEnabled())
	{
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("V2/police_v2_pool.log"), FullLine);
		return;
	}

#if !UE_BUILD_SHIPPING
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || Settings->DebugVerbosity == EPolicePursuitV2DebugVerbosity::Off)
	{
		return;
	}

	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("V2/police_v2_pool.log"), FullLine);
#endif
}
