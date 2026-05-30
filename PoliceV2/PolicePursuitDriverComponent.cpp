#include "MyGame/PoliceV2/PolicePursuitDriverComponent.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "CollisionQueryParams.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MassActorSubsystem.h"
#include "MassEntitySubsystem.h"
#include "MassEntityView.h"
#include "MassTrafficFragments.h"
#include "MassTrafficSettings.h"
#include "MassTrafficSubsystem.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Game/CitySamplePlayerController.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/PoliceV2/PoliceSquadBlackboardSubsystem.h"
#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "MyGame/PoliceV2/PoliceVehicleSpatialValidation.h"
#include "MyGame/PoliceV2/PoliceVehicleAgentComponent.h"
#include "MyGame/PoliceV2/PoliceVehicleBehaviorProfile.h"
#include "MyGame/PoliceV2/PoliceWantedResponseProfile.h"
#include "UObject/UnrealType.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "ZoneGraphSubsystem.h"
#include "ZoneGraphTypes.h"

namespace
{
constexpr float PoliceV2CrimePressureReportIntervalSeconds = 0.5f;

TAutoConsoleVariable<int32> CVarPoliceV2ContinuousFileLogs(
	TEXT("PoliceV2.ContinuousFileLogs"),
	0,
	TEXT("Enables high-frequency PoliceV2 Saved/AI file logs. Keep disabled during normal Dev build profiling."),
	ECVF_Default);

bool PoliceV2ShouldWriteContinuousFileLogs()
{
	return CVarPoliceV2ContinuousFileLogs.GetValueOnAnyThread() != 0;
}

FString PoliceV2BuildConfigString()
{
#if UE_BUILD_SHIPPING
	return TEXT("Shipping");
#elif UE_BUILD_TEST
	return TEXT("Test");
#elif UE_BUILD_DEBUG
	return TEXT("Debug");
#else
	return TEXT("Development");
#endif
}

FString PoliceV2FormatVector(const FVector& Value)
{
	return FString::Printf(TEXT("(%.1f,%.1f,%.1f)"), Value.X, Value.Y, Value.Z);
}

FString PoliceV2FormatRotator(const FRotator& Value)
{
	return FString::Printf(TEXT("(P=%.1f,Y=%.1f,R=%.1f)"), Value.Pitch, Value.Yaw, Value.Roll);
}

const TCHAR* PoliceV2SteeringModeToString(const EPolicePursuitV2SteeringMode Mode)
{
	switch (Mode)
	{
	case EPolicePursuitV2SteeringMode::CloseRangeAggressive:
		return TEXT("CloseRangeAggressive");
	case EPolicePursuitV2SteeringMode::Mixed:
		return TEXT("Mixed");
	case EPolicePursuitV2SteeringMode::LaneBiased:
		return TEXT("LaneBiased");
	case EPolicePursuitV2SteeringMode::LaneBiasedTrafficQueued:
		return TEXT("LaneBiasedTrafficQueued");
	case EPolicePursuitV2SteeringMode::DirectFallback:
	default:
		return TEXT("DirectFallback");
	}
}

const TCHAR* PoliceV2UnitRoleToString(const EPolicePursuitV2UnitRole Role)
{
	switch (Role)
	{
	case EPolicePursuitV2UnitRole::Interceptor:
		return TEXT("Interceptor");
	case EPolicePursuitV2UnitRole::Pressure:
		return TEXT("Pressure");
	case EPolicePursuitV2UnitRole::Search:
		return TEXT("Search");
	case EPolicePursuitV2UnitRole::Roadblock:
		return TEXT("Roadblock");
	case EPolicePursuitV2UnitRole::Transport:
		return TEXT("Transport");
	case EPolicePursuitV2UnitRole::Follower:
	default:
		return TEXT("Follower");
	}
}

FString PoliceV2FormatNameArray(const TArray<FName>& Names)
{
	FString Result;
	for (const FName Name : Names)
	{
		if (!Result.IsEmpty())
		{
			Result += TEXT("|");
		}
		Result += Name.ToString();
	}
	return Result.IsEmpty() ? TEXT("none") : Result;
}

void PoliceV2AppendVehicleSeatAttachmentDebugLine(const UObject* WorldContext, const FString& Line)
{
	if (!PoliceV2ShouldWriteContinuousFileLogs() && !PoliceRuntimeValidationLogging::IsEnabled())
	{
		return;
	}

	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const FString FullLine = FString::Printf(
		TEXT("[%s] world=%.3f %s"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		World ? World->GetTimeSeconds() : 0.0f,
		*Line);
	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("VehicleSeatAttachmentDebug.log"), FullLine);
}

FString PoliceV2BuildTargetAttachmentDebugBlob(const UObject* WorldContextObject, const AActor* TargetActor)
{
	APlayerController* const PlayerController = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	const APawn* const PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	const ACitySamplePlayerController* const CitySamplePlayerController = Cast<ACitySamplePlayerController>(PlayerController);
	const AActor* const CurrentPlayerVehicle = CitySamplePlayerController ? CitySamplePlayerController->GetCurrentPlayerVehicle() : nullptr;

	return FString::Printf(
		TEXT("target=%s targetClass=%s targetLoc=%s targetVel=%s playerPawn=%s playerPawnClass=%s currentPlayerVehicle=%s targetIsPlayerPawn=%d targetIsCurrentPlayerVehicle=%d playerPawnIsVehicle=%d"),
		*GetNameSafe(TargetActor),
		TargetActor ? *GetNameSafe(TargetActor->GetClass()) : TEXT("None"),
		TargetActor ? *PoliceV2FormatVector(TargetActor->GetActorLocation()) : TEXT("(0,0,0)"),
		TargetActor ? *PoliceV2FormatVector(TargetActor->GetVelocity()) : TEXT("(0,0,0)"),
		*GetNameSafe(PlayerPawn),
		PlayerPawn ? *GetNameSafe(PlayerPawn->GetClass()) : TEXT("None"),
		*GetNameSafe(CurrentPlayerVehicle),
		TargetActor && TargetActor == PlayerPawn ? 1 : 0,
		TargetActor && TargetActor == CurrentPlayerVehicle ? 1 : 0,
		PlayerPawn && PlayerPawn->IsA<ACitySampleVehicleBase>() ? 1 : 0);
}

bool PoliceV2ReadBoolProperty(const UObject* Object, const FName PropertyName, const bool bDefaultValue)
{
	if (!Object)
	{
		return bDefaultValue;
	}

	if (const FBoolProperty* BoolProperty = FindFProperty<FBoolProperty>(Object->GetClass(), PropertyName))
	{
		return BoolProperty->GetPropertyValue_InContainer(Object);
	}

	return bDefaultValue;
}

bool PoliceV2HasConfiguredZoneGraphTagFilter(const FZoneGraphTagFilter& Filter)
{
	return Filter.AnyTags != FZoneGraphTagMask::None ||
		Filter.AllTags != FZoneGraphTagMask::None ||
		Filter.NotTags != FZoneGraphTagMask::None;
}

FCollisionObjectQueryParams PoliceV2MakePursuitBlockingObjectParams()
{
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);
	return ObjectParams;
}

bool IsPoliceV2PlayerControlledTarget(const AActor* TargetActor, const UObject* WorldContextObject)
{
	if (!IsValid(TargetActor))
	{
		return false;
	}

	if (const APawn* TargetPawn = Cast<const APawn>(TargetActor))
	{
		if (TargetPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (const AController* TargetController = Cast<const AController>(TargetActor))
	{
		if (TargetController->IsPlayerController())
		{
			return true;
		}
	}

	if (const APawn* InstigatorPawn = TargetActor->GetInstigator())
	{
		if (InstigatorPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(WorldContextObject, 0);
	return IsValid(PlayerPawn) &&
		(TargetActor == PlayerPawn ||
		 TargetActor->GetInstigator() == PlayerPawn ||
		 TargetActor->GetOwner() == PlayerPawn);
}
}

UPolicePursuitDriverComponent::UPolicePursuitDriverComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.04f;
}

void UPolicePursuitDriverComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(false);
}

void UPolicePursuitDriverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RestoreReverseAsBrakeAfterPursuit();
	Super::EndPlay(EndPlayReason);
}

void UPolicePursuitDriverComponent::StartPursuit(
	AActor* NewTarget,
	const UPoliceVehicleBehaviorProfile* NewBehaviorProfile,
	const float InSearchDurationSeconds)
{
	AActor* const EffectiveTarget = ResolveEffectiveTargetActor(NewTarget);
	TargetActor = EffectiveTarget ? EffectiveTarget : NewTarget;
	BehaviorProfile = const_cast<UPoliceVehicleBehaviorProfile*>(NewBehaviorProfile ? NewBehaviorProfile : GetDefault<UPoliceVehicleBehaviorProfile>());
	SearchDurationSeconds = FMath::Max(1.0f, InSearchDurationSeconds);
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PursuitStartTimeSeconds = CurrentTimeSeconds;
	VehicleReadyDeadlineTimeSeconds = CurrentTimeSeconds + 1.25f;
	bVehicleReadyForInput = false;
	NextTelemetryLogTimeSeconds = CurrentTimeSeconds;
	NextComponentTelemetryLogTimeSeconds = CurrentTimeSeconds;
	NextLanePursuitLogTimeSeconds = CurrentTimeSeconds;
	NextCrimePressureReportTimeSeconds = CurrentTimeSeconds;
	NextDismountAttemptTimeSeconds = CurrentTimeSeconds;
	NextSeatAttachmentTargetDebugLogTimeSeconds = CurrentTimeSeconds;
	LastPursuitSteeringMode = EPolicePursuitV2SteeringMode::DirectFallback;
	LastPursuitSteeringDecisionTimeSeconds = -1000.0f;
	bLastPursuitTargetWasPedestrian = false;
	LastPursuitSteeringFallbackReason = TEXT("None");
	VehicleReadinessFailureReason = TEXT("None");
	bVehicleReadinessFailed = false;
	if (IsValid(TargetActor.Get()))
	{
		LastKnownTargetLocation = TargetActor->GetActorLocation();
		LastKnownTargetVelocity = TargetActor->GetVelocity();
		LastSeenTargetTimeSeconds = CurrentTimeSeconds;
	}
	bPursuitActive = true;
	SetComponentTickEnabled(true);
	if (ACitySampleVehicleBase* Vehicle = GetOwnerVehicle())
	{
		EnableReverseAsBrakeForPursuit(*Vehicle);
		AppendTelemetryLog(
			TEXT("police_v2_vehicle_telemetry.log"),
			FString::Printf(
				TEXT("START time=%.3f vehicle=%s requestedTarget=%s target=%s searchDuration=%.2f"),
				CurrentTimeSeconds,
				*GetNameSafe(Vehicle),
				*GetNameSafe(NewTarget),
				*GetNameSafe(TargetActor.Get()),
				SearchDurationSeconds));
		PoliceV2AppendVehicleSeatAttachmentDebugLine(
			this,
			FString::Printf(
				TEXT("POLICE_TARGET phase=START time=%.3f policeVehicle=%s requestedTarget=%s %s searchDuration=%.2f"),
				CurrentTimeSeconds,
				*GetNameSafe(Vehicle),
				*GetNameSafe(NewTarget),
				*PoliceV2BuildTargetAttachmentDebugBlob(this, TargetActor.Get()),
				SearchDurationSeconds));
		LogVehicleComponentTelemetry(*Vehicle);
	}
}

void UPolicePursuitDriverComponent::StopPursuit()
{
	bPursuitActive = false;
	TargetActor.Reset();
	LastPursuitSteeringMode = EPolicePursuitV2SteeringMode::DirectFallback;
	LastPursuitSteeringDecisionTimeSeconds = -1000.0f;
	bLastPursuitTargetWasPedestrian = false;
	LastPursuitSteeringFallbackReason = TEXT("None");
	if (ACitySampleVehicleBase* Vehicle = GetOwnerVehicle())
	{
		ApplyVehicleInputs(*Vehicle, 0.0f, 0.0f, true, 0.0f, true);
		RestoreReverseAsBrakeAfterPursuit();
		AppendTelemetryLog(
			TEXT("police_v2_vehicle_telemetry.log"),
			FString::Printf(
				TEXT("STOP time=%.3f vehicle=%s loc=%s vel=%s forwardSpeed=%.1f"),
				GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
				*GetNameSafe(Vehicle),
				*PoliceV2FormatVector(Vehicle->GetActorLocation()),
				*PoliceV2FormatVector(Vehicle->GetVelocity()),
				Vehicle->GetForwardSpeed()));
	}
	SetComponentTickEnabled(false);
}

void UPolicePursuitDriverComponent::EnableReverseAsBrakeForPursuit(ACitySampleVehicleBase& Vehicle)
{
	UChaosWheeledVehicleMovementComponent* MoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle.GetVehicleMovementComponent());
	if (!MoveComp)
	{
		return;
	}

	if (!bHasOriginalReverseAsBrake || ReverseAsBrakeMovementComponent.Get() != MoveComp)
	{
		ReverseAsBrakeMovementComponent = MoveComp;
		bOriginalReverseAsBrake = MoveComp->bReverseAsBrake;
		bHasOriginalReverseAsBrake = true;
	}

	if (!MoveComp->bReverseAsBrake)
	{
		MoveComp->bReverseAsBrake = true;
		AppendTelemetryLog(
			TEXT("police_v2_vehicle_telemetry.log"),
			FString::Printf(
				TEXT("REVERSE_AS_BRAKE_OVERRIDE vehicle=%s original=0 active=1"),
				*GetNameSafe(&Vehicle)));
	}
}

void UPolicePursuitDriverComponent::RestoreReverseAsBrakeAfterPursuit()
{
	if (!bHasOriginalReverseAsBrake)
	{
		return;
	}

	if (UChaosWheeledVehicleMovementComponent* MoveComp = ReverseAsBrakeMovementComponent.Get())
	{
		MoveComp->bReverseAsBrake = bOriginalReverseAsBrake;
		AppendTelemetryLog(
			TEXT("police_v2_vehicle_telemetry.log"),
			FString::Printf(
				TEXT("REVERSE_AS_BRAKE_RESTORE vehicle=%s restored=%d"),
				*GetNameSafe(GetOwnerVehicle()),
				bOriginalReverseAsBrake ? 1 : 0));
	}

	ReverseAsBrakeMovementComponent.Reset();
	bHasOriginalReverseAsBrake = false;
	bOriginalReverseAsBrake = false;
}

void UPolicePursuitDriverComponent::RecordPursuitSteeringDecision(
	const EPolicePursuitV2SteeringMode Mode,
	const float CurrentTimeSeconds,
	const bool bTargetIsPedestrian,
	const FString& FallbackReason)
{
	LastPursuitSteeringMode = Mode;
	LastPursuitSteeringDecisionTimeSeconds = CurrentTimeSeconds;
	bLastPursuitTargetWasPedestrian = bTargetIsPedestrian;
	LastPursuitSteeringFallbackReason = FallbackReason.IsEmpty() ? TEXT("None") : FallbackReason;
}

bool UPolicePursuitDriverComponent::IsRecentLaneGuidedPursuit(
	const float CurrentTimeSeconds,
	const float MaxAgeSeconds) const
{
	const bool bRecent = CurrentTimeSeconds - LastPursuitSteeringDecisionTimeSeconds <= FMath::Max(0.0f, MaxAgeSeconds);
	if (!bRecent)
	{
		return false;
	}

	return LastPursuitSteeringMode == EPolicePursuitV2SteeringMode::Mixed ||
		LastPursuitSteeringMode == EPolicePursuitV2SteeringMode::LaneBiased ||
		LastPursuitSteeringMode == EPolicePursuitV2SteeringMode::LaneBiasedTrafficQueued;
}

bool UPolicePursuitDriverComponent::IsRecentLaneTrafficQueuedPursuit(
	const float CurrentTimeSeconds,
	const float MaxAgeSeconds) const
{
	return IsRecentLaneGuidedPursuit(CurrentTimeSeconds, MaxAgeSeconds) &&
		LastPursuitSteeringMode == EPolicePursuitV2SteeringMode::LaneBiasedTrafficQueued;
}

bool UPolicePursuitDriverComponent::WasRecentPursuitTargetPedestrian(
	const float CurrentTimeSeconds,
	const float MaxAgeSeconds) const
{
	return IsRecentLaneGuidedPursuit(CurrentTimeSeconds, MaxAgeSeconds) && bLastPursuitTargetWasPedestrian;
}

FString UPolicePursuitDriverComponent::GetRecentPursuitSteeringDebugString() const
{
	return FString::Printf(
		TEXT("mode=%s age=%.2f pedestrian=%d fallback=%s"),
		PoliceV2SteeringModeToString(LastPursuitSteeringMode),
		GetWorld() ? GetWorld()->GetTimeSeconds() - LastPursuitSteeringDecisionTimeSeconds : -1.0f,
		bLastPursuitTargetWasPedestrian ? 1 : 0,
		*LastPursuitSteeringFallbackReason);
}

bool UPolicePursuitDriverComponent::HasPursuitReadinessFailure(FString* OutReason) const
{
	if (OutReason)
	{
		*OutReason = VehicleReadinessFailureReason;
	}
	return bVehicleReadinessFailed;
}

void UPolicePursuitDriverComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bPursuitActive)
	{
		return;
	}

	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	if (!Vehicle || Vehicle->IsPossessedByPlayer())
	{
		StopPursuit();
		return;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (!bVehicleReadyForInput)
	{
		FString NotReadyReason;
		bVehicleReadyForInput = IsVehicleReadyForPursuit(*Vehicle, &NotReadyReason);
		if (bVehicleReadyForInput)
		{
			AppendTelemetryLog(
				TEXT("police_v2_vehicle_telemetry.log"),
				FString::Printf(
					TEXT("READY_OK time=%.3f vehicle=%s reason=%s loc=%s vel=%s"),
					CurrentTimeSeconds,
					*GetNameSafe(Vehicle),
					*NotReadyReason,
					*PoliceV2FormatVector(Vehicle->GetActorLocation()),
					*PoliceV2FormatVector(Vehicle->GetVelocity())));
		}
		if (!bVehicleReadyForInput && CurrentTimeSeconds < VehicleReadyDeadlineTimeSeconds)
		{
			ApplyVehicleInputs(*Vehicle, 0.0f, 0.0f, true, 0.0f, true);
			AppendTelemetryLog(
				TEXT("police_v2_vehicle_telemetry.log"),
				FString::Printf(
					TEXT("READY_WAIT time=%.3f vehicle=%s reason=%s loc=%s vel=%s"),
					CurrentTimeSeconds,
					*GetNameSafe(Vehicle),
					*NotReadyReason,
					*PoliceV2FormatVector(Vehicle->GetActorLocation()),
					*PoliceV2FormatVector(Vehicle->GetVelocity())));
			return;
		}

		if (!bVehicleReadyForInput)
		{
			VehicleReadinessFailureReason = NotReadyReason;
			bVehicleReadinessFailed = true;
			AppendTelemetryLog(
				TEXT("police_v2_vehicle_telemetry.log"),
				FString::Printf(
					TEXT("READY_TIMEOUT_RETIRE_REQUEST time=%.3f vehicle=%s reason=%s"),
					CurrentTimeSeconds,
					*GetNameSafe(Vehicle),
					*NotReadyReason));
			ApplyVehicleInputs(*Vehicle, 0.0f, 0.0f, true, 0.0f, true);
			StopPursuit();
			return;
		}
	}

	FVector DesiredLocation = FVector::ZeroVector;
	bool bSearching = false;
	bool bHasLineOfSight = false;
	if (!ResolveDesiredTargetLocation(CurrentTimeSeconds, DesiredLocation, bSearching, bHasLineOfSight))
	{
		StopPursuit();
		return;
	}

	if (AActor* const EffectiveTarget = ResolveEffectiveTargetActor(TargetActor.Get()))
	{
		if (EffectiveTarget != TargetActor.Get())
		{
			TargetActor = EffectiveTarget;
		}
		ReportCrimePressure(EffectiveTarget, bHasLineOfSight, bSearching, CurrentTimeSeconds);
	}
	FVector SteeringTargetLocation = DesiredLocation;
	ResolveLaneAwarePursuitTarget(DesiredLocation, bSearching, bHasLineOfSight, CurrentTimeSeconds, SteeringTargetLocation);
	if (CurrentTimeSeconds >= NextSeatAttachmentTargetDebugLogTimeSeconds)
	{
		NextSeatAttachmentTargetDebugLogTimeSeconds = CurrentTimeSeconds + 0.5f;
		PoliceV2AppendVehicleSeatAttachmentDebugLine(
			this,
			FString::Printf(
				TEXT("POLICE_TARGET phase=TICK time=%.3f policeVehicle=%s %s desired=%s steeringTarget=%s searching=%d los=%d active=%d"),
				CurrentTimeSeconds,
				*GetNameSafe(Vehicle),
				*PoliceV2BuildTargetAttachmentDebugBlob(this, TargetActor.Get()),
				*PoliceV2FormatVector(DesiredLocation),
				*PoliceV2FormatVector(SteeringTargetLocation),
				bSearching ? 1 : 0,
				bHasLineOfSight ? 1 : 0,
				bPursuitActive ? 1 : 0));
	}
	ApplyPursuitInput(DeltaTime, SteeringTargetLocation, bSearching);
}

const UPoliceVehicleBehaviorProfile* UPolicePursuitDriverComponent::GetBehaviorProfile() const
{
	return BehaviorProfile ? BehaviorProfile.Get() : GetDefault<UPoliceVehicleBehaviorProfile>();
}

AActor* UPolicePursuitDriverComponent::ResolveEffectiveTargetActor(AActor* Candidate) const
{
	APlayerController* const PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	const ACitySamplePlayerController* const CitySamplePlayerController = Cast<ACitySamplePlayerController>(PlayerController);
	ACitySampleVehicleBase* const CurrentPlayerVehicle = Cast<ACitySampleVehicleBase>(
		CitySamplePlayerController ? CitySamplePlayerController->GetCurrentPlayerVehicle() : nullptr);
	const APawn* const PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!IsValid(CurrentPlayerVehicle))
	{
		return Candidate;
	}

	const AActor* const DriverOccupant = CurrentPlayerVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver);
	const APawn* const DriverPawn = Cast<APawn>(DriverOccupant);
	const bool bPlayerIsDrivingCurrentVehicle =
		PlayerController &&
		(PlayerPawn == CurrentPlayerVehicle ||
		 CurrentPlayerVehicle->IsPossessedByPlayer() ||
		 (IsValid(PlayerPawn) && DriverOccupant == PlayerPawn) ||
		 (DriverPawn && DriverPawn->IsPlayerControlled()));

	if (!bPlayerIsDrivingCurrentVehicle)
	{
		return Candidate == CurrentPlayerVehicle ? const_cast<APawn*>(PlayerPawn) : Candidate;
	}

	if (Candidate == CurrentPlayerVehicle)
	{
		return Candidate;
	}

	if (!IsValid(Candidate) || Candidate == PlayerPawn || IsPoliceV2PlayerControlledTarget(Candidate, this))
	{
		return CurrentPlayerVehicle;
	}

	if (DriverOccupant == Candidate)
	{
		return CurrentPlayerVehicle;
	}

	return Candidate;
}

bool UPolicePursuitDriverComponent::ResolveDesiredTargetLocation(
	const float CurrentTimeSeconds,
	FVector& OutLocation,
	bool& bOutSearching,
	bool& bOutHasLineOfSight)
{
	bOutHasLineOfSight = false;
	UPoliceSquadBlackboardSubsystem* Blackboard = GetWorld() ? GetWorld()->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr;
	AActor* Target = TargetActor.Get();
	if (!IsValid(Target))
	{
		if (Blackboard)
		{
			Target = Blackboard->GetPrimaryTargetActor();
			TargetActor = Target;
		}
	}
	if (AActor* const EffectiveTarget = ResolveEffectiveTargetActor(Target))
	{
		if (EffectiveTarget != Target)
		{
			Target = EffectiveTarget;
			TargetActor = EffectiveTarget;
			if (Blackboard)
			{
				Blackboard->SetPrimaryTarget(EffectiveTarget, ResolveCurrentWantedLevel());
			}
		}
	}

	if (IsValid(Target))
	{
		const bool bHasLineOfSight = HasLineOfSightToTarget(Target);
		if (bHasLineOfSight)
		{
			LastKnownTargetLocation = Target->GetActorLocation();
			LastKnownTargetVelocity = Target->GetVelocity();
			LastSeenTargetTimeSeconds = CurrentTimeSeconds;
			bOutSearching = false;
			bOutHasLineOfSight = true;

			if (Blackboard)
			{
				Blackboard->ReportTargetSighting(GetOwner(), Target, LastKnownTargetLocation, LastKnownTargetVelocity, true);
			}
		}
	}

	if (Blackboard)
	{
		const FPolicePursuitV2TargetMemory& TargetMemory = Blackboard->GetTargetMemory();
		const bool bMemoryFresh = TargetMemory.bHasKnownLocation &&
			CurrentTimeSeconds - TargetMemory.LastSeenTimeSeconds <= SearchDurationSeconds;
		if (bMemoryFresh && TargetMemory.LastSeenTimeSeconds > LastSeenTargetTimeSeconds + KINDA_SMALL_NUMBER)
		{
			LastKnownTargetLocation = TargetMemory.LastKnownLocation;
			LastKnownTargetVelocity = TargetMemory.LastKnownVelocity;
			LastSeenTargetTimeSeconds = TargetMemory.LastSeenTimeSeconds;
		}
	}

	if (CurrentTimeSeconds - LastSeenTargetTimeSeconds <= SearchDurationSeconds)
	{
		const bool bIsSearching = CurrentTimeSeconds - LastSeenTargetTimeSeconds > 0.5f;
		const int32 WantedLevel = ResolveCurrentWantedLevel();
		const bool bLowWantedContainment = ShouldUseLowWantedContainment(WantedLevel);
		const float LookAheadSeconds = bIsSearching
			? (bLowWantedContainment ? 0.15f : 0.4f)
			: (bLowWantedContainment ? 0.12f : 0.75f);
		OutLocation = LastKnownTargetLocation + LastKnownTargetVelocity.GetClampedToMaxSize(4500.0f) * LookAheadSeconds;
		bOutSearching = bIsSearching;
		return true;
	}

	return false;
}

bool UPolicePursuitDriverComponent::ResolveLaneAwarePursuitTarget(
	const FVector& RawDesiredLocation,
	const bool bSearching,
	const bool bHasLineOfSight,
	const float CurrentTimeSeconds,
	FVector& OutLocation)
{
	OutLocation = RawDesiredLocation;

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	UWorld* World = GetWorld();
	const int32 WantedLevel = ResolveCurrentWantedLevel();
	const FVector VehicleLocation = Vehicle ? Vehicle->GetActorLocation() : FVector::ZeroVector;
	const float DistanceToRawTarget = Vehicle ? FVector::Dist2D(VehicleLocation, RawDesiredLocation) : 0.0f;
	const AActor* const PolicyTarget = ResolveEffectiveTargetActor(TargetActor.Get());
	const bool bTargetIsVehicle = PolicyTarget && PolicyTarget->IsA<ACitySampleVehicleBase>();
	const bool bTargetIsPedestrian = PolicyTarget && IsPoliceV2PlayerControlledTarget(PolicyTarget, this) && !bTargetIsVehicle;
	const UPoliceWantedResponseProfile* WantedProfile = Settings ? Settings->ResolveWantedResponseProfile() : nullptr;
	const FPoliceWantedLevelResponseRule WantedRule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(WantedLevel)
		: FPoliceWantedLevelResponseRule();
	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	const UPoliceVehicleAgentComponent* AgentComponent = Vehicle ? Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>() : nullptr;
	const EPolicePursuitV2UnitRole UnitRole = AgentComponent ? AgentComponent->GetUnitRole() : EPolicePursuitV2UnitRole::Follower;
	const bool bHighWanted = WantedLevel >= FMath::Clamp(Settings ? Settings->PursuitHighWantedDirectChaseLevel : 4, 1, 5);
	const float DistanceToPolicyTarget = Vehicle && PolicyTarget
		? FVector::Dist2D(VehicleLocation, PolicyTarget->GetActorLocation())
		: DistanceToRawTarget;
	const float CloseRangeDistance = bTargetIsVehicle || bTargetIsPedestrian
		? DistanceToPolicyTarget
		: DistanceToRawTarget;

	FVector TacticalDesiredLocation = RawDesiredLocation;
	FString RoleTacticReason = TEXT("None");
	if (Vehicle && Profile && PolicyTarget && bTargetIsVehicle && !bSearching && WantedLevel >= 3)
	{
		const FVector TargetLocation = PolicyTarget->GetActorLocation();
		FVector TargetVelocity = PolicyTarget->GetVelocity();
		TargetVelocity.Z = 0.0f;
		const float TargetSpeed = TargetVelocity.Size();
		FVector TargetForward = TargetSpeed > 300.0f
			? TargetVelocity.GetSafeNormal()
			: PolicyTarget->GetActorForwardVector().GetSafeNormal2D();
		if (TargetForward.IsNearlyZero())
		{
			TargetForward = (RawDesiredLocation - TargetLocation).GetSafeNormal2D();
		}
		if (TargetForward.IsNearlyZero())
		{
			TargetForward = PolicyTarget->GetActorForwardVector().GetSafeNormal2D();
		}

		FVector TargetRight = PolicyTarget->GetActorRightVector().GetSafeNormal2D();
		if (TargetRight.IsNearlyZero() && !TargetForward.IsNearlyZero())
		{
			TargetRight = FVector::CrossProduct(FVector::UpVector, TargetForward).GetSafeNormal();
		}
		const float SideSign = FVector::DotProduct(VehicleLocation - TargetLocation, TargetRight) >= 0.0f ? 1.0f : -1.0f;
		const float SpeedAlpha = FMath::Clamp((TargetSpeed - 900.0f) / 3600.0f, 0.0f, 1.0f);
		const float InterceptWeight = FMath::Clamp(Profile->InterceptWeight, 0.0f, 1.0f);
		const float FlankWeight = FMath::Clamp(Profile->FlankWeight, 0.0f, 1.0f);

		switch (UnitRole)
		{
		case EPolicePursuitV2UnitRole::Interceptor:
		{
			const float AheadDistance = FMath::Lerp(1100.0f, 3200.0f, SpeedAlpha) * FMath::Lerp(0.70f, 1.20f, InterceptWeight);
			const float SideDistance = FMath::Lerp(160.0f, 850.0f, FlankWeight) * FMath::Lerp(0.55f, 1.0f, SpeedAlpha);
			TacticalDesiredLocation = TargetLocation + TargetForward * AheadDistance + TargetRight * SideSign * SideDistance;
			RoleTacticReason = FString::Printf(TEXT("InterceptorCutoff ahead=%.0f side=%.0f speed=%.0f"), AheadDistance, SideDistance * SideSign, TargetSpeed);
			break;
		}
		case EPolicePursuitV2UnitRole::Pressure:
		{
			const float RearDistance = FMath::Lerp(520.0f, 1250.0f, SpeedAlpha) * FMath::Lerp(0.80f, 1.15f, InterceptWeight);
			const float SideDistance = FMath::Lerp(260.0f, 980.0f, FlankWeight);
			TacticalDesiredLocation = TargetLocation - TargetForward * RearDistance + TargetRight * SideSign * SideDistance;
			RoleTacticReason = FString::Printf(TEXT("PressureFlank rear=%.0f side=%.0f speed=%.0f"), RearDistance, SideDistance * SideSign, TargetSpeed);
			break;
		}
		default:
			break;
		}

		TacticalDesiredLocation.Z = RawDesiredLocation.Z;
		OutLocation = TacticalDesiredLocation;
	}

	auto LogDecision = [&](const EPolicePursuitV2SteeringMode Mode, const FString& FallbackReason, const FString& LaneHandleString, const uint32 LaneTags, const int32 LaneVehicles, const int32 LaneReserved, const float LaneSpace, const float LaneScore, const FVector& LaneTarget, const FVector& FinalTarget)
	{
		RecordPursuitSteeringDecision(Mode, CurrentTimeSeconds, bTargetIsPedestrian, FallbackReason);

		if (!PoliceV2ShouldWriteContinuousFileLogs())
		{
			return;
		}

		if (!Settings || !Settings->bEnableLanePursuitFileLog || CurrentTimeSeconds < NextLanePursuitLogTimeSeconds)
		{
			return;
		}

		NextLanePursuitLogTimeSeconds = CurrentTimeSeconds + FMath::Max(0.02f, Settings->PursuitLaneDebugLogIntervalSeconds);
		AppendLanePursuitLog(FString::Printf(
			TEXT("time=%.3f build=%s vehicle=%s role=%s raw=%s tactical=%s laneTarget=%s final=%s lane=%s tags=0x%08X occ={vehicles:%d reserved:%d space:%.0f score:%.1f} dist=%.0f wanted=%d targetVehicle=%d targetPedestrian=%d searching=%d los=%d mode=%s tactic=%s fallback=%s"),
			CurrentTimeSeconds,
			*PoliceV2BuildConfigString(),
			*GetNameSafe(Vehicle),
			PoliceV2UnitRoleToString(UnitRole),
			*PoliceV2FormatVector(RawDesiredLocation),
			*PoliceV2FormatVector(TacticalDesiredLocation),
			*PoliceV2FormatVector(LaneTarget),
			*PoliceV2FormatVector(FinalTarget),
			*LaneHandleString,
			LaneTags,
			LaneVehicles,
			LaneReserved,
			LaneSpace,
			LaneScore,
			DistanceToRawTarget,
			WantedLevel,
			bTargetIsVehicle ? 1 : 0,
			bTargetIsPedestrian ? 1 : 0,
			bSearching ? 1 : 0,
			bHasLineOfSight ? 1 : 0,
			PoliceV2SteeringModeToString(Mode),
			*RoleTacticReason,
			*FallbackReason));
	};

	if (!Settings || !Settings->bEnableLaneAwarePursuit)
	{
		LogDecision(EPolicePursuitV2SteeringMode::DirectFallback, TEXT("LaneAwarenessDisabled"), TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	if (!Vehicle || !World)
	{
		LogDecision(EPolicePursuitV2SteeringMode::DirectFallback, TEXT("InvalidVehicleOrWorld"), TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	float DirectChaseDistance = bHighWanted
		? FMath::Max(100.0f, Settings->PursuitHighWantedDirectChaseDistanceCm)
		: FMath::Max(100.0f, Settings->PursuitCloseRangeDirectChaseDistanceCm);
	switch (WantedRule.Aggression)
	{
	case EPolicePursuitV2Aggression::Restrained:
		DirectChaseDistance *= 0.65f;
		break;
	case EPolicePursuitV2Aggression::Standard:
		DirectChaseDistance *= 0.85f;
		break;
	case EPolicePursuitV2Aggression::HardRealistic:
	default:
		break;
	}
	if (UnitRole == EPolicePursuitV2UnitRole::Pressure)
	{
		DirectChaseDistance *= 1.12f;
	}
	else if (UnitRole == EPolicePursuitV2UnitRole::Follower || UnitRole == EPolicePursuitV2UnitRole::Search)
	{
		DirectChaseDistance *= 0.90f;
	}
	if (bTargetIsVehicle && !WantedRule.bAllowPIT && !bHighWanted)
	{
		DirectChaseDistance *= 0.70f;
	}
	if (bTargetIsPedestrian)
	{
		DirectChaseDistance = FMath::Min(DirectChaseDistance, FMath::Max(100.0f, Settings->PursuitPedestrianDirectChaseDistanceCm));
	}
	const bool bAllowCloseRangeAggression = bTargetIsPedestrian ||
		WantedRule.bAllowPIT ||
		bHighWanted ||
		WantedRule.Aggression == EPolicePursuitV2Aggression::HardRealistic ||
		UnitRole == EPolicePursuitV2UnitRole::Pressure;
	if (CloseRangeDistance <= DirectChaseDistance && bAllowCloseRangeAggression)
	{
		LogDecision(EPolicePursuitV2SteeringMode::CloseRangeAggressive, TEXT("WithinDirectChaseDistance"), TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	UZoneGraphSubsystem* ZoneGraphSubsystem = UWorld::GetSubsystem<UZoneGraphSubsystem>(World);
	const UMassTrafficSubsystem* MassTrafficSubsystem = World->GetSubsystem<UMassTrafficSubsystem>();
	const UMassTrafficSettings* MassTrafficSettings = GetDefault<UMassTrafficSettings>();
	if (!ZoneGraphSubsystem || !MassTrafficSubsystem || !MassTrafficSettings || !PoliceV2HasConfiguredZoneGraphTagFilter(MassTrafficSettings->TrafficLaneFilter))
	{
		LogDecision(EPolicePursuitV2SteeringMode::DirectFallback, TEXT("MissingZoneGraphOrMassTraffic"), TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	const float LaneSearchRadius = FMath::Max(200.0f, Settings->PursuitLaneSearchRadiusCm);
	const float LaneVerticalTolerance = FMath::Max(0.0f, Settings->PursuitLaneVerticalToleranceCm);
	const FBox SearchBounds(
		TacticalDesiredLocation - FVector(LaneSearchRadius, LaneSearchRadius, LaneVerticalTolerance),
		TacticalDesiredLocation + FVector(LaneSearchRadius, LaneSearchRadius, LaneVerticalTolerance));

	TArray<FZoneGraphLaneHandle> CandidateLanes;
	if (!ZoneGraphSubsystem->FindOverlappingLanes(SearchBounds, MassTrafficSettings->TrafficLaneFilter, CandidateLanes) || CandidateLanes.IsEmpty())
	{
		LogDecision(EPolicePursuitV2SteeringMode::DirectFallback, TEXT("NoNearbyVehicleLane"), TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	const FVector DirectionToTarget = (TacticalDesiredLocation - VehicleLocation).GetSafeNormal2D();
	const float MaxProjectionDistanceSqr = FMath::Square(FMath::Max(100.0f, Settings->PursuitLaneMaxProjectionDistanceCm));
	float RoleLaneLookAheadScale = 1.0f;
	if (Profile)
	{
		switch (UnitRole)
		{
		case EPolicePursuitV2UnitRole::Interceptor:
			RoleLaneLookAheadScale = 1.0f + FMath::Clamp(Profile->InterceptWeight, 0.0f, 1.0f);
			break;
		case EPolicePursuitV2UnitRole::Pressure:
			RoleLaneLookAheadScale = 1.0f + FMath::Clamp(Profile->InterceptWeight, 0.0f, 1.0f) * 0.35f;
			break;
		case EPolicePursuitV2UnitRole::Search:
			RoleLaneLookAheadScale = 0.85f;
			break;
		case EPolicePursuitV2UnitRole::Follower:
		default:
			break;
		}
	}
	const float LookAheadDistance = FMath::Max(0.0f, Settings->PursuitLaneTargetLookAheadCm) * RoleLaneLookAheadScale;
	const float OccupancyPenalty = FMath::Max(0.0f, Settings->PursuitLaneOccupancyPenalty);
	const float ReservedPenalty = FMath::Max(0.0f, Settings->PursuitLaneReservedPenalty);
	const float WrongDirectionPenalty = FMath::Max(0.0f, Settings->PursuitLaneWrongDirectionPenalty);
	const float DynamicBlockerPenalty = FMath::Max(0.0f, Settings->PursuitLaneDynamicBlockerPenalty);

	FVector BestLaneTarget = FVector::ZeroVector;
	FString BestLaneHandleString = TEXT("None");
	FString BestLaneCautionReason = TEXT("None");
	uint32 BestLaneTags = 0;
	int32 BestLaneVehicles = 0;
	int32 BestLaneReserved = 0;
	float BestLaneSpace = 0.0f;
	float BestScore = TNumericLimits<float>::Max();
	FString RejectionReason = TEXT("NoValidLaneAfterPolicy");

	for (const FZoneGraphLaneHandle& LaneHandle : CandidateLanes)
	{
		if (!LaneHandle.IsValid() || !MassTrafficSubsystem->HasTrafficDataForZoneGraph(LaneHandle.DataHandle))
		{
			RejectionReason = TEXT("LaneMissingTrafficData");
			continue;
		}

		const FZoneGraphTrafficLaneData* TrafficLaneData = MassTrafficSubsystem->GetTrafficLaneData(LaneHandle);
		if (!TrafficLaneData || !TrafficLaneData->bIsOpen || TrafficLaneData->ConstData.bIsIntersectionLane || TrafficLaneData->NextLanes.IsEmpty())
		{
			RejectionReason = TEXT("LaneClosedIntersectionOrDeadEnd");
			continue;
		}

		FZoneGraphTagMask LaneTags;
		if (!ZoneGraphSubsystem->GetLaneTags(LaneHandle, LaneTags) || !MassTrafficSettings->TrafficLaneFilter.Pass(LaneTags))
		{
			RejectionReason = TEXT("LaneTagRejected");
			continue;
		}

		FZoneGraphLaneLocation LaneLocation;
		float LaneDistanceSqr = 0.0f;
		if (!ZoneGraphSubsystem->FindNearestLocationOnLane(LaneHandle, SearchBounds, LaneLocation, LaneDistanceSqr) || !LaneLocation.IsValid())
		{
			RejectionReason = TEXT("LaneProjectionFailed");
			continue;
		}

		const float ProjectionDistanceSqr = FVector::DistSquared2D(LaneLocation.Position, TacticalDesiredLocation);
		if (ProjectionDistanceSqr > MaxProjectionDistanceSqr)
		{
			RejectionReason = TEXT("LaneProjectionTooFar");
			continue;
		}

		const float TargetDistanceAlongLane = FMath::Clamp(
			LaneLocation.DistanceAlongLane + LookAheadDistance,
			0.0f,
			FMath::Max(0.0f, TrafficLaneData->Length - 1.0f));
		FZoneGraphLaneLocation TargetLaneLocation = LaneLocation;
		if (LookAheadDistance > 0.0f &&
			!ZoneGraphSubsystem->CalculateLocationAlongLane(LaneHandle, TargetDistanceAlongLane, TargetLaneLocation))
		{
			TargetLaneLocation = LaneLocation;
		}

		const FVector LaneDirection = TargetLaneLocation.Direction.GetSafeNormal2D();
		const float DirectionDot = DirectionToTarget.IsNearlyZero() || LaneDirection.IsNearlyZero()
			? 0.25f
			: FVector::DotProduct(LaneDirection, DirectionToTarget);
		const FVector LaneUp = TargetLaneLocation.Up.GetSafeNormal().IsNearlyZero()
			? FVector::UpVector
			: TargetLaneLocation.Up.GetSafeNormal();
		const FVector LaneTarget = TargetLaneLocation.Position + LaneUp * 12.0f;

		FString PathBlockedReason;
		bool bDynamicVehicleOrPawnBlocker = false;
		float LaneDynamicBlockerPenalty = 0.0f;
		FString LaneCautionReason = TEXT("None");
		if (IsPursuitPathBlocked(
			VehicleLocation,
			LaneTarget,
			FMath::Max(20.0f, Settings->PursuitLanePathProbeRadiusCm),
			FMath::Max(100.0f, Settings->PursuitLanePathProbeMaxDistanceCm),
			PathBlockedReason,
			&bDynamicVehicleOrPawnBlocker))
		{
			if (!bDynamicVehicleOrPawnBlocker)
			{
				RejectionReason = FString::Printf(TEXT("LanePathBlocked:%s"), *PathBlockedReason);
				continue;
			}

			LaneDynamicBlockerPenalty = DynamicBlockerPenalty;
			LaneCautionReason = FString::Printf(TEXT("LaneDynamicBlockerQueued:%s"), *PathBlockedReason);
		}

		const float OccupancyScore =
			static_cast<float>(TrafficLaneData->NumVehiclesOnLane) * OccupancyPenalty +
			static_cast<float>(TrafficLaneData->NumReservedVehiclesOnLane) * ReservedPenalty +
			FMath::Max(0.0f, -DirectionDot) * WrongDirectionPenalty +
			FMath::Max(0.0f, 1200.0f - TrafficLaneData->SpaceAvailable) * 0.10f +
			LaneDynamicBlockerPenalty;
		const float Score = FMath::Sqrt(ProjectionDistanceSqr) + OccupancyScore;
		if (Score < BestScore)
		{
			BestScore = Score;
			BestLaneTarget = LaneTarget;
			BestLaneHandleString = LaneHandle.ToString();
			BestLaneCautionReason = LaneCautionReason;
			BestLaneTags = LaneTags.GetValue();
			BestLaneVehicles = TrafficLaneData->NumVehiclesOnLane;
			BestLaneReserved = TrafficLaneData->NumReservedVehiclesOnLane;
			BestLaneSpace = TrafficLaneData->SpaceAvailable;
		}
	}

	if (BestScore == TNumericLimits<float>::Max())
	{
		LogDecision(EPolicePursuitV2SteeringMode::DirectFallback, RejectionReason, TEXT("None"), 0, 0, 0, 0.0f, 0.0f, FVector::ZeroVector, OutLocation);
		return false;
	}

	FVector LaneGuidanceTarget = BestLaneTarget;
	FString LaneGuidanceHandleString = BestLaneHandleString;
	FString LaneGuidanceReason = BestLaneCautionReason;
	uint32 LaneGuidanceTags = BestLaneTags;
	int32 LaneGuidanceVehicles = BestLaneVehicles;
	int32 LaneGuidanceReserved = BestLaneReserved;
	float LaneGuidanceSpace = BestLaneSpace;
	float LaneGuidanceScore = BestScore;

	FVector BestCurrentLaneTarget = FVector::ZeroVector;
	FString BestCurrentLaneHandleString = TEXT("None");
	FString BestCurrentLaneReason = TEXT("None");
	uint32 BestCurrentLaneTags = 0;
	int32 BestCurrentLaneVehicles = 0;
	int32 BestCurrentLaneReserved = 0;
	float BestCurrentLaneSpace = 0.0f;
	float BestCurrentLaneDirectionDot = 0.0f;
	float BestCurrentLaneScore = TNumericLimits<float>::Max();
	const float CurrentLaneSearchRadius = FMath::Max(700.0f, Settings->PursuitLaneSearchRadiusCm * 0.55f);
	const float CurrentLaneProjectionRange = FMath::Max(CurrentLaneSearchRadius, Settings->PursuitLaneMaxProjectionDistanceCm);

	auto ConsiderCurrentLane = [&](const FZoneGraphLaneHandle& LaneHandle, const bool bSpawnSeed)
	{
		if (!LaneHandle.IsValid() || !MassTrafficSubsystem->HasTrafficDataForZoneGraph(LaneHandle.DataHandle))
		{
			return;
		}

		const FZoneGraphTrafficLaneData* TrafficLaneData = MassTrafficSubsystem->GetTrafficLaneData(LaneHandle);
		if (!TrafficLaneData || !TrafficLaneData->bIsOpen || TrafficLaneData->ConstData.bIsIntersectionLane || TrafficLaneData->NextLanes.IsEmpty())
		{
			return;
		}

		FZoneGraphTagMask LaneTags;
		if (!ZoneGraphSubsystem->GetLaneTags(LaneHandle, LaneTags) || !MassTrafficSettings->TrafficLaneFilter.Pass(LaneTags))
		{
			return;
		}

		FZoneGraphLaneLocation CurrentLaneLocation;
		float CurrentLaneDistanceSqr = 0.0f;
		if (!ZoneGraphSubsystem->FindNearestLocationOnLane(LaneHandle, VehicleLocation, CurrentLaneProjectionRange, CurrentLaneLocation, CurrentLaneDistanceSqr) ||
			!CurrentLaneLocation.IsValid())
		{
			return;
		}

		const FVector CurrentLaneDirection = CurrentLaneLocation.Direction.GetSafeNormal2D();
		const float DirectionDot = DirectionToTarget.IsNearlyZero() || CurrentLaneDirection.IsNearlyZero()
			? 0.25f
			: FVector::DotProduct(CurrentLaneDirection, DirectionToTarget);
		if (DirectionDot < -0.55f && !bSpawnSeed)
		{
			return;
		}

		const float RoleAdvance = FMath::Clamp(DistanceToRawTarget * 0.12f, 350.0f, 2200.0f);
		const float CurrentLaneLookAhead = FMath::Max(200.0f, LookAheadDistance + RoleAdvance);
		const float CurrentTargetDistanceAlongLane = FMath::Clamp(
			CurrentLaneLocation.DistanceAlongLane + CurrentLaneLookAhead,
			0.0f,
			FMath::Max(0.0f, TrafficLaneData->Length - 1.0f));
		FZoneGraphLaneLocation CurrentTargetLocation = CurrentLaneLocation;
		if (!ZoneGraphSubsystem->CalculateLocationAlongLane(LaneHandle, CurrentTargetDistanceAlongLane, CurrentTargetLocation))
		{
			CurrentTargetLocation = CurrentLaneLocation;
		}

		const FVector CurrentLaneUp = CurrentTargetLocation.Up.GetSafeNormal().IsNearlyZero()
			? FVector::UpVector
			: CurrentTargetLocation.Up.GetSafeNormal();
		const FVector CurrentLaneTarget = CurrentTargetLocation.Position + CurrentLaneUp * 12.0f;
		FString CurrentPathBlockedReason;
		bool bCurrentDynamicBlocker = false;
		float CurrentDynamicBlockerPenalty = 0.0f;
		FString CurrentCautionReason = bSpawnSeed ? TEXT("SpawnLaneSeed") : TEXT("CurrentLane");
		if (IsPursuitPathBlocked(
			VehicleLocation,
			CurrentLaneTarget,
			FMath::Max(20.0f, Settings->PursuitLanePathProbeRadiusCm),
			FMath::Max(100.0f, Settings->PursuitLanePathProbeMaxDistanceCm),
			CurrentPathBlockedReason,
			&bCurrentDynamicBlocker))
		{
			if (!bCurrentDynamicBlocker)
			{
				return;
			}

			CurrentDynamicBlockerPenalty = DynamicBlockerPenalty;
			CurrentCautionReason = FString::Printf(TEXT("%sDynamicBlockerQueued:%s"), bSpawnSeed ? TEXT("SpawnLane") : TEXT("CurrentLane"), *CurrentPathBlockedReason);
		}

		const float CurrentScore =
			FMath::Sqrt(CurrentLaneDistanceSqr) +
			static_cast<float>(TrafficLaneData->NumVehiclesOnLane) * OccupancyPenalty +
			static_cast<float>(TrafficLaneData->NumReservedVehiclesOnLane) * ReservedPenalty +
			FMath::Max(0.0f, -DirectionDot) * WrongDirectionPenalty * 0.65f +
			FMath::Max(0.0f, 1200.0f - TrafficLaneData->SpaceAvailable) * 0.08f +
			CurrentDynamicBlockerPenalty -
			(bSpawnSeed ? 250.0f : 0.0f);
		if (CurrentScore < BestCurrentLaneScore)
		{
			BestCurrentLaneTarget = CurrentLaneTarget;
			BestCurrentLaneHandleString = LaneHandle.ToString();
			BestCurrentLaneReason = CurrentCautionReason;
			BestCurrentLaneTags = LaneTags.GetValue();
			BestCurrentLaneVehicles = TrafficLaneData->NumVehiclesOnLane;
			BestCurrentLaneReserved = TrafficLaneData->NumReservedVehiclesOnLane;
			BestCurrentLaneSpace = TrafficLaneData->SpaceAvailable;
			BestCurrentLaneDirectionDot = DirectionDot;
			BestCurrentLaneScore = CurrentScore;
		}
	};

	if (AgentComponent && AgentComponent->HasSpawnLaneGraphInfo())
	{
		const FPolicePursuitV2SpawnLaneGraphInfo SpawnLaneInfo = AgentComponent->GetSpawnLaneGraphInfo();
		const FZoneGraphLaneHandle SpawnLaneHandle(
			SpawnLaneInfo.LaneIndex,
			FZoneGraphDataHandle(
				static_cast<uint16>(FMath::Clamp(SpawnLaneInfo.ZoneGraphDataIndex, 0, 65535)),
				static_cast<uint16>(FMath::Clamp(SpawnLaneInfo.ZoneGraphDataGeneration, 0, 65535))));
		ConsiderCurrentLane(SpawnLaneHandle, true);
	}

	TArray<FZoneGraphLaneHandle> CurrentLaneHandles;
	const FBox CurrentLaneSearchBounds(
		VehicleLocation - FVector(CurrentLaneSearchRadius, CurrentLaneSearchRadius, LaneVerticalTolerance),
		VehicleLocation + FVector(CurrentLaneSearchRadius, CurrentLaneSearchRadius, LaneVerticalTolerance));
	if (ZoneGraphSubsystem->FindOverlappingLanes(CurrentLaneSearchBounds, MassTrafficSettings->TrafficLaneFilter, CurrentLaneHandles))
	{
		for (const FZoneGraphLaneHandle& CurrentLaneHandle : CurrentLaneHandles)
		{
			ConsiderCurrentLane(CurrentLaneHandle, false);
		}
	}

	if (BestCurrentLaneScore < TNumericLimits<float>::Max())
	{
		float CurrentLanePreference = 0.55f;
		switch (UnitRole)
		{
		case EPolicePursuitV2UnitRole::Follower:
			CurrentLanePreference = 0.72f;
			break;
		case EPolicePursuitV2UnitRole::Search:
			CurrentLanePreference = 0.78f;
			break;
		case EPolicePursuitV2UnitRole::Interceptor:
			CurrentLanePreference = Profile ? FMath::Clamp(0.34f + Profile->InterceptWeight * 0.20f, 0.30f, 0.58f) : 0.44f;
			break;
		case EPolicePursuitV2UnitRole::Pressure:
			CurrentLanePreference = Profile ? FMath::Clamp(0.28f + Profile->FlankWeight * 0.18f, 0.25f, 0.48f) : 0.34f;
			break;
		default:
			break;
		}
		if (BestCurrentLaneDirectionDot < 0.10f)
		{
			CurrentLanePreference *= 0.45f;
		}
		if (BestCurrentLaneDirectionDot < -0.20f && !bSearching)
		{
			CurrentLanePreference = 0.0f;
		}
		if (bSearching)
		{
			CurrentLanePreference = FMath::Max(CurrentLanePreference, 0.70f);
		}

		if (CurrentLanePreference > 0.05f)
		{
			LaneGuidanceTarget = FMath::Lerp(BestLaneTarget, BestCurrentLaneTarget, FMath::Clamp(CurrentLanePreference, 0.0f, 1.0f));
			LaneGuidanceHandleString = FString::Printf(TEXT("target=%s current=%s"), *BestLaneHandleString, *BestCurrentLaneHandleString);
			LaneGuidanceReason = FString::Printf(TEXT("%s|CurrentLaneGuided:%s pref=%.2f dir=%.2f"), *BestLaneCautionReason, *BestCurrentLaneReason, CurrentLanePreference, BestCurrentLaneDirectionDot);
			LaneGuidanceTags = BestCurrentLaneTags;
			LaneGuidanceVehicles = BestCurrentLaneVehicles;
			LaneGuidanceReserved = BestCurrentLaneReserved;
			LaneGuidanceSpace = BestCurrentLaneSpace;
			LaneGuidanceScore = FMath::Min(BestScore, BestCurrentLaneScore);
		}
		else
		{
			LaneGuidanceReason = FString::Printf(TEXT("%s|CurrentLaneRejected:%s pref=%.2f dir=%.2f"), *BestLaneCautionReason, *BestCurrentLaneReason, CurrentLanePreference, BestCurrentLaneDirectionDot);
		}
	}

	const float FullBiasDistance = FMath::Max(DirectChaseDistance + 1.0f, Settings->PursuitLaneFullBiasDistanceCm);
	const float BiasAlphaByDistance = FMath::Clamp(
		(DistanceToRawTarget - DirectChaseDistance) / FMath::Max(1.0f, FullBiasDistance - DirectChaseDistance),
		0.0f,
		1.0f);
	float LaneBias = FMath::Lerp(
		FMath::Clamp(Settings->PursuitLaneMediumBiasStrength, 0.0f, 1.0f),
		FMath::Clamp(Settings->PursuitLaneFarBiasStrength, 0.0f, 1.0f),
		BiasAlphaByDistance);

	if (WantedLevel > 0 && WantedLevel <= 3)
	{
		LaneBias = FMath::Min(1.0f, LaneBias + 0.10f);
	}
	else if (bHighWanted)
	{
		LaneBias = FMath::Max(0.35f, LaneBias - 0.12f);
	}
	if (bTargetIsPedestrian)
	{
		LaneBias = FMath::Max(LaneBias, FMath::Clamp(Settings->PursuitPedestrianMinLaneBiasStrength, 0.0f, 1.0f));
	}
	switch (WantedRule.Aggression)
	{
	case EPolicePursuitV2Aggression::Restrained:
		LaneBias = FMath::Min(1.0f, LaneBias + 0.12f);
		break;
	case EPolicePursuitV2Aggression::Standard:
		LaneBias = FMath::Min(1.0f, LaneBias + 0.04f);
		break;
	case EPolicePursuitV2Aggression::HardRealistic:
	default:
		LaneBias = FMath::Max(0.30f, LaneBias - 0.06f);
		break;
	}
	if (UnitRole == EPolicePursuitV2UnitRole::Follower || UnitRole == EPolicePursuitV2UnitRole::Search)
	{
		LaneBias = FMath::Min(1.0f, LaneBias + 0.07f);
	}
	else if (UnitRole == EPolicePursuitV2UnitRole::Pressure)
	{
		LaneBias = FMath::Max(0.30f, LaneBias - 0.08f);
	}

	OutLocation = FMath::Lerp(TacticalDesiredLocation, LaneGuidanceTarget, FMath::Clamp(LaneBias, 0.0f, 1.0f));
	EPolicePursuitV2SteeringMode Mode = LaneBias >= 0.75f
		? EPolicePursuitV2SteeringMode::LaneBiased
		: EPolicePursuitV2SteeringMode::Mixed;
	FString FinalPathBlockedReason;
	bool bFinalDynamicVehicleOrPawnBlocker = false;
	if (IsPursuitPathBlocked(
		VehicleLocation,
		OutLocation,
		FMath::Max(20.0f, Settings->PursuitLanePathProbeRadiusCm),
		FMath::Max(100.0f, Settings->PursuitLanePathProbeMaxDistanceCm),
		FinalPathBlockedReason,
		&bFinalDynamicVehicleOrPawnBlocker))
	{
		OutLocation = LaneGuidanceTarget;
		Mode = bFinalDynamicVehicleOrPawnBlocker
			? EPolicePursuitV2SteeringMode::LaneBiasedTrafficQueued
			: EPolicePursuitV2SteeringMode::LaneBiased;
		RejectionReason = bFinalDynamicVehicleOrPawnBlocker
			? FString::Printf(TEXT("MixedTargetDynamicBlockedPromotedLane:%s"), *FinalPathBlockedReason)
			: FString::Printf(TEXT("MixedTargetBlockedPromotedLane:%s"), *FinalPathBlockedReason);
	}
	else
	{
		RejectionReason = LaneGuidanceReason;
	}

	LogDecision(Mode, RejectionReason, LaneGuidanceHandleString, LaneGuidanceTags, LaneGuidanceVehicles, LaneGuidanceReserved, LaneGuidanceSpace, LaneGuidanceScore, LaneGuidanceTarget, OutLocation);
	return true;
}

bool UPolicePursuitDriverComponent::IsPursuitPathBlocked(
	const FVector& FromLocation,
	const FVector& ToLocation,
	const float ProbeRadius,
	const float MaxProbeDistance,
	FString& OutReason,
	bool* bOutDynamicVehicleOrPawnBlocker) const
{
	if (bOutDynamicVehicleOrPawnBlocker)
	{
		*bOutDynamicVehicleOrPawnBlocker = false;
	}

	if (!GetWorld() || !GetOwner())
	{
		OutReason = TEXT("NoWorldOrOwner");
		return false;
	}

	FVector ToTarget = ToLocation - FromLocation;
	ToTarget.Z = 0.0f;
	const float Distance = ToTarget.Size();
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		OutReason = TEXT("ZeroDistance");
		return false;
	}

	const FVector Direction = ToTarget / Distance;
	const float ProbeDistance = FMath::Min(Distance, FMath::Max(100.0f, MaxProbeDistance));
	const FVector Start = FromLocation + FVector(0.0f, 0.0f, 95.0f) + Direction * 120.0f;
	const FVector End = Start + Direction * ProbeDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceV2LanePursuitPathProbe), false, GetOwner());
	if (AActor* Target = TargetActor.Get())
	{
		QueryParams.AddIgnoredActor(Target);
	}
	if (const ACitySampleVehicleBase* OwnerVehicle = Cast<ACitySampleVehicleBase>(GetOwner()))
	{
		if (APawn* DriverOccupant = OwnerVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver))
		{
			QueryParams.AddIgnoredActor(DriverOccupant);
		}
	}

	TArray<FHitResult> Hits;
	if (!GetWorld()->SweepMultiByObjectType(
		Hits,
		Start,
		End,
		FQuat::Identity,
		PoliceV2MakePursuitBlockingObjectParams(),
		FCollisionShape::MakeSphere(FMath::Max(20.0f, ProbeRadius)),
		QueryParams))
	{
		OutReason = TEXT("Clear");
		return false;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const float GroundNormalThreshold = Settings ? FMath::Clamp(Settings->PoliceVehicleSupportGroundNormalThreshold, 0.1f, 1.0f) : 0.68f;
	bool bSawDynamicVehicleOrPawnBlocker = false;
	FString DynamicVehicleOrPawnReason = TEXT("None");
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!IsValid(HitActor) || HitActor == GetOwner())
		{
			continue;
		}

		const bool bVehicleOrPawn = HitActor->IsA<ACitySampleVehicleBase>() || HitActor->IsA<APawn>();
		const FString HitReason = FString::Printf(
			TEXT("actor=%s component=%s normal=%s"),
			*GetNameSafe(HitActor),
			*GetNameSafe(Hit.GetComponent()),
			*PoliceV2FormatVector(Hit.ImpactNormal.IsNearlyZero() ? Hit.Normal : Hit.ImpactNormal));

		if (bVehicleOrPawn)
		{
			if (!bSawDynamicVehicleOrPawnBlocker)
			{
				DynamicVehicleOrPawnReason = HitReason;
			}
			bSawDynamicVehicleOrPawnBlocker = true;
			continue;
		}

		if (!bVehicleOrPawn && UE::CitySample::PoliceV2::IsPoliceVehicleSupportSurfaceHit(Hit, FromLocation, GroundNormalThreshold))
		{
			continue;
		}

		OutReason = HitReason;
		return true;
	}

	if (bSawDynamicVehicleOrPawnBlocker)
	{
		if (bOutDynamicVehicleOrPawnBlocker)
		{
			*bOutDynamicVehicleOrPawnBlocker = true;
		}
		OutReason = DynamicVehicleOrPawnReason;
		return true;
	}

	OutReason = TEXT("OnlySupportHits");
	return false;
}

bool UPolicePursuitDriverComponent::HasLineOfSightToTarget(AActor* Target) const
{
	if (!IsValid(Target) || !GetOwner() || !GetWorld())
	{
		return false;
	}

	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	const FVector Start = GetOwner()->GetActorLocation() + FVector(0.0f, 0.0f, Profile->TargetSightProbeHeight);
	const FVector End = Target->GetActorLocation() + FVector(0.0f, 0.0f, Profile->TargetSightProbeHeight);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceV2TargetSight), false, GetOwner());
	QueryParams.AddIgnoredActor(Target);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);
	return !bHit;
}

void UPolicePursuitDriverComponent::ReportCrimePressure(
	AActor* Target,
	const bool bHasLineOfSight,
	const bool bSearching,
	const float CurrentTimeSeconds)
{
	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor) || !IsPoliceV2PlayerControlledTarget(Target, this))
	{
		return;
	}

	if (CurrentTimeSeconds < NextCrimePressureReportTimeSeconds)
	{
		return;
	}
	NextCrimePressureReportTimeSeconds = CurrentTimeSeconds + PoliceV2CrimePressureReportIntervalSeconds;

	UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr;
	if (!CrimeSubsystem)
	{
		return;
	}

	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	const float DistanceToTarget = FVector::Dist2D(OwnerActor->GetActorLocation(), Target->GetActorLocation());
	const float CloseContactDistance = Profile
		? FMath::Max(1200.0f, Profile->DesiredFollowDistance * 1.5f)
		: 1800.0f;
	if (bHasLineOfSight || DistanceToTarget <= CloseContactDistance)
	{
		AppendTelemetryLog(
			TEXT("police_v2_crime_pressure.log"),
			FString::Printf(
				TEXT("CRIME_PRESSURE time=%.3f source=Driver type=Engagement vehicle=%s target=%s los=%d searching=%d distance=%.1f closeContact=%.1f reason=%s"),
				CurrentTimeSeconds,
				*GetNameSafe(OwnerActor),
				*GetNameSafe(Target),
				bHasLineOfSight ? 1 : 0,
				bSearching ? 1 : 0,
				DistanceToTarget,
				CloseContactDistance,
				bHasLineOfSight ? TEXT("VehicleLineOfSight") : TEXT("VehicleClosePursuit")));
		CrimeSubsystem->ReportPoliceEngagement(
			OwnerActor,
			Target,
			OwnerActor->GetActorLocation(),
			bHasLineOfSight ? FName(TEXT("VehicleLineOfSight")) : FName(TEXT("VehicleClosePursuit")));
		return;
	}

	AppendTelemetryLog(
		TEXT("police_v2_crime_pressure.log"),
		FString::Printf(
			TEXT("CRIME_PRESSURE time=%.3f source=Driver type=ResponsePending vehicle=%s target=%s los=%d searching=%d distance=%.1f closeContact=%.1f reason=%s"),
			CurrentTimeSeconds,
			*GetNameSafe(OwnerActor),
			*GetNameSafe(Target),
			bHasLineOfSight ? 1 : 0,
			bSearching ? 1 : 0,
			DistanceToTarget,
			CloseContactDistance,
			bSearching ? TEXT("VehicleSearch") : TEXT("VehiclePursuitPending")));
	CrimeSubsystem->ReportPoliceResponsePending(
		OwnerActor,
		Target,
		LastKnownTargetLocation,
		bSearching ? FName(TEXT("VehicleSearch")) : FName(TEXT("VehiclePursuitPending")));
}

bool UPolicePursuitDriverComponent::IsVehicleReadyForPursuit(const ACitySampleVehicleBase& Vehicle, FString* OutReason) const
{
	const USkeletalMeshComponent* MeshComponent = Vehicle.GetMesh();
	const FVector MeshExtent = MeshComponent ? MeshComponent->Bounds.BoxExtent : FVector::ZeroVector;
	if (!MeshComponent || MeshExtent.IsNearlyZero(1.0f))
	{
		if (OutReason)
		{
			*OutReason = FString::Printf(TEXT("meshBounds=%s"), *PoliceV2FormatVector(MeshExtent));
		}
		return false;
	}

	const UChaosWheeledVehicleMovementComponent* MovementComponent = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle.GetVehicleMovementComponent());
	if (!MovementComponent || MovementComponent->GetNumWheels() <= 0)
	{
		if (OutReason)
		{
			*OutReason = TEXT("missingWheelMovement");
		}
		return false;
	}

	int32 ValidWheelCount = 0;
	int32 ContactWheelCount = 0;
	for (int32 WheelIndex = 0; WheelIndex < MovementComponent->GetNumWheels(); ++WheelIndex)
	{
		const FWheelStatus& WheelStatus = MovementComponent->GetWheelState(WheelIndex);
		if (WheelStatus.bIsValid)
		{
			++ValidWheelCount;
		}
		if (WheelStatus.bInContact)
		{
			++ContactWheelCount;
		}
	}

	const bool bReady = ValidWheelCount == MovementComponent->GetNumWheels() && ContactWheelCount >= FMath::Min(4, MovementComponent->GetNumWheels());
	if (OutReason)
	{
		*OutReason = FString::Printf(
			TEXT("meshBounds=%s wheelsValid=%d/%d wheelsContact=%d/%d"),
			*PoliceV2FormatVector(MeshExtent),
			ValidWheelCount,
			MovementComponent->GetNumWheels(),
			ContactWheelCount,
			MovementComponent->GetNumWheels());
	}
	return bReady;
}

int32 UPolicePursuitDriverComponent::ResolveCurrentWantedLevel() const
{
	UWorld* World = GetWorld();
	if (UCrimeSubsystem* CrimeSubsystem = World ? World->GetSubsystem<UCrimeSubsystem>() : nullptr)
	{
		return FMath::Clamp(CrimeSubsystem->GetWantedLevel(), 0, 5);
	}

	if (const UPoliceSquadBlackboardSubsystem* Blackboard = World ? World->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr)
	{
		return FMath::Clamp(Blackboard->GetTargetMemory().WantedLevel, 0, 5);
	}

	return 0;
}

bool UPolicePursuitDriverComponent::ShouldUseLowWantedContainment(const int32 WantedLevel) const
{
	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	const int32 MaxContainmentWantedLevel = Profile
		? FMath::Clamp(Profile->LowWantedContainmentMaxWantedLevel, 1, 5)
		: 3;
	return WantedLevel > 0 && WantedLevel <= MaxContainmentWantedLevel;
}

bool UPolicePursuitDriverComponent::ShouldRequestPoliceDismount(
	const ACitySampleVehicleBase& Vehicle,
	const float Distance,
	const float Speed,
	const int32 WantedLevel,
	const bool bSearching) const
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnablePoliceDismounts || bSearching || WantedLevel <= 0)
	{
		return false;
	}

	const UPoliceWantedResponseProfile* WantedProfile = Settings->ResolveWantedResponseProfile();
	const FPoliceWantedLevelResponseRule Rule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(WantedLevel)
		: FPoliceWantedLevelResponseRule();
	if (!Rule.bAllowDismount && WantedLevel < 2)
	{
		return false;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (CurrentTimeSeconds < NextDismountAttemptTimeSeconds)
	{
		return false;
	}

	const float MinDismountAgeSeconds = FMath::Max(0.0f, Settings->PoliceDismountMinPursuitAgeSeconds);
	if (PursuitStartTimeSeconds > -999.0f &&
		CurrentTimeSeconds - PursuitStartTimeSeconds < MinDismountAgeSeconds)
	{
		return false;
	}

	const float TriggerDistance = FMath::Max(250.0f, Settings->PoliceDismountTriggerDistanceCm);
	const float MaxExitSpeed = FMath::Max(0.0f, Settings->PoliceDismountMaxForwardSpeedCmPerSec);
	return Distance <= TriggerDistance &&
		Speed <= MaxExitSpeed &&
		Vehicle.GetOccupantInSeat(ECitySampleVehicleSeat::Driver) != nullptr;
}

void UPolicePursuitDriverComponent::ApplyPursuitInput(
	const float DeltaTime,
	const FVector& DesiredLocation,
	const bool bSearching)
{
	ACitySampleVehicleBase* Vehicle = GetOwnerVehicle();
	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	if (!Vehicle || !Profile)
	{
		return;
	}

	const FVector OwnerLocation = Vehicle->GetActorLocation();
	FVector ToTarget = DesiredLocation - OwnerLocation;
	ToTarget.Z = 0.0f;
	const float Distance = ToTarget.Size();
	const FVector DesiredDirection = Distance > KINDA_SMALL_NUMBER ? ToTarget / Distance : Vehicle->GetActorForwardVector();
	const FVector LocalDirection = Vehicle->GetActorTransform().InverseTransformVectorNoScale(DesiredDirection);

	float Steering = FMath::Clamp(LocalDirection.Y * Profile->SteeringSensitivity, -1.0f, 1.0f);
	float Brake = 0.0f;
	const float ForwardSpeed = Vehicle->GetForwardSpeed();
	const float Speed = FMath::Abs(ForwardSpeed);
	const int32 WantedLevel = ResolveCurrentWantedLevel();
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const UPoliceWantedResponseProfile* WantedProfile = Settings ? Settings->ResolveWantedResponseProfile() : nullptr;
	const FPoliceWantedLevelResponseRule WantedRule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(WantedLevel)
		: FPoliceWantedLevelResponseRule();
	const UPoliceVehicleAgentComponent* AgentComponent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>();
	const EPolicePursuitV2UnitRole UnitRole = AgentComponent ? AgentComponent->GetUnitRole() : EPolicePursuitV2UnitRole::Follower;
	const bool bLowWantedContainment = ShouldUseLowWantedContainment(WantedLevel);
	float TargetSpeed = bSearching ? Profile->MaxSearchSpeed : Profile->MaxChaseSpeed;
	const bool bCanBrakeWithoutReverse = ForwardSpeed > 220.0f;
	bool bHandBrake = false;

	float AggressionSpeedScale = 1.0f;
	float AggressionSteeringScale = 1.0f;
	switch (WantedRule.Aggression)
	{
	case EPolicePursuitV2Aggression::Restrained:
		AggressionSpeedScale = 0.88f;
		AggressionSteeringScale = 0.90f;
		break;
	case EPolicePursuitV2Aggression::Standard:
		AggressionSpeedScale = 0.98f;
		AggressionSteeringScale = 1.0f;
		break;
	case EPolicePursuitV2Aggression::HardRealistic:
	default:
		AggressionSpeedScale = 1.07f;
		AggressionSteeringScale = 1.08f;
		break;
	}

	switch (UnitRole)
	{
	case EPolicePursuitV2UnitRole::Pressure:
		AggressionSpeedScale *= 1.08f;
		AggressionSteeringScale *= 1.04f;
		break;
	case EPolicePursuitV2UnitRole::Interceptor:
		AggressionSpeedScale *= 1.04f;
		break;
	case EPolicePursuitV2UnitRole::Search:
		AggressionSpeedScale *= bSearching ? 0.92f : 0.98f;
		AggressionSteeringScale *= 0.95f;
		break;
	case EPolicePursuitV2UnitRole::Follower:
	default:
		break;
	}
	TargetSpeed *= AggressionSpeedScale;
	Steering = FMath::Clamp(Steering * AggressionSteeringScale, -1.0f, 1.0f);

	float ContainmentStopDistance = Profile->DesiredFollowDistance;
	float ContainmentSlowDistance = Profile->CloseBrakeDistance;
	if (bLowWantedContainment)
	{
		ContainmentStopDistance = FMath::Max(Profile->DesiredFollowDistance, Profile->LowWantedContainmentStopDistance);
		ContainmentSlowDistance = FMath::Max(ContainmentStopDistance + 500.0f, Profile->LowWantedContainmentSlowDistance);
		const float ContainmentMaxSpeed = FMath::Min(TargetSpeed, FMath::Max(500.0f, Profile->LowWantedContainmentMaxSpeed));

		if (Distance <= ContainmentStopDistance)
		{
			TargetSpeed = 0.0f;
			Brake = bCanBrakeWithoutReverse ? Profile->BrakeResponse : 0.0f;
			bHandBrake = Speed < 260.0f;
			if (Speed < 220.0f)
			{
				Steering = 0.0f;
			}
		}
		else if (Distance < ContainmentSlowDistance)
		{
			const float SlowAlpha = FMath::Clamp(
				(Distance - ContainmentStopDistance) / FMath::Max(1.0f, ContainmentSlowDistance - ContainmentStopDistance),
				0.0f,
				1.0f);
			TargetSpeed = FMath::Lerp(
				FMath::Max(0.0f, Profile->LowWantedContainmentCrawlSpeed),
				ContainmentMaxSpeed,
				SlowAlpha);
		}
		else
		{
			TargetSpeed = ContainmentMaxSpeed;
		}
	}

	const float CloseBrakeDistance = bLowWantedContainment ? ContainmentStopDistance : Profile->CloseBrakeDistance;
	if (Brake <= KINDA_SMALL_NUMBER && Distance < CloseBrakeDistance && bCanBrakeWithoutReverse)
	{
		Brake = Profile->BrakeResponse;
	}
	else if (ForwardSpeed > TargetSpeed)
	{
		Brake = FMath::Max(Brake, 0.35f);
	}

	Steering = FMath::Clamp(
		Steering + ComputeObstacleAvoidanceSteering(Vehicle->GetActorForwardVector(), Vehicle->GetActorRightVector(), Brake),
		-1.0f,
		1.0f);

	if (!bCanBrakeWithoutReverse)
	{
		Brake = bLowWantedContainment && Distance <= ContainmentStopDistance ? Brake : 0.0f;
	}

	float Throttle = Brake > 0.4f ? 0.0f : Profile->ThrottleResponse;
	if (bLowWantedContainment)
	{
		if (Distance <= ContainmentStopDistance || ForwardSpeed > TargetSpeed + 160.0f)
		{
			Throttle = 0.0f;
		}
		else if (TargetSpeed > KINDA_SMALL_NUMBER)
		{
			const float SpeedDeficitRatio = FMath::Clamp((TargetSpeed - ForwardSpeed) / TargetSpeed, 0.0f, 1.0f);
			Throttle = Profile->ThrottleResponse * FMath::Clamp(SpeedDeficitRatio, 0.25f, 1.0f);
		}
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	if (Speed < Profile->StuckSpeedThreshold && Throttle > 0.2f && Distance > (bLowWantedContainment ? ContainmentStopDistance : Profile->DesiredFollowDistance))
	{
		StuckAccumulatedSeconds += DeltaTime;
		if (StuckAccumulatedSeconds >= Profile->StuckTimeToReverse)
		{
			ReverseRecoveryUntilTimeSeconds = CurrentTimeSeconds + Profile->ReverseRecoverySeconds;
			AppendTelemetryLog(
				TEXT("police_v2_pursuit_stuck.log"),
				FString::Printf(
					TEXT("STUCK_RECOVERY_BEGIN time=%.3f vehicle=%s target=%s speed=%.1f distance=%.1f stuckSeconds=%.2f reverseUntil=%.3f allowReverse=%d throttleBefore=%.2f brakeBefore=%.2f steerBefore=%.2f"),
					CurrentTimeSeconds,
					*GetNameSafe(Vehicle),
					*GetNameSafe(TargetActor.Get()),
					Speed,
					Distance,
					StuckAccumulatedSeconds,
					ReverseRecoveryUntilTimeSeconds,
					Profile->bAllowReverseRecovery ? 1 : 0,
					Throttle,
					Brake,
					Steering));
			StuckAccumulatedSeconds = 0.0f;
		}
	}
	else
	{
		StuckAccumulatedSeconds = 0.0f;
	}

	if (CurrentTimeSeconds < ReverseRecoveryUntilTimeSeconds)
	{
		Throttle = Profile->bAllowReverseRecovery ? 0.0f : FMath::Clamp(Profile->ThrottleResponse * 0.45f, 0.18f, 0.45f);
		Brake = Profile->bAllowReverseRecovery ? 1.0f : 0.0f;
		bHandBrake = false;
		Steering = -FMath::Sign(Steering == 0.0f ? LocalDirection.Y : Steering);
	}

	if (ShouldRequestPoliceDismount(*Vehicle, Distance, Speed, WantedLevel, bSearching))
	{
		const float DismountRetrySeconds = Settings
			? FMath::Max(FMath::Max(0.05f, Settings->PoliceDismountRetryIntervalSeconds), FMath::Max(0.0f, WantedRule.MinDismountIntervalSeconds))
			: 1.0f;
		NextDismountAttemptTimeSeconds = CurrentTimeSeconds + DismountRetrySeconds;
		if (UPoliceVehicleAgentComponent* Agent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>())
		{
			if (Agent->RequestPoliceDismount(TargetActor.Get(), TEXT("ClosePursuit")))
			{
				StopPursuit();
				return;
			}
		}
	}

	ApplyVehicleInputs(*Vehicle, Throttle, Brake, bHandBrake, Steering, true);
	LogVehicleTelemetry(*Vehicle, DesiredLocation, bSearching, Throttle, Brake, bHandBrake, Steering, Distance, TargetSpeed, bCanBrakeWithoutReverse, WantedLevel, bLowWantedContainment);

	if (UPoliceVehicleAgentComponent* Agent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>())
	{
		Agent->SetPoliceVehicleState(bSearching ? EPolicePursuitV2VehicleState::Searching : EPolicePursuitV2VehicleState::Pursuing);
	}
}

float UPolicePursuitDriverComponent::ComputeObstacleAvoidanceSteering(
	const FVector& Forward,
	const FVector& Right,
	float& InOutBrake) const
{
	const UPoliceVehicleBehaviorProfile* Profile = GetBehaviorProfile();
	if (!Profile || !GetOwner() || !GetWorld())
	{
		return 0.0f;
	}

	const FVector Start = GetOwner()->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f) + Forward * 180.0f;
	const FVector End = Start + Forward * FMath::Max(100.0f, Profile->ObstacleLookAheadDistance);

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceV2ObstacleAvoidance), false, GetOwner());
	if (AActor* Target = TargetActor.Get())
	{
		QueryParams.AddIgnoredActor(Target);
	}
	if (const ACitySampleVehicleBase* OwnerVehicle = Cast<ACitySampleVehicleBase>(GetOwner()))
	{
		if (APawn* DriverOccupant = OwnerVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver))
		{
			QueryParams.AddIgnoredActor(DriverOccupant);
		}
	}

	TArray<FHitResult> Hits;
	if (!GetWorld()->SweepMultiByObjectType(
		Hits,
		Start,
		End,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(FMath::Max(20.0f, Profile->ObstacleSweepRadius)),
		QueryParams))
	{
		return 0.0f;
	}

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!IsValid(HitActor) || HitActor == GetOwner())
		{
			continue;
		}

		const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
		const float GroundNormalThreshold = Settings ? FMath::Clamp(Settings->PoliceVehicleSupportGroundNormalThreshold, 0.1f, 1.0f) : 0.68f;
		if (Hit.ImpactNormal.Z >= GroundNormalThreshold && !HitActor->IsA<APawn>() && !HitActor->IsA<ACitySampleVehicleBase>())
		{
			continue;
		}

		const FVector ToHit = Hit.ImpactPoint - GetOwner()->GetActorLocation();
		const float Side = FVector::DotProduct(ToHit, Right);
		InOutBrake = FMath::Max(InOutBrake, 0.45f);
		return Side >= 0.0f ? -Profile->ObstacleAvoidanceSteering : Profile->ObstacleAvoidanceSteering;
	}

	return 0.0f;
}

void UPolicePursuitDriverComponent::ApplyVehicleInputs(
	ACitySampleVehicleBase& Vehicle,
	const float Throttle,
	const float Brake,
	const bool bHandBrake,
	const float Steering,
	const bool bSetSteering) const
{
	Vehicle.ApplyPolicePursuitVehicleInputs(
		FMath::Clamp(Throttle, 0.0f, 1.0f),
		FMath::Clamp(Brake, 0.0f, 1.0f),
		bHandBrake,
		FMath::Clamp(Steering, -1.0f, 1.0f),
		bSetSteering);
}

void UPolicePursuitDriverComponent::LogVehicleTelemetry(
	const ACitySampleVehicleBase& Vehicle,
	const FVector& DesiredLocation,
	const bool bSearching,
	const float Throttle,
	const float Brake,
	const bool bHandBrake,
	const float Steering,
	const float Distance,
	const float TargetSpeed,
	const bool bCanBrakeWithoutReverse,
	const int32 WantedLevel,
	const bool bLowWantedContainment)
{
	const bool bRuntimeValidationLogEnabled = PoliceRuntimeValidationLogging::IsEnabled();
	if (!PoliceV2ShouldWriteContinuousFileLogs() && !bRuntimeValidationLogEnabled)
	{
		return;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (!bRuntimeValidationLogEnabled &&
		(!Settings || !Settings->bEnableVehicleTelemetryFileLog || Settings->DebugVerbosity == EPolicePursuitV2DebugVerbosity::Off))
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	if (CurrentTimeSeconds < NextTelemetryLogTimeSeconds)
	{
		return;
	}
	NextTelemetryLogTimeSeconds = CurrentTimeSeconds + FMath::Max(0.02f, Settings->VehicleTelemetryIntervalSeconds);

	const AActor* Target = TargetActor.Get();
	const FCitySampleDrivingState& DrivingState = Vehicle.GetDrivingState();
	FString MassBlob = TEXT("massEntity=none massTags=none");
	if (UMassActorSubsystem* MassActorSubsystem = UWorld::GetSubsystem<UMassActorSubsystem>(World))
	{
		const FMassEntityHandle EntityHandle = MassActorSubsystem->GetEntityHandleFromActor(&Vehicle);
		if (EntityHandle.IsValid())
		{
			MassBlob = FString::Printf(TEXT("massEntity=%d:%d massTags=invalid"), EntityHandle.Index, EntityHandle.SerialNumber);
			if (UMassEntitySubsystem* MassEntitySubsystem = UWorld::GetSubsystem<UMassEntitySubsystem>(World))
			{
				FMassEntityManager& EntityManager = MassEntitySubsystem->GetMutableEntityManager();
				if (EntityManager.IsEntityValid(EntityHandle))
				{
					const FMassEntityView EntityView(EntityManager, EntityHandle);
					MassBlob = FString::Printf(
						TEXT("massEntity=%d:%d massTags=traffic:%d,parked:%d,disturbed:%d,player:%d,recyclable:%d"),
						EntityHandle.Index,
						EntityHandle.SerialNumber,
						EntityView.HasTag<FMassTrafficVehicleTag>() ? 1 : 0,
						EntityView.HasTag<FMassTrafficParkedVehicleTag>() ? 1 : 0,
						EntityView.HasTag<FMassTrafficDisturbedVehicleTag>() ? 1 : 0,
						EntityView.HasTag<FMassTrafficPlayerVehicleTag>() ? 1 : 0,
						EntityView.HasTag<FMassTrafficRecyclableVehicleTag>() ? 1 : 0);
				}
			}
		}
	}

	FString WheelBlob = TEXT("wheels=disabled");
	if (Settings->bLogWheelTelemetry)
	{
		WheelBlob = TEXT("wheels=none");
		if (const UChaosWheeledVehicleMovementComponent* MoveComp = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle.GetVehicleMovementComponent()))
		{
			WheelBlob = FString::Printf(
				TEXT("wheels=count:%d setup:%d reverseAsBrake:%d throttleAsBrake:%d"),
				MoveComp->GetNumWheels(),
				MoveComp->WheelSetups.Num(),
				PoliceV2ReadBoolProperty(MoveComp, TEXT("bReverseAsBrake"), false) ? 1 : 0,
				PoliceV2ReadBoolProperty(MoveComp, TEXT("bThrottleAsBrake"), false) ? 1 : 0);

			for (int32 WheelIndex = 0; WheelIndex < MoveComp->GetNumWheels(); ++WheelIndex)
			{
				const FWheelStatus& WheelStatus = MoveComp->GetWheelState(WheelIndex);
				const FChaosWheelSetup* WheelSetup = MoveComp->WheelSetups.IsValidIndex(WheelIndex) ? &MoveComp->WheelSetups[WheelIndex] : nullptr;
				WheelBlob += FString::Printf(
					TEXT(" w%d{valid:%d contact:%d bone:%s class:%s slip:%.2f slipMag:%.2f skid:%d skidMag:%.2f susp:%.2f spring:%.1f drive:%.1f brake:%.1f contactPt:%s hit:%s}"),
					WheelIndex,
					WheelStatus.bIsValid ? 1 : 0,
					WheelStatus.bInContact ? 1 : 0,
					WheelSetup ? *WheelSetup->BoneName.ToString() : TEXT("none"),
					WheelSetup && WheelSetup->WheelClass ? *GetNameSafe(WheelSetup->WheelClass.Get()) : TEXT("none"),
					WheelStatus.SlipAngle,
					WheelStatus.SlipMagnitude,
					WheelStatus.bIsSkidding ? 1 : 0,
					WheelStatus.SkidMagnitude,
					WheelStatus.NormalizedSuspensionLength,
					WheelStatus.SpringForce,
					WheelStatus.DriveTorque,
					WheelStatus.BrakeTorque,
					*PoliceV2FormatVector(WheelStatus.ContactPoint),
					*PoliceV2FormatVector(WheelStatus.HitLocation));
			}
		}
	}

	const USkeletalMeshComponent* Mesh = Vehicle.GetMesh();
	const FString MeshBlob = FString::Printf(
		TEXT("mesh=%s meshVisible=%d meshHiddenGame=%d meshCollision=%d meshSim=%d meshBoundsOrigin=%s meshBoundsExtent=%s"),
		*GetNameSafe(Mesh),
		Mesh && Mesh->IsVisible() ? 1 : 0,
		Mesh && Mesh->bHiddenInGame ? 1 : 0,
		Mesh ? static_cast<int32>(Mesh->GetCollisionEnabled()) : -1,
		Mesh && Mesh->IsSimulatingPhysics() ? 1 : 0,
		Mesh ? *PoliceV2FormatVector(Mesh->Bounds.Origin) : TEXT("(0,0,0)"),
		Mesh ? *PoliceV2FormatVector(Mesh->Bounds.BoxExtent) : TEXT("(0,0,0)"));

	const FString FullLine = FString::Printf(
		TEXT("TICK time=%.3f vehicle=%s state=active:%d searching:%d wanted=%d contain=%d loc=%s rot=%s vel=%s measuredVel=%s forward=%s right=%s up=%s forwardSpeed=%.1f throttle=%.2f brake=%.2f handbrake=%d steer=%.2f drivingState={thr:%.2f,brake:%.2f,steer:%.2f,hand:%d,rpm:%.1f,gear:%d,auto:%d} target=%s targetLoc=%s targetVel=%s desiredLoc=%s lastKnownLoc=%s lastKnownVel=%s dist2d=%.1f targetSpeed=%.1f stuck=%.2f reverseUntil=%.2f canBrakeNoReverse=%d actorCollision=%d %s %s %s"),
		CurrentTimeSeconds,
		*GetNameSafe(&Vehicle),
		bPursuitActive ? 1 : 0,
		bSearching ? 1 : 0,
		WantedLevel,
		bLowWantedContainment ? 1 : 0,
		*PoliceV2FormatVector(Vehicle.GetActorLocation()),
		*PoliceV2FormatRotator(Vehicle.GetActorRotation()),
		*PoliceV2FormatVector(Vehicle.GetVelocity()),
		*PoliceV2FormatVector(Vehicle.GetMeasuredVelocity()),
		*PoliceV2FormatVector(Vehicle.GetActorForwardVector()),
		*PoliceV2FormatVector(Vehicle.GetActorRightVector()),
		*PoliceV2FormatVector(Vehicle.GetActorUpVector()),
		Vehicle.GetForwardSpeed(),
		Throttle,
		Brake,
		bHandBrake ? 1 : 0,
		Steering,
		DrivingState.Throttle,
		DrivingState.Brake,
		DrivingState.Steering,
		DrivingState.bHandbrakeOn ? 1 : 0,
		DrivingState.RPM,
		DrivingState.Gear,
		DrivingState.bAutomatic ? 1 : 0,
		*GetNameSafe(Target),
		Target ? *PoliceV2FormatVector(Target->GetActorLocation()) : TEXT("(0,0,0)"),
		Target ? *PoliceV2FormatVector(Target->GetVelocity()) : TEXT("(0,0,0)"),
		*PoliceV2FormatVector(DesiredLocation),
		*PoliceV2FormatVector(LastKnownTargetLocation),
		*PoliceV2FormatVector(LastKnownTargetVelocity),
		Distance,
		TargetSpeed,
		StuckAccumulatedSeconds,
		ReverseRecoveryUntilTimeSeconds,
		bCanBrakeWithoutReverse ? 1 : 0,
		Vehicle.GetActorEnableCollision() ? 1 : 0,
		*MassBlob,
		*MeshBlob,
		*WheelBlob);

	AppendTelemetryLog(TEXT("police_v2_vehicle_telemetry.log"), FullLine);
	LogVehicleComponentTelemetry(Vehicle);
}

void UPolicePursuitDriverComponent::LogVehicleComponentTelemetry(const ACitySampleVehicleBase& Vehicle) const
{
	const bool bRuntimeValidationLogEnabled = PoliceRuntimeValidationLogging::IsEnabled();
	if (!PoliceV2ShouldWriteContinuousFileLogs() && !bRuntimeValidationLogEnabled)
	{
		return;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	UWorld* World = GetWorld();
	if (!World || !Settings || !Settings->bLogComponentTelemetry)
	{
		return;
	}
	if (!bRuntimeValidationLogEnabled &&
		(!Settings->bEnableVehicleTelemetryFileLog || Settings->DebugVerbosity == EPolicePursuitV2DebugVerbosity::Off))
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	if (CurrentTimeSeconds < NextComponentTelemetryLogTimeSeconds)
	{
		return;
	}

	const_cast<UPolicePursuitDriverComponent*>(this)->NextComponentTelemetryLogTimeSeconds =
		CurrentTimeSeconds + FMath::Max(0.05f, Settings->ComponentTelemetryIntervalSeconds);

	TArray<UActorComponent*> Components;
	Vehicle.GetComponents(Components);
	for (const UActorComponent* Component : Components)
	{
		const USceneComponent* SceneComponent = Cast<USceneComponent>(Component);
		const UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(Component);
		const UMeshComponent* MeshComponent = Cast<UMeshComponent>(Component);
		const USkeletalMeshComponent* SkeletalMeshComponent = Cast<USkeletalMeshComponent>(Component);
		const USceneComponent* AttachParent = SceneComponent ? SceneComponent->GetAttachParent() : nullptr;
		const FString Line = FString::Printf(
			TEXT("COMP time=%.3f vehicle=%s component=%s class=%s active=%d tags=%s parent=%s socket=%s absLoc=%d absRot=%d absScale=%d relLoc=%s worldLoc=%s visible=%d hiddenGame=%d collision=%d sim=%d mesh=%s boundsOrigin=%s boundsExtent=%s"),
			CurrentTimeSeconds,
			*GetNameSafe(&Vehicle),
			*GetNameSafe(Component),
			*GetNameSafe(Component ? Component->GetClass() : nullptr),
			Component && Component->IsActive() ? 1 : 0,
			Component ? *PoliceV2FormatNameArray(Component->ComponentTags) : TEXT("none"),
			*GetNameSafe(AttachParent),
			SceneComponent ? *SceneComponent->GetAttachSocketName().ToString() : TEXT("None"),
			SceneComponent && SceneComponent->IsUsingAbsoluteLocation() ? 1 : 0,
			SceneComponent && SceneComponent->IsUsingAbsoluteRotation() ? 1 : 0,
			SceneComponent && SceneComponent->IsUsingAbsoluteScale() ? 1 : 0,
			SceneComponent ? *PoliceV2FormatVector(SceneComponent->GetRelativeLocation()) : TEXT("(0,0,0)"),
			SceneComponent ? *PoliceV2FormatVector(SceneComponent->GetComponentLocation()) : TEXT("(0,0,0)"),
			SceneComponent && SceneComponent->IsVisible() ? 1 : 0,
			SceneComponent && SceneComponent->bHiddenInGame ? 1 : 0,
			PrimitiveComponent ? static_cast<int32>(PrimitiveComponent->GetCollisionEnabled()) : -1,
			PrimitiveComponent && PrimitiveComponent->IsSimulatingPhysics() ? 1 : 0,
			SkeletalMeshComponent ? *GetNameSafe(SkeletalMeshComponent->GetSkeletalMeshAsset()) : (MeshComponent ? *GetNameSafe(MeshComponent) : TEXT("none")),
			PrimitiveComponent ? *PoliceV2FormatVector(PrimitiveComponent->Bounds.Origin) : TEXT("(0,0,0)"),
			PrimitiveComponent ? *PoliceV2FormatVector(PrimitiveComponent->Bounds.BoxExtent) : TEXT("(0,0,0)"));
		AppendTelemetryLog(TEXT("police_v2_vehicle_components.log"), Line);
	}
}

void UPolicePursuitDriverComponent::AppendTelemetryLog(const FString& FileName, const FString& Line) const
{
	if (!PoliceV2ShouldWriteContinuousFileLogs() && !PoliceRuntimeValidationLogging::IsEnabled())
	{
		return;
	}

	const FString RelativePath = FString(TEXT("V2/")) + FileName;
	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(*RelativePath, Line);
}

void UPolicePursuitDriverComponent::AppendLanePursuitLog(const FString& Line) const
{
	const bool bRuntimeValidationLogEnabled = PoliceRuntimeValidationLogging::IsEnabled();
	if (!PoliceV2ShouldWriteContinuousFileLogs() && !bRuntimeValidationLogEnabled)
	{
		return;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!bRuntimeValidationLogEnabled && Settings && !Settings->bEnableLanePursuitFileLog)
	{
		return;
	}

	const FString FullLine = FString::Printf(TEXT("[%s] %s"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")), *Line);
	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("PoliceLanePursuitDebug.log"), FullLine);
}

ACitySampleVehicleBase* UPolicePursuitDriverComponent::GetOwnerVehicle() const
{
	return Cast<ACitySampleVehicleBase>(GetOwner());
}
