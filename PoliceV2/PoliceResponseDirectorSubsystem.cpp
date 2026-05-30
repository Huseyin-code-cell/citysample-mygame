#include "MyGame/PoliceV2/PoliceResponseDirectorSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Containers/StringConv.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "MassActorPoolableInterface.h"
#include "MassActorSubsystem.h"
#include "MassEntitySubsystem.h"
#include "MassEntityView.h"
#include "MassZoneGraphNavigationFragments.h"
#include "MassTrafficFragments.h"
#include "MassTrafficSettings.h"
#include "MassTrafficSubsystem.h"
#include "MassTrafficTypes.h"
#include "MassTrafficVehicleControlInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "Misc/Paths.h"
#include "Game/CitySamplePlayerController.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/PoliceV2/PolicePursuitDriverComponent.h"
#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "MyGame/PoliceV2/PoliceSquadBlackboardSubsystem.h"
#include "MyGame/PoliceV2/PoliceTrafficCrowdInfluenceSubsystem.h"
#include "MyGame/PoliceV2/PoliceTrafficCrowdProfile.h"
#include "MyGame/PoliceV2/PoliceVehicleAgentComponent.h"
#include "MyGame/PoliceV2/PoliceVehicleBehaviorProfile.h"
#include "MyGame/PoliceV2/PoliceVehiclePoolProfile.h"
#include "MyGame/PoliceV2/PoliceVehiclePoolSubsystem.h"
#include "MyGame/PoliceV2/PoliceVehicleSpatialValidation.h"
#include "MyGame/PoliceV2/PoliceWantedResponseProfile.h"
#include "TimerManager.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "ZoneGraphSubsystem.h"
#include "ZoneGraphTypes.h"

namespace
{
constexpr float PoliceV2DirectorCrimePendingReportIntervalSeconds = 0.75f;
constexpr float PoliceV2SpawnLaneHeightOffset = 12.0f;
constexpr float PoliceV2NearbyPoliceClaimRadiusCm = 6000.0f;
constexpr float PoliceV2NearbyPoliceClaimIntervalSeconds = 0.50f;
constexpr float PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds = 4.0f;

struct FPoliceV2LiveDebugLogSpec
{
	const TCHAR* RelativePath;
	const TCHAR* Purpose;
};

FString PoliceV2LiveDebugBuildConfigString()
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

const FPoliceV2LiveDebugLogSpec PoliceV2LiveDebugLogSpecs[] =
{
	{ TEXT("PoliceLanePursuitDebug.log"), TEXT("Lane-aware pursuit target, lane score, fallback mode, obstacle result") },
	{ TEXT("PoliceVehicleSpawnValidationDebug.log"), TEXT("Spawn, pool checkout, Mass claim and chase activation validation") },
	{ TEXT("V2/police_v2_director.log"), TEXT("PoliceV2 response lifecycle, spawn/claim/unit state") },
	{ TEXT("V2/police_v2_pool.log"), TEXT("Vehicle pool create, checkout, stage, return") },
	{ TEXT("V2/police_v2_vehicle_telemetry.log"), TEXT("Vehicle pursuit movement telemetry") },
	{ TEXT("V2/police_v2_pursuit_stuck.log"), TEXT("Pursuit stuck threshold and reverse recovery state") },
	{ TEXT("V2/police_v2_crime_pressure.log"), TEXT("Pursuit driver reports to CrimeSubsystem") },
	{ TEXT("PoliceVehiclePhysicsDebug.log"), TEXT("Police vehicle activation physics and body-part state") },
	{ TEXT("V2/police_v2_vehicle_components.log"), TEXT("Police vehicle component attachment/visibility/collision snapshots") },
	{ TEXT("police_v2_dismount.log"), TEXT("Officer seat, dismount, voice and spawned officer lifecycle") },
	{ TEXT("PoliceDismountDeathVisual.log"), TEXT("Police dismount visual handoff and outfit application") },
	{ TEXT("NPCOutfit_Audit.log"), TEXT("OutfitSet selection and combat NPC visual application") },
	{ TEXT("CrimeRuntimeValidation.log"), TEXT("Shipping-safe wanted heat decay and natural-zero validation") },
	{ TEXT("PoliceEngagement_RuntimeValidation.log"), TEXT("Shipping-safe police engagement and response pending validation") },
	{ TEXT("CrimeWanted.log"), TEXT("Wanted heat and response pressure") },
	{ TEXT("CrimeEvents_Stage3.log"), TEXT("Crime event acceptance and wanted escalation inputs") },
	{ TEXT("PoliceEngagement_Stage2.log"), TEXT("Engagement state and police response pressure") },
	{ TEXT("VehicleSeatAttachmentDebug.log"), TEXT("Player vehicle seat/proxy attachment, useful when target vehicle state affects chase") },
	{ TEXT("PoliceVehiclePursuit/police_vehicle_decisions.log"), TEXT("Legacy pursuit obstacle decision log, if that stack is active") },
};

TAutoConsoleVariable<int32> CVarPoliceV2LiveDebugDumpTailKB(
	TEXT("PoliceV2.LiveDebugDumpTailKB"),
	256,
	TEXT("Tail size, in KB per source log, used by PoliceV2.DumpLiveDebugLogs. Clamped to 32..4096."),
	ECVF_Default);

bool HasConfiguredZoneGraphTagFilter(const FZoneGraphTagFilter& Filter)
{
	return Filter.AnyTags != FZoneGraphTagMask::None ||
		Filter.AllTags != FZoneGraphTagMask::None ||
		Filter.NotTags != FZoneGraphTagMask::None;
}

FPolicePursuitV2SpawnLaneGraphInfo MakePoliceV2SpawnLaneInfo(const FZoneGraphLaneLocation& LaneLocation)
{
	FPolicePursuitV2SpawnLaneGraphInfo Info;
	if (LaneLocation.IsValid())
	{
		Info.ZoneGraphDataIndex = static_cast<int32>(LaneLocation.LaneHandle.DataHandle.Index);
		Info.ZoneGraphDataGeneration = static_cast<int32>(LaneLocation.LaneHandle.DataHandle.Generation);
		Info.LaneIndex = LaneLocation.LaneHandle.Index;
		Info.DistanceAlongLane = LaneLocation.DistanceAlongLane;
		Info.LaneLocation = LaneLocation.Position;
		Info.LaneDirection = LaneLocation.Direction.GetSafeNormal();
	}
	return Info;
}

FString FormatPoliceV2PhysicsVector(const FVector& Value)
{
	return FString::Printf(TEXT("(%.1f,%.1f,%.1f)"), Value.X, Value.Y, Value.Z);
}

FString FormatPoliceV2PhysicsRotator(const FRotator& Value)
{
	return FString::Printf(TEXT("(P=%.1f,Y=%.1f,R=%.1f)"), Value.Pitch, Value.Yaw, Value.Roll);
}

FString ReadPoliceV2LiveDebugLogTail(const FString& FilePath, const int64 MaxBytes, int64& OutFileSize, int64& OutStartOffset, bool& bOutReadOk)
{
	bOutReadOk = false;
	OutFileSize = IFileManager::Get().FileSize(*FilePath);
	OutStartOffset = 0;

	if (OutFileSize < 0)
	{
		return TEXT("MISSING");
	}

	TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*FilePath));
	if (!Reader)
	{
		return TEXT("READ_FAILED: CreateFileReader returned null");
	}

	const int64 ClampedMaxBytes = FMath::Clamp<int64>(MaxBytes, 1024, 4 * 1024 * 1024);
	const int64 BytesToRead64 = FMath::Min<int64>(OutFileSize, ClampedMaxBytes);
	const int32 BytesToRead = static_cast<int32>(BytesToRead64);
	OutStartOffset = FMath::Max<int64>(0, OutFileSize - BytesToRead64);

	TArray<uint8> Bytes;
	Bytes.SetNumZeroed(BytesToRead + 1);
	if (BytesToRead > 0)
	{
		Reader->Seek(OutStartOffset);
		Reader->Serialize(Bytes.GetData(), BytesToRead);
		if (Reader->IsError())
		{
			return TEXT("READ_FAILED: archive error while reading tail");
		}
	}

	FString Text(UTF8_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Bytes.GetData())));
	if (OutStartOffset > 0)
	{
		int32 NewlineIndex = INDEX_NONE;
		if (Text.FindChar(TCHAR('\n'), NewlineIndex))
		{
			Text = Text.Mid(NewlineIndex + 1);
		}
		Text = FString::Printf(
			TEXT("... omitted first %lld bytes; showing tail ...%s%s"),
			static_cast<long long>(OutStartOffset),
			LINE_TERMINATOR,
			*Text);
	}

	bOutReadOk = true;
	return Text;
}

void DumpPoliceV2LiveDebugLogs()
{
	int32 TailKB = CVarPoliceV2LiveDebugDumpTailKB.GetValueOnGameThread();
	TailKB = FMath::Clamp(TailKB, 32, 4096);
	const int64 MaxBytesPerFile = static_cast<int64>(TailKB) * 1024;

	const FString SavedAIDir = FPaths::ProjectSavedDir() / TEXT("AI");
	const FString OutputDir = SavedAIDir / TEXT("LivePoliceDebug");
	IFileManager::Get().MakeDirectory(*OutputDir, true);

	const FString Timestamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	const FString OutputPath = OutputDir / FString::Printf(TEXT("PoliceLiveDebugDump_%s.log"), *Timestamp);

	FString Dump;
	Dump += FString::Printf(TEXT("PoliceV2 Live Debug Dump%s"), LINE_TERMINATOR);
	Dump += FString::Printf(TEXT("timestamp=%s%s"), *FDateTime::Now().ToIso8601(), LINE_TERMINATOR);
	Dump += FString::Printf(TEXT("build=%s%s"), *PoliceV2LiveDebugBuildConfigString(), LINE_TERMINATOR);
	Dump += FString::Printf(TEXT("savedAI=%s%s"), *SavedAIDir, LINE_TERMINATOR);
	Dump += FString::Printf(TEXT("tailKB=%d%s%s"), TailKB, LINE_TERMINATOR, LINE_TERMINATOR);

	for (const FPoliceV2LiveDebugLogSpec& Spec : PoliceV2LiveDebugLogSpecs)
	{
		const FString RelativePath(Spec.RelativePath);
		const FString SourcePath = FPaths::Combine(SavedAIDir, RelativePath);
		const FDateTime FileTimestamp = IFileManager::Get().GetTimeStamp(*SourcePath);
		int64 FileSize = -1;
		int64 StartOffset = 0;
		bool bReadOk = false;
		const FString TailText = ReadPoliceV2LiveDebugLogTail(SourcePath, MaxBytesPerFile, FileSize, StartOffset, bReadOk);

		Dump += FString::Printf(TEXT("================================================================================%s"), LINE_TERMINATOR);
		Dump += FString::Printf(TEXT("FILE %s%s"), *RelativePath, LINE_TERMINATOR);
		Dump += FString::Printf(TEXT("purpose=%s%s"), Spec.Purpose, LINE_TERMINATOR);
		Dump += FString::Printf(
			TEXT("exists=%d readOk=%d sizeBytes=%lld startOffset=%lld timestamp=%s%s"),
			FileSize >= 0 ? 1 : 0,
			bReadOk ? 1 : 0,
			static_cast<long long>(FileSize),
			static_cast<long long>(StartOffset),
			FileTimestamp.GetTicks() > 0 ? *FileTimestamp.ToString(TEXT("%Y-%m-%d %H:%M:%S")) : TEXT("None"),
			LINE_TERMINATOR);
		Dump += TEXT("--------------------------------------------------------------------------------");
		Dump += LINE_TERMINATOR;
		Dump += TailText;
		if (!TailText.EndsWith(LINE_TERMINATOR))
		{
			Dump += LINE_TERMINATOR;
		}
		Dump += LINE_TERMINATOR;
	}

	const bool bWrote = FFileHelper::SaveStringToFile(
		Dump,
		*OutputPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(),
		0);

	if (GEngine)
	{
		const FString Message = bWrote
			? FString::Printf(TEXT("Police live debug dump yazildi: %s"), *OutputPath)
			: FString::Printf(TEXT("Police live debug dump yazilamadi: %s"), *OutputPath);
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, bWrote ? FColor::Green : FColor::Red, Message);
	}
}

FAutoConsoleCommand DumpPoliceV2LiveDebugLogsCommand(
	TEXT("PoliceV2.DumpLiveDebugLogs"),
	TEXT("Writes a timestamped police debug bundle to Saved/AI/LivePoliceDebug. Set PoliceV2.LiveDebugDumpTailKB first if needed. TailKB is clamped to 32..4096 per source log."),
	FConsoleCommandDelegate::CreateStatic(&DumpPoliceV2LiveDebugLogs));

bool IsPoliceV2UsableMassTrafficSpawnLane(
	const FZoneGraphTrafficLaneData& TrafficLaneData,
	const UMassTrafficSettings& MassTrafficSettings,
	const FZoneGraphTagMask LaneTags,
	const float MinLaneLength,
	const float MinSpaceAvailable)
{
	if (!TrafficLaneData.bIsOpen ||
		TrafficLaneData.ConstData.bIsIntersectionLane ||
		(HasConfiguredZoneGraphTagFilter(MassTrafficSettings.IntersectionLaneFilter) && MassTrafficSettings.IntersectionLaneFilter.Pass(LaneTags)) ||
		TrafficLaneData.NextLanes.IsEmpty() ||
		TrafficLaneData.Length < MinLaneLength ||
		TrafficLaneData.SpaceAvailable < MinSpaceAvailable ||
		TrafficLaneData.NumReservedVehiclesOnLane > 0)
	{
		return false;
	}

	return true;
}

bool IsPoliceV2PlayerActivelyUsingVehicle(const ACitySampleVehicleBase* Vehicle, const APlayerController* PlayerController)
{
	if (!IsValid(Vehicle) || !PlayerController)
	{
		return false;
	}

	if (PlayerController->GetPawn() == Vehicle || Vehicle->IsPossessedByPlayer())
	{
		return true;
	}

	const APawn* const PlayerPawn = PlayerController->GetPawn();
	const AActor* const DriverOccupant = Vehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver);
	if (IsValid(PlayerPawn) && DriverOccupant == PlayerPawn)
	{
		return true;
	}

	const APawn* const DriverPawn = Cast<APawn>(DriverOccupant);
	return DriverPawn && DriverPawn->IsPlayerControlled();
}
}

void UPoliceResponseDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UCrimeSubsystem>();
	Collection.InitializeDependency<UPoliceSquadBlackboardSubsystem>();
	Collection.InitializeDependency<UPoliceTrafficCrowdInfluenceSubsystem>();
	Collection.InitializeDependency<UPoliceVehiclePoolSubsystem>();
	Collection.InitializeDependency<UMassTrafficSubsystem>();

	if (UWorld* World = GetWorld())
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			CrimeSubsystem->OnWantedLevelChanged.AddUniqueDynamic(this, &UPoliceResponseDirectorSubsystem::HandleWantedLevelChanged);
			CrimeSubsystem->OnCrimeEventSubmitted.AddUniqueDynamic(this, &UPoliceResponseDirectorSubsystem::HandleCrimeEventSubmitted);
			ActiveWantedLevel = CrimeSubsystem->GetWantedLevel();
			if (ActiveWantedLevel > 0)
			{
				HandleWantedLevelChanged(ActiveWantedLevel, 0);
			}
		}
	}
}

void UPoliceResponseDirectorSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			CrimeSubsystem->OnWantedLevelChanged.RemoveDynamic(this, &UPoliceResponseDirectorSubsystem::HandleWantedLevelChanged);
			CrimeSubsystem->OnCrimeEventSubmitted.RemoveDynamic(this, &UPoliceResponseDirectorSubsystem::HandleCrimeEventSubmitted);
		}
	}

	ActiveUnits.Reset();
	Super::Deinitialize();
}

void UPoliceResponseDirectorSubsystem::Tick(const float DeltaTime)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnablePolicePursuitV2)
	{
		return;
	}

	AccumulatedTickSeconds += FMath::Max(0.0f, DeltaTime);
	const float EffectiveTickInterval = FMath::Clamp(
		Settings->DirectorTickIntervalSeconds,
		0.02f,
		FMath::Max(0.02f, Settings->MaxRuntimeDirectorTickIntervalSeconds));
	if (AccumulatedTickSeconds < EffectiveTickInterval)
	{
		return;
	}
	AccumulatedTickSeconds = 0.0f;

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PruneMassClaimCooldowns(CurrentTimeSeconds);
	PrunePendingRetireCleanupVehicles();
	RefreshIncidentTarget();
	PruneInvalidUnits();
	TickWantedResponse(CurrentTimeSeconds);
}

TStatId UPoliceResponseDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPoliceResponseDirectorSubsystem, STATGROUP_Tickables);
}

bool UPoliceResponseDirectorSubsystem::IsTickable() const
{
	return bIncidentActive || ActiveWantedLevel > 0 || ActiveUnits.Num() > 0 || PendingRetireCleanupVehicles.Num() > 0;
}

bool UPoliceResponseDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPoliceResponseDirectorSubsystem::HandleWantedLevelChanged(const int32 NewWantedLevel, int32)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !Settings->bEnablePolicePursuitV2)
	{
		return;
	}

	ActiveWantedLevel = FMath::Clamp(NewWantedLevel, 0, 5);
	if (ActiveWantedLevel <= 0)
	{
		bIncidentActive = false;
		ActiveTargetActor.Reset();
		RecentMassClaimCooldowns.Reset();
		NextUnitRoleIndex = 0;
		NextNearbyPoliceClaimTimeSeconds = -1000.0f;
		if (UPoliceSquadBlackboardSubsystem* Blackboard = GetWorld() ? GetWorld()->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr)
		{
			Blackboard->ClearPrimaryTarget();
		}
		ClearResponseUnits();
		AppendDebugLog(TEXT("WantedClear"));
		return;
	}

	RefreshIncidentTarget();
	bIncidentActive = true;

	const UPoliceWantedResponseProfile* WantedProfile = Settings->ResolveWantedResponseProfile();
	const FPoliceWantedLevelResponseRule Rule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(ActiveWantedLevel)
		: FPoliceWantedLevelResponseRule();
	float DispatchDelaySeconds = FMath::Max(0.0f, Rule.DispatchDelaySeconds);
	if (ActiveWantedLevel >= Settings->HighWantedImmediateDispatchLevel)
	{
		DispatchDelaySeconds = FMath::Min(
			DispatchDelaySeconds,
			FMath::Max(0.0f, Settings->HighWantedInitialDispatchDelaySeconds));
	}
	if (Rule.bAllowRoadblocks)
	{
		AppendDebugLog(FString::Printf(
			TEXT("RoadblockTacticDeferred wanted=%d minInterval=%.2f reason=NoPoliceV2RoadblockVehiclePipeline"),
			ActiveWantedLevel,
			Rule.MinRoadblockIntervalSeconds));
	}
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	NextDispatchTimeSeconds = CurrentTimeSeconds + DispatchDelaySeconds;
	NextNearbyPoliceClaimTimeSeconds = CurrentTimeSeconds;
	AccumulatedTickSeconds = FMath::Max(AccumulatedTickSeconds, Settings->MaxRuntimeDirectorTickIntervalSeconds);

	if (UPoliceSquadBlackboardSubsystem* Blackboard = GetWorld() ? GetWorld()->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr)
	{
		Blackboard->SetPrimaryTarget(ActiveTargetActor.Get(), ActiveWantedLevel);
	}

	AppendDebugLog(FString::Printf(TEXT("WantedStart level=%d target=%s"), ActiveWantedLevel, *GetNameSafe(ActiveTargetActor.Get())));
	PrimeActivePursuitRadioChatter(TEXT("WantedStart"));
}

void UPoliceResponseDirectorSubsystem::HandleCrimeEventSubmitted(const FCrimeEvent& CrimeEvent)
{
	if (CrimeEvent.Type == ECrimeEventType::PoliceVehicleStolen)
	{
		RegisterStolenPoliceVehicle(CrimeEvent.VictimActor.Get() ? CrimeEvent.VictimActor.Get() : CrimeEvent.InstigatorActor.Get());
	}

	if (ActiveWantedLevel > 0)
	{
		PrimeActivePursuitRadioChatter(TEXT("CrimeEvent"));
	}
}

void UPoliceResponseDirectorSubsystem::PrimeActivePursuitRadioChatter(const FName Reason)
{
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (FPolicePursuitV2ActiveUnit& Unit : ActiveUnits)
	{
		if (Unit.Agent.IsValid())
		{
			Unit.Agent->PrimePursuitRadioChatter(CurrentTimeSeconds, Reason);
		}
	}
}

void UPoliceResponseDirectorSubsystem::RegisterStolenPoliceVehicle(AActor* StolenVehicle)
{
	if (!IsValid(StolenVehicle))
	{
		return;
	}

	ActiveTargetActor = StolenVehicle;
	if (UPoliceSquadBlackboardSubsystem* Blackboard = GetWorld() ? GetWorld()->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr)
	{
		Blackboard->SetStolenPoliceVehicleBeacon(StolenVehicle);
	}

	AppendDebugLog(FString::Printf(TEXT("PoliceVehicleStolen target=%s"), *GetNameSafe(StolenVehicle)));
}

AActor* UPoliceResponseDirectorSubsystem::ResolveIncidentTargetActor(AActor* Candidate) const
{
	APlayerController* const PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	const ACitySamplePlayerController* const CitySamplePlayerController = Cast<ACitySamplePlayerController>(PlayerController);
	ACitySampleVehicleBase* const CurrentPlayerVehicle = Cast<ACitySampleVehicleBase>(
		CitySamplePlayerController ? CitySamplePlayerController->GetCurrentPlayerVehicle() : nullptr);
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!IsValid(PlayerPawn))
	{
		PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	}

	if (IsValid(CurrentPlayerVehicle))
	{
		const bool bPlayerDrivingVehicle = IsPoliceV2PlayerActivelyUsingVehicle(CurrentPlayerVehicle, PlayerController);
		if (bPlayerDrivingVehicle)
		{
			const AActor* const DriverOccupant = CurrentPlayerVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver);
			if (!IsValid(Candidate) ||
				Candidate == PlayerPawn ||
				Candidate == CurrentPlayerVehicle ||
				Candidate == DriverOccupant ||
				(Cast<APawn>(Candidate) && Cast<APawn>(Candidate)->IsPlayerControlled()))
			{
				return CurrentPlayerVehicle;
			}
		}
		else if (Candidate == CurrentPlayerVehicle)
		{
			return PlayerPawn;
		}
	}

	if (IsValid(Candidate))
	{
		return Candidate;
	}

	return PlayerPawn;
}

void UPoliceResponseDirectorSubsystem::RefreshIncidentTarget()
{
	AActor* const PreviousTarget = ActiveTargetActor.Get();
	AActor* const ResolvedTarget = ResolveIncidentTargetActor(PreviousTarget);
	if (!IsValid(ResolvedTarget))
	{
		return;
	}

	ActiveTargetActor = ResolvedTarget;
	if (PreviousTarget != ResolvedTarget)
	{
		AppendDebugLog(FString::Printf(
			TEXT("TargetAuthority updated previous=%s resolved=%s wanted=%d"),
			*GetNameSafe(PreviousTarget),
			*GetNameSafe(ResolvedTarget),
			ActiveWantedLevel));
	}

	if (UPoliceSquadBlackboardSubsystem* Blackboard = GetWorld() ? GetWorld()->GetSubsystem<UPoliceSquadBlackboardSubsystem>() : nullptr)
	{
		Blackboard->SetPrimaryTarget(ResolvedTarget, ActiveWantedLevel);
	}
}

void UPoliceResponseDirectorSubsystem::TickWantedResponse(const float CurrentTimeSeconds)
{
	if (!bIncidentActive || ActiveWantedLevel <= 0 || !ActiveTargetActor.IsValid())
	{
		return;
	}

	EnsureResponseUnits(CurrentTimeSeconds);

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const UPoliceTrafficCrowdProfile* TrafficCrowdProfile = Settings ? Settings->ResolveTrafficCrowdProfile() : nullptr;
	if (Settings && Settings->bEnableTrafficCrowdInfluence && TrafficCrowdProfile)
	{
		TArray<TWeakObjectPtr<AActor>> InfluenceSources;
		InfluenceSources.Reserve(ActiveUnits.Num());
		for (const FPolicePursuitV2ActiveUnit& Unit : ActiveUnits)
		{
			if (AActor* SourceActor = Unit.Vehicle.Get())
			{
				InfluenceSources.Add(SourceActor);
			}
		}
		if (!InfluenceSources.IsEmpty() ||
			(TrafficCrowdProfile->bEnableCivilianFleeStimulus && ActiveWantedLevel >= FMath::Max(3, TrafficCrowdProfile->MinimumWantedLevelForFlee)))
		{
			if (UPoliceTrafficCrowdInfluenceSubsystem* InfluenceSubsystem = GetWorld()->GetSubsystem<UPoliceTrafficCrowdInfluenceSubsystem>())
			{
				InfluenceSubsystem->NotifyActivePursuits(InfluenceSources, ActiveTargetActor.Get(), TrafficCrowdProfile, ActiveWantedLevel);
			}
		}
	}

	if (CurrentTimeSeconds >= NextCrimeResponsePendingReportTimeSeconds)
	{
		NextCrimeResponsePendingReportTimeSeconds = CurrentTimeSeconds + PoliceV2DirectorCrimePendingReportIntervalSeconds;
		if (UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr)
		{
			for (const FPolicePursuitV2ActiveUnit& Unit : ActiveUnits)
			{
				if (AActor* SourceActor = Unit.Vehicle.Get())
				{
					CrimeSubsystem->ReportPoliceResponsePending(
						SourceActor,
						ActiveTargetActor.Get(),
						SourceActor->GetActorLocation(),
						FName(TEXT("VehicleResponseActive")));
				}
			}
		}
	}
}

void UPoliceResponseDirectorSubsystem::EnsureResponseUnits(const float CurrentTimeSeconds)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings)
	{
		return;
	}

	const UPoliceWantedResponseProfile* WantedProfile = Settings->ResolveWantedResponseProfile();
	const FPoliceWantedLevelResponseRule Rule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(ActiveWantedLevel)
		: FPoliceWantedLevelResponseRule();

	const int32 MaxActivePoliceVehicles = FMath::Max(0, Settings->MaxActivePoliceVehicles);
	const int32 TargetUnitCount = FMath::Clamp(Rule.TargetUnitCount, 0, MaxActivePoliceVehicles);
	const int32 NearbyUnitCountLimit = FMath::Clamp(TargetUnitCount + (ActiveWantedLevel >= 2 ? 1 : 0), 0, MaxActivePoliceVehicles);
	const bool bCanScheduledDispatch = CurrentTimeSeconds >= NextDispatchTimeSeconds;
	const bool bCanNearbyPoliceClaim = CurrentTimeSeconds >= NextNearbyPoliceClaimTimeSeconds &&
		ActiveUnits.Num() < NearbyUnitCountLimit;
	if (!bCanScheduledDispatch && !bCanNearbyPoliceClaim)
	{
		return;
	}
	if (ActiveUnits.Num() >= TargetUnitCount && !bCanNearbyPoliceClaim)
	{
		return;
	}
	if (ActiveUnits.Num() >= NearbyUnitCountLimit)
	{
		return;
	}

	bool bSpawnedByDirector = false;
	bool bManagedByPool = false;
	bool bNearbyPoliceClaim = false;
	FPolicePursuitV2SpawnLaneGraphInfo SpawnLaneGraphInfo;
	FPolicePursuitV2MassTrafficClaimState MassTrafficClaimState;
	ACitySampleVehicleBase* Vehicle = bCanNearbyPoliceClaim
		? ClaimExistingPoliceVehicle(PoliceV2NearbyPoliceClaimRadiusCm, true)
		: nullptr;
	if (bCanNearbyPoliceClaim)
	{
		NextNearbyPoliceClaimTimeSeconds = CurrentTimeSeconds + PoliceV2NearbyPoliceClaimIntervalSeconds;
		bNearbyPoliceClaim = Vehicle != nullptr;
		if (!Vehicle && ActiveUnits.Num() >= TargetUnitCount)
		{
			return;
		}
	}
	if (!Vehicle && !bCanScheduledDispatch)
	{
		return;
	}
	if (!Vehicle && ActiveUnits.Num() >= TargetUnitCount)
	{
		return;
	}
	if (!Vehicle)
	{
		Vehicle = ClaimExistingPoliceVehicle();
	}
	if (!Vehicle)
	{
		if (UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UPoliceVehiclePoolSubsystem>() : nullptr)
		{
			VehiclePoolSubsystem->PrewarmForWantedLevel(ActiveWantedLevel);

			FTransform PoolSpawnTransform;
			FPolicePursuitV2SpawnLaneGraphInfo PoolLaneGraphInfo;
			if (FindSpawnTransform(ActiveTargetActor.Get(), Rule.SpawnDistance, Rule.SpawnDistanceJitter, PoolSpawnTransform, &PoolLaneGraphInfo, FName(TEXT("Pool"))))
			{
				FString PoolReason;
				FPolicePursuitV2SpawnLaneGraphInfo AcquiredPoolLaneGraphInfo;
				Vehicle = VehiclePoolSubsystem->AcquireVehicle(PoolSpawnTransform, PoolLaneGraphInfo, &PoolReason, &AcquiredPoolLaneGraphInfo);
				if (Vehicle)
				{
					bSpawnedByDirector = true;
					bManagedByPool = true;
					SpawnLaneGraphInfo = AcquiredPoolLaneGraphInfo;
				}
				else
				{
					const UPoliceVehiclePoolProfile* PoolProfile = Settings->ResolveVehiclePoolProfile();
					const bool bAllowDirectFallback = PoolProfile && PoolProfile->bAllowDirectSpawnFallback;
					AppendDebugLog(FString::Printf(TEXT("PoolAcquirePending reason=%s fallback=%d"), *PoolReason, bAllowDirectFallback ? 1 : 0));
					if (!bAllowDirectFallback || PoolReason.StartsWith(TEXT("staging")))
					{
						NextDispatchTimeSeconds = CurrentTimeSeconds + 0.10f;
						return;
					}
				}
			}
			else
			{
				AppendDebugLog(TEXT("PoolAcquireSkipped reason=NoSafeTransform"));
			}
		}

		if (!Vehicle)
		{
			FPolicePursuitV2SpawnLaneGraphInfo DirectSpawnLaneGraphInfo;
			Vehicle = SpawnPoliceVehicle(CurrentTimeSeconds, &DirectSpawnLaneGraphInfo);
			bSpawnedByDirector = Vehicle != nullptr;
			if (Vehicle)
			{
				SpawnLaneGraphInfo = DirectSpawnLaneGraphInfo;
			}
		}
	}

	if (Vehicle)
	{
		const FString ActivationSource = bManagedByPool
			? TEXT("PoolCheckout")
			: (bSpawnedByDirector ? TEXT("DirectSpawn") : (bNearbyPoliceClaim ? TEXT("NearbyMassClaim") : TEXT("MassClaim")));
		if (!bManagedByPool)
		{
			Vehicle->BeginPoliceVehiclePhysicsDebugActivation(ActivationSource);
		}
		else
		{
			Vehicle->LogPoliceVehiclePhysicsDebugEvent(
				TEXT("ACTIVATION_CHECKOUT"),
				FString::Printf(TEXT("source=%s worldTime=%.3f"), *ActivationSource, CurrentTimeSeconds));
			Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("PoolCheckoutBeforeRegister"), ActivationSource);
		}

		if (!bSpawnedByDirector)
		{
			Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforeMassToPoliceTransition"), ActivationSource);
			DetachVehicleFromMassTraffic(Vehicle, &MassTrafficClaimState);
			Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterMassToPoliceTransition"), ActivationSource);
		}
		bool bPreparedForPoliceControl = true;
		if (!bManagedByPool)
		{
			bPreparedForPoliceControl = PrepareVehicleForPoliceControl(Vehicle, bSpawnedByDirector);
		}
		else
		{
			Vehicle->ResetPolicePursuitVehicleInputs();
			AppendDebugLog(FString::Printf(
				TEXT("PreparePoliceControl vehicle=%s spawned=1 mode=PoolReady loc=%s"),
				*GetNameSafe(Vehicle),
				*Vehicle->GetActorLocation().ToCompactString()));
		}
		if (!bPreparedForPoliceControl)
		{
			AppendDebugLog(FString::Printf(
				TEXT("ActivationRejected reason=PrepareValidationFailed vehicle=%s source=%s"),
				*GetNameSafe(Vehicle),
				*ActivationSource));
			if (bManagedByPool)
			{
				if (UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UPoliceVehiclePoolSubsystem>() : nullptr)
				{
					VehiclePoolSubsystem->ReturnVehicle(Vehicle, TEXT("ActivationValidationFailed"));
				}
			}
			else if (bSpawnedByDirector && IsValid(Vehicle))
			{
				Vehicle->Destroy();
			}
			else if (!bSpawnedByDirector && IsValid(Vehicle))
			{
				FPolicePursuitV2ActiveUnit FailedUnit;
				FailedUnit.Vehicle = Vehicle;
				FailedUnit.MassTrafficClaimState = MassTrafficClaimState;
				FailedUnit.bSpawnedByDirector = false;
				MarkMassClaimCooldown(FailedUnit, TEXT("ActivationValidationFailed"), CurrentTimeSeconds);
				RestoreClaimedMassTrafficVehicle(FailedUnit, TEXT("ActivationValidationFailed"));
			}
			NextDispatchTimeSeconds = CurrentTimeSeconds + 0.10f;
			return;
		}

		UPoliceVehicleAgentComponent* Agent = FindOrCreateAgentComponent(Vehicle);
		UPolicePursuitDriverComponent* Driver = FindOrCreateDriverComponent(Vehicle);
		const UPoliceVehicleBehaviorProfile* BehaviorProfile = Settings->ResolveVehicleBehaviorProfile();
		const EPolicePursuitV2UnitRole Role = ChooseRoleForNextUnit();

		if (Agent)
		{
			Agent->ConfigurePoliceUnit(Role, ActiveWantedLevel, bSpawnedByDirector);
			if (SpawnLaneGraphInfo.IsValid())
			{
				Agent->SetSpawnLaneGraphInfo(SpawnLaneGraphInfo);
				AppendDebugLog(FString::Printf(
					TEXT("SpawnMassTrafficLaneAssigned vehicle=%s lane=%s loc=%s dir=%s"),
					*GetNameSafe(Vehicle),
					*SpawnLaneGraphInfo.ToDebugString(),
					*SpawnLaneGraphInfo.LaneLocation.ToCompactString(),
					*SpawnLaneGraphInfo.LaneDirection.ToCompactString()));
			}
			else
			{
				Agent->ClearSpawnLaneGraphInfo();
			}
		}
		const bool bAssignedOfficerDead = Agent && Agent->IsAssignedPoliceOfficerDead();
		if (!Agent || !Agent->HasAssignedPoliceOfficer() || bAssignedOfficerDead)
		{
			const FString MissingOfficerReason = bAssignedOfficerDead
				? TEXT("OfficerKilledDisabled")
				: TEXT("MissingPoliceOfficerDisabled");
			AppendDebugLog(FString::Printf(
				TEXT("ActivationRejected reason=%s vehicle=%s source=%s agent=%s officerDead=%d"),
				bAssignedOfficerDead ? TEXT("DeadPoliceOfficer") : TEXT("MissingPoliceOfficer"),
				*GetNameSafe(Vehicle),
				*ActivationSource,
				*GetNameSafe(Agent),
				bAssignedOfficerDead ? 1 : 0));
			if (bManagedByPool)
			{
				if (UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UPoliceVehiclePoolSubsystem>() : nullptr)
				{
					VehiclePoolSubsystem->ReturnVehicle(Vehicle, MissingOfficerReason);
				}
			}
			else if (bSpawnedByDirector && IsValid(Vehicle))
			{
				if (bAssignedOfficerDead)
				{
					DisableDeadOfficerVehicleForCleanup(Vehicle, MissingOfficerReason, PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds, ActivationSource);
				}
				else
				{
					Vehicle->Destroy();
				}
			}
			else if (!bSpawnedByDirector && IsValid(Vehicle))
			{
				FPolicePursuitV2ActiveUnit FailedUnit;
				FailedUnit.Vehicle = Vehicle;
				FailedUnit.Agent = Agent;
				FailedUnit.MassTrafficClaimState = MassTrafficClaimState;
				FailedUnit.bSpawnedByDirector = false;
				MarkMassClaimCooldown(FailedUnit, MissingOfficerReason, CurrentTimeSeconds);
				if (bAssignedOfficerDead)
				{
					DisableDeadOfficerVehicleForCleanup(Vehicle, MissingOfficerReason, PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds, ActivationSource);
				}
				else
				{
					RestoreClaimedMassTrafficVehicle(FailedUnit, MissingOfficerReason);
				}
			}
			NextDispatchTimeSeconds = CurrentTimeSeconds + 0.10f;
			return;
		}
		FPolicePursuitV2ActiveUnit& NewUnit = ActiveUnits.AddDefaulted_GetRef();
		NewUnit.Vehicle = Vehicle;
		NewUnit.Agent = Agent;
		NewUnit.Driver = Driver;
		NewUnit.MassTrafficClaimState = MassTrafficClaimState;
		NewUnit.bSpawnedByDirector = bSpawnedByDirector;
		NewUnit.bManagedByPool = bManagedByPool;
		NewUnit.LastEffectivenessLocation = Vehicle->GetActorLocation();
		NewUnit.LastEffectivenessCheckTimeSeconds = CurrentTimeSeconds;
		NewUnit.LastProgressSampleTimeSeconds = CurrentTimeSeconds;
		NewUnit.IneffectiveAccumulatedSeconds = 0.0f;
		NewUnit.FlippedAccumulatedSeconds = 0.0f;
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("ACTIVATION_REGISTER"),
			FString::Printf(
				TEXT("role=%d roleName=%s spawnedByDirector=%d managedByPool=%d activeUnits=%d registerTime=%.3f"),
				static_cast<int32>(Role),
				PoliceV2UnitRoleToString(Role),
				bSpawnedByDirector ? 1 : 0,
				bManagedByPool ? 1 : 0,
				ActiveUnits.Num(),
				CurrentTimeSeconds));
		Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterActivationRegister"), ActivationSource);
		if (Driver)
		{
			TWeakObjectPtr<ACitySampleVehicleBase> DeferredVehicle = Vehicle;
			TWeakObjectPtr<UPolicePursuitDriverComponent> DeferredDriver = Driver;
			TWeakObjectPtr<AActor> DeferredTarget = ActiveTargetActor;
			TWeakObjectPtr<UPoliceVehicleBehaviorProfile> DeferredBehaviorProfile = const_cast<UPoliceVehicleBehaviorProfile*>(BehaviorProfile);
			const float DeferredSearchDurationSeconds = Rule.SearchDurationSeconds;
			Vehicle->LogPoliceVehiclePhysicsDebugEvent(
				TEXT("DEFER_POLICE_CONTROL_ONE_FRAME"),
				FString::Printf(
					TEXT("driver=%s target=%s searchDuration=%.2f"),
					*GetNameSafe(Driver),
					*GetNameSafe(ActiveTargetActor.Get()),
					DeferredSearchDurationSeconds));
			GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(
				this,
				[this, DeferredVehicle, DeferredDriver, DeferredTarget, DeferredBehaviorProfile, DeferredSearchDurationSeconds]()
				{
					ACitySampleVehicleBase* VehicleForControl = DeferredVehicle.Get();
					UPolicePursuitDriverComponent* DriverForControl = DeferredDriver.Get();
					if (!IsValid(VehicleForControl) || !IsValid(DriverForControl))
					{
						return;
					}

					const bool bStillRegistered = ActiveUnits.ContainsByPredicate(
						[VehicleForControl](const FPolicePursuitV2ActiveUnit& Unit)
						{
							return Unit.Vehicle.Get() == VehicleForControl;
						});
					if (!bStillRegistered)
					{
						return;
					}

					FPoliceVehicleSpawnValidationResult ControlValidation;
					if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
						GetWorld(),
						VehicleForControl,
						VehicleForControl->GetActorTransform(),
						TEXT("ChaseActivation"),
						0,
						DeferredTarget.Get(),
						ControlValidation))
					{
						AppendDebugLog(FString::Printf(
							TEXT("PoliceControlStartRejected vehicle=%s reason=%s actor=%s component=%s"),
							*GetNameSafe(VehicleForControl),
							*ControlValidation.RejectionReason,
							*ControlValidation.BlockingActorName,
							*ControlValidation.BlockingComponentName));
						const int32 FailedUnitIndex = ActiveUnits.IndexOfByPredicate(
							[VehicleForControl](const FPolicePursuitV2ActiveUnit& Unit)
							{
								return Unit.Vehicle.Get() == VehicleForControl;
							});
						if (FailedUnitIndex != INDEX_NONE)
						{
							RetireResponseUnitAt(FailedUnitIndex, TEXT("ChaseActivationValidationFailed"));
						}
						return;
					}

					VehicleForControl->RestorePoliceVehicleActivationBodyParts(TEXT("DeferredPoliceControl"));
					VehicleForControl->ResetPolicePursuitVehicleInputs();
					VehicleForControl->LogPoliceVehiclePhysicsDebugEvent(
						TEXT("POLICE_CONTROL_ENABLED_AFTER_STABILIZE"),
						FString::Printf(
							TEXT("driver=%s target=%s searchDuration=%.2f"),
							*GetNameSafe(DriverForControl),
							*GetNameSafe(DeferredTarget.Get()),
							DeferredSearchDurationSeconds));
					DriverForControl->StartPursuit(
						DeferredTarget.Get(),
						DeferredBehaviorProfile.Get(),
						DeferredSearchDurationSeconds);
				}));
		}

		AppendDebugLog(FString::Printf(
			TEXT("%s role=%d roleName=%s vehicle=%s"),
			bManagedByPool ? TEXT("PoolUnit") : (bSpawnedByDirector ? TEXT("SpawnUnit") : (bNearbyPoliceClaim ? TEXT("NearbyClaimUnit") : TEXT("ClaimUnit"))),
			static_cast<int32>(Role),
			PoliceV2UnitRoleToString(Role),
			*GetNameSafe(Vehicle)));
	}

	NextDispatchTimeSeconds = CurrentTimeSeconds + FMath::Max(0.1f, Settings->RepeatDispatchIntervalSeconds);
}

ACitySampleVehicleBase* UPoliceResponseDirectorSubsystem::ClaimExistingPoliceVehicle(
	const float MaxClaimDistanceCm,
	const bool bNearbyPriority)
{
	UWorld* World = GetWorld();
	AActor* TargetActor = ActiveTargetActor.Get();
	if (!World || !IsValid(TargetActor))
	{
		return nullptr;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const float CurrentTimeSeconds = World->GetTimeSeconds();
	const FVector TargetLocation = TargetActor->GetActorLocation();
	const bool bUseDistanceLimit = MaxClaimDistanceCm > 0.0f;
	PruneMassClaimCooldowns(CurrentTimeSeconds);
	UMassActorSubsystem* MassActorSubsystem = UWorld::GetSubsystem<UMassActorSubsystem>(World);
	UZoneGraphSubsystem* ZoneGraphSubsystem = UWorld::GetSubsystem<UZoneGraphSubsystem>(World);
	const UMassTrafficSubsystem* MassTrafficSubsystem = World->GetSubsystem<UMassTrafficSubsystem>();
	const UMassTrafficSettings* MassTrafficSettings = GetDefault<UMassTrafficSettings>();
	const bool bCanScoreTrafficLane = ZoneGraphSubsystem &&
		MassTrafficSubsystem &&
		MassTrafficSettings &&
		HasConfiguredZoneGraphTagFilter(MassTrafficSettings->TrafficLaneFilter);
	const float LaneSearchRadius = Settings ? FMath::Max(600.0f, Settings->PursuitLaneSearchRadiusCm) : 3200.0f;
	const float LaneVerticalTolerance = Settings ? FMath::Max(0.0f, Settings->PursuitLaneVerticalToleranceCm) : 900.0f;
	const float OccupancyPenalty = Settings ? FMath::Max(0.0f, Settings->PursuitLaneOccupancyPenalty) : 260.0f;
	const float ReservedPenalty = Settings ? FMath::Max(0.0f, Settings->PursuitLaneReservedPenalty) : 900.0f;
	const float WrongDirectionPenalty = Settings ? FMath::Max(0.0f, Settings->PursuitLaneWrongDirectionPenalty) : 850.0f;

	auto ComputeClaimLanePenalty = [&](const ACitySampleVehicleBase* CandidateVehicle)
	{
		if (!bCanScoreTrafficLane || !CandidateVehicle)
		{
			return 3000.0f;
		}

		const FVector VehicleLocation = CandidateVehicle->GetActorLocation();
		const FVector TargetLocation = TargetActor->GetActorLocation();
		const FVector DirectionToTarget = (TargetLocation - VehicleLocation).GetSafeNormal2D();
		const FBox SearchBounds(
			VehicleLocation - FVector(LaneSearchRadius, LaneSearchRadius, LaneVerticalTolerance),
			VehicleLocation + FVector(LaneSearchRadius, LaneSearchRadius, LaneVerticalTolerance));
		TArray<FZoneGraphLaneHandle> CandidateLanes;
		if (!ZoneGraphSubsystem->FindOverlappingLanes(SearchBounds, MassTrafficSettings->TrafficLaneFilter, CandidateLanes))
		{
			return 3000.0f;
		}

		float BestLanePenalty = TNumericLimits<float>::Max();
		for (const FZoneGraphLaneHandle& LaneHandle : CandidateLanes)
		{
			if (!LaneHandle.IsValid() || !MassTrafficSubsystem->HasTrafficDataForZoneGraph(LaneHandle.DataHandle))
			{
				continue;
			}

			const FZoneGraphTrafficLaneData* TrafficLaneData = MassTrafficSubsystem->GetTrafficLaneData(LaneHandle);
			if (!TrafficLaneData || !TrafficLaneData->bIsOpen || TrafficLaneData->ConstData.bIsIntersectionLane || TrafficLaneData->NextLanes.IsEmpty())
			{
				continue;
			}

			FZoneGraphTagMask LaneTags;
			if (!ZoneGraphSubsystem->GetLaneTags(LaneHandle, LaneTags) || !MassTrafficSettings->TrafficLaneFilter.Pass(LaneTags))
			{
				continue;
			}

			FZoneGraphLaneLocation LaneLocation;
			float LaneDistanceSqr = 0.0f;
			if (!ZoneGraphSubsystem->FindNearestLocationOnLane(LaneHandle, SearchBounds, LaneLocation, LaneDistanceSqr) || !LaneLocation.IsValid())
			{
				continue;
			}

			const FVector LaneDirection = LaneLocation.Direction.GetSafeNormal2D();
			const float DirectionDot = DirectionToTarget.IsNearlyZero() || LaneDirection.IsNearlyZero()
				? 0.25f
				: FVector::DotProduct(LaneDirection, DirectionToTarget);
			const float LanePenalty =
				FMath::Sqrt(LaneDistanceSqr) * 0.35f +
				static_cast<float>(TrafficLaneData->NumVehiclesOnLane) * OccupancyPenalty +
				static_cast<float>(TrafficLaneData->NumReservedVehiclesOnLane) * ReservedPenalty +
				FMath::Max(0.0f, -DirectionDot) * WrongDirectionPenalty +
				FMath::Max(0.0f, 1200.0f - TrafficLaneData->SpaceAvailable) * 0.08f;
			BestLanePenalty = FMath::Min(BestLanePenalty, LanePenalty);
		}

		return BestLanePenalty == TNumericLimits<float>::Max() ? 3000.0f : BestLanePenalty;
	};

	ACitySampleVehicleBase* BestVehicle = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	float BestDistance = 0.0f;

	for (TActorIterator<ACitySampleVehicleBase> It(World); It; ++It)
	{
		ACitySampleVehicleBase* Vehicle = *It;
		if (!IsValid(Vehicle) || Vehicle == TargetActor || Vehicle->IsPossessedByPlayer())
		{
			continue;
		}

		if (!IsPotentialPoliceVehicle(Vehicle))
		{
			continue;
		}

		if (UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = World->GetSubsystem<UPoliceVehiclePoolSubsystem>())
		{
			if (VehiclePoolSubsystem->IsPoolVehicle(Vehicle))
			{
				continue;
			}
		}

		if (IsVehiclePendingRetireCleanup(Vehicle))
		{
			AppendDebugLog(FString::Printf(
				TEXT("ClaimSkippedPendingRetireCleanup mode=%s vehicle=%s"),
				bNearbyPriority ? TEXT("Nearby") : TEXT("Scheduled"),
				*GetNameSafe(Vehicle)));
			continue;
		}

		FString RetireReason;
		if (IsVehicleRetiredForResponse(Vehicle, RetireReason))
		{
			AppendDebugLog(FString::Printf(
				TEXT("ClaimSkippedRetired vehicle=%s reason=%s"),
				*GetNameSafe(Vehicle),
				*RetireReason));
			continue;
		}

		bool bAlreadyActive = false;
		for (const FPolicePursuitV2ActiveUnit& ActiveUnit : ActiveUnits)
		{
			if (ActiveUnit.Vehicle.Get() == Vehicle)
			{
				bAlreadyActive = true;
				break;
			}
		}
		if (bAlreadyActive)
		{
			continue;
		}

		const FMassEntityHandle CandidateEntityHandle = MassActorSubsystem
			? MassActorSubsystem->GetEntityHandleFromActor(Vehicle)
			: FMassEntityHandle();
		FString ClaimCooldownReason;
		if (IsMassClaimCoolingDown(Vehicle, CandidateEntityHandle, ClaimCooldownReason))
		{
			AppendDebugLog(FString::Printf(
				TEXT("ClaimSkippedCooldown mode=%s vehicle=%s reason=%s entity=%d:%d"),
				bNearbyPriority ? TEXT("Nearby") : TEXT("Scheduled"),
				*GetNameSafe(Vehicle),
				*ClaimCooldownReason,
				CandidateEntityHandle.Index,
				CandidateEntityHandle.SerialNumber));
			continue;
		}

		const float Distance = FVector::Dist2D(Vehicle->GetActorLocation(), TargetLocation);
		if (bUseDistanceLimit && Distance > MaxClaimDistanceCm)
		{
			continue;
		}

		FPoliceVehicleSpawnValidationResult ClaimValidation;
		if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
			World,
			Vehicle,
			Vehicle->GetActorTransform(),
			bNearbyPriority ? TEXT("NearbyMassClaim") : TEXT("MassClaim"),
			0,
			TargetActor,
			ClaimValidation))
		{
			AppendDebugLog(FString::Printf(
				TEXT("ClaimCandidateRejected mode=%s vehicle=%s reason=%s actor=%s component=%s loc=%s"),
				bNearbyPriority ? TEXT("Nearby") : TEXT("Scheduled"),
				*GetNameSafe(Vehicle),
				*ClaimValidation.RejectionReason,
				*ClaimValidation.BlockingActorName,
				*ClaimValidation.BlockingComponentName,
				*Vehicle->GetActorLocation().ToCompactString()));
			MarkMassClaimCooldownForVehicle(
				Vehicle,
				CandidateEntityHandle,
				FString::Printf(TEXT("ValidationRejected:%s"), *ClaimValidation.RejectionReason),
				CurrentTimeSeconds);
			continue;
		}

		const float LanePenalty = ComputeClaimLanePenalty(Vehicle);
		const float LanePenaltyWeight = bNearbyPriority ? 0.35f : 1.0f;
		const float Score = Distance + LanePenalty * LanePenaltyWeight;
		if (Score < BestScore)
		{
			BestScore = Score;
			BestDistance = Distance;
			BestVehicle = Vehicle;
		}
	}

	if (BestVehicle)
	{
		AppendDebugLog(FString::Printf(
			TEXT("ClaimCandidate mode=%s vehicle=%s dist=%.0f score=%.0f radius=%.0f"),
			bNearbyPriority ? TEXT("Nearby") : TEXT("Scheduled"),
			*GetNameSafe(BestVehicle),
			BestDistance,
			BestScore,
			MaxClaimDistanceCm));
	}
	else if (bNearbyPriority)
	{
		AppendDebugLog(FString::Printf(
			TEXT("ClaimCandidateNone mode=Nearby radius=%.0f activeUnits=%d"),
			MaxClaimDistanceCm,
			ActiveUnits.Num()));
	}

	return BestVehicle;
}

ACitySampleVehicleBase* UPoliceResponseDirectorSubsystem::SpawnPoliceVehicle(
	const float,
	FPolicePursuitV2SpawnLaneGraphInfo* OutLaneGraphInfo)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || !GetWorld() || !ActiveTargetActor.IsValid())
	{
		return nullptr;
	}

	const UPoliceWantedResponseProfile* WantedProfile = Settings->ResolveWantedResponseProfile();
	const FPoliceWantedLevelResponseRule Rule = WantedProfile
		? WantedProfile->GetRuleForWantedLevel(ActiveWantedLevel)
		: FPoliceWantedLevelResponseRule();

	TSubclassOf<ACitySampleVehicleBase> VehicleClass = ResolvePoliceVehicleClass();
	if (!VehicleClass)
	{
		AppendDebugLog(TEXT("SpawnFailed reason=MissingDefaultPoliceVehicleClass"));
		return nullptr;
	}

	FTransform SpawnTransform;
	if (!FindSpawnTransform(ActiveTargetActor.Get(), Rule.SpawnDistance, Rule.SpawnDistanceJitter, SpawnTransform, OutLaneGraphInfo, FName(TEXT("Spawn"))))
	{
		AppendDebugLog(TEXT("SpawnFailed reason=NoSafeTransform"));
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
	ACitySampleVehicleBase* SpawnedVehicle = GetWorld()->SpawnActorDeferred<ACitySampleVehicleBase>(
		VehicleClass,
		SpawnTransform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
	if (!SpawnedVehicle)
	{
		AppendDebugLog(TEXT("SpawnFailed reason=SpawnCollisionRejected"));
		return nullptr;
	}

	SpawnedVehicle->BeginPoliceVehiclePhysicsDebugActivation(TEXT("DirectSpawnDeferred"));
	SpawnedVehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL FinishSpawningActor"),
		FString::Printf(TEXT("spawnTransformLoc=%s spawnTransformRot=%s"), *FormatPoliceV2PhysicsVector(SpawnTransform.GetLocation()), *FormatPoliceV2PhysicsRotator(SpawnTransform.Rotator())));
	UGameplayStatics::FinishSpawningActor(SpawnedVehicle, SpawnTransform);
	SpawnedVehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterFinishSpawningActor"), TEXT("DirectSpawnDeferred"));

	FPoliceVehicleSpawnValidationResult FinalSpawnValidation;
	if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
		GetWorld(),
		SpawnedVehicle,
		SpawnedVehicle->GetActorTransform(),
		TEXT("Spawn"),
		0,
		ActiveTargetActor.Get(),
		FinalSpawnValidation))
	{
		AppendDebugLog(FString::Printf(
			TEXT("SpawnFailed reason=FinalValidationRejected vehicle=%s detail=%s actor=%s component=%s"),
			*GetNameSafe(SpawnedVehicle),
			*FinalSpawnValidation.RejectionReason,
			*FinalSpawnValidation.BlockingActorName,
			*FinalSpawnValidation.BlockingComponentName));
		SpawnedVehicle->Destroy();
		return nullptr;
	}

	AppendDebugLog(FString::Printf(
		TEXT("SpawnDirect class=%s vehicle=%s loc=%s"),
		*GetPathNameSafe(VehicleClass),
		*GetNameSafe(SpawnedVehicle),
		*SpawnedVehicle->GetActorLocation().ToCompactString()));

	return SpawnedVehicle;
}

bool UPoliceResponseDirectorSubsystem::IsPotentialPoliceVehicle(ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return false;
	}

	if (const UPoliceVehicleAgentComponent* ExistingAgent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>())
	{
		return ExistingAgent->IsPoliceVehicle();
	}

	const UClass* VehicleClass = Vehicle->GetClass();
	const TSubclassOf<ACitySampleVehicleBase> ConfiguredClass = ResolvePoliceVehicleClass();
	if (ConfiguredClass && VehicleClass && Vehicle->IsA(ConfiguredClass))
	{
		return true;
	}

	const FString VehicleName = Vehicle->GetName();
	const FString ClassName = VehicleClass ? VehicleClass->GetName() : FString();
	return VehicleName.Contains(TEXT("Police")) ||
		ClassName.Contains(TEXT("Police")) ||
		VehicleName.Contains(TEXT("vehCar_vehicle13")) ||
		ClassName.Contains(TEXT("vehCar_vehicle13"));
}

bool UPoliceResponseDirectorSubsystem::DetachVehicleFromMassTraffic(
	ACitySampleVehicleBase* Vehicle,
	FPolicePursuitV2MassTrafficClaimState* OutClaimState) const
{
	if (!IsValid(Vehicle) || !GetWorld())
	{
		return false;
	}

	UMassActorSubsystem* MassActorSubsystem = UWorld::GetSubsystem<UMassActorSubsystem>(GetWorld());
	UMassEntitySubsystem* MassEntitySubsystem = UWorld::GetSubsystem<UMassEntitySubsystem>(GetWorld());
	if (!MassActorSubsystem || !MassEntitySubsystem)
	{
		AppendDebugLog(FString::Printf(TEXT("MassDetach skipped vehicle=%s reason=NoMassSubsystem"), *GetNameSafe(Vehicle)));
		return false;
	}

	const FMassEntityHandle EntityHandle = MassActorSubsystem->GetEntityHandleFromActor(Vehicle);
	if (!EntityHandle.IsValid())
	{
		AppendDebugLog(FString::Printf(TEXT("MassDetach skipped vehicle=%s reason=NoEntity"), *GetNameSafe(Vehicle)));
		return false;
	}

	FMassEntityManager& EntityManager = MassEntitySubsystem->GetMutableEntityManager();
	if (!EntityManager.IsEntityValid(EntityHandle))
	{
		AppendDebugLog(FString::Printf(TEXT("MassDetach skipped vehicle=%s reason=InvalidEntity"), *GetNameSafe(Vehicle)));
		return false;
	}

	const FMassEntityView EntityView(EntityManager, EntityHandle);
	const bool bHadTrafficTag = EntityView.HasTag<FMassTrafficVehicleTag>();
	const bool bHadParkedTag = EntityView.HasTag<FMassTrafficParkedVehicleTag>();
	const bool bHadDisturbedTag = EntityView.HasTag<FMassTrafficDisturbedVehicleTag>();
	const bool bHadPlayerVehicleTag = EntityView.HasTag<FMassTrafficPlayerVehicleTag>();
	const bool bHadRecyclableTag = EntityView.HasTag<FMassTrafficRecyclableVehicleTag>();
	const bool bDetachedFromMassTraffic =
		bHadTrafficTag ||
		bHadParkedTag ||
		bHadDisturbedTag ||
		bHadPlayerVehicleTag ||
		bHadRecyclableTag;

	FMassTrafficVehicleControlFragment* TrafficControlFragment =
		EntityManager.GetFragmentDataPtr<FMassTrafficVehicleControlFragment>(EntityHandle);
	FMassTrafficPIDVehicleControlFragment* PIDVehicleControlFragment =
		EntityManager.GetFragmentDataPtr<FMassTrafficPIDVehicleControlFragment>(EntityHandle);
	const FMassZoneGraphLaneLocationFragment* LaneLocationFragment =
		EntityManager.GetFragmentDataPtr<FMassZoneGraphLaneLocationFragment>(EntityHandle);
	if (TrafficControlFragment || PIDVehicleControlFragment)
	{
		FString NextLaneDebug = TEXT("None");
		bool bNextLaneIntersection = false;
		bool bNextLaneOpen = false;
		bool bNextLaneReady = false;
		int32 ReservedBefore = -1;
		float LaneRemaining = -1.0f;
		float TrafficSpeed = 0.0f;
		bool bWasCantStopAtLaneExit = false;

		if (TrafficControlFragment)
		{
			TrafficSpeed = TrafficControlFragment->Speed;
			bWasCantStopAtLaneExit = TrafficControlFragment->bCantStopAtLaneExit;
			if (TrafficControlFragment->NextLane)
			{
				FZoneGraphTrafficLaneData* NextLane = TrafficControlFragment->NextLane;
				NextLaneDebug = NextLane->LaneHandle.ToString();
				bNextLaneIntersection = NextLane->ConstData.bIsIntersectionLane;
				bNextLaneOpen = NextLane->bIsOpen;
				bNextLaneReady = NextLane->bIsVehicleReadyToUseLane;
				ReservedBefore = static_cast<int32>(NextLane->NumReservedVehiclesOnLane);
				if (bWasCantStopAtLaneExit && NextLane->NumReservedVehiclesOnLane > 0)
				{
					--NextLane->NumReservedVehiclesOnLane;
				}
			}

			if (LaneLocationFragment)
			{
				LaneRemaining = LaneLocationFragment->LaneLength - LaneLocationFragment->DistanceAlongLane;
			}

			TrafficControlFragment->ChooseNextLanePreference = EMassTrafficChooseNextLanePreference::ChooseAnyNextLane;
			TrafficControlFragment->bCantStopAtLaneExit = false;
			TrafficControlFragment->bPoliceYieldActive = false;
			TrafficControlFragment->PoliceYieldUntilTimeSeconds = -1000.0f;
			TrafficControlFragment->PoliceYieldMaxSpeed = 0.0f;
			TrafficControlFragment->PoliceYieldLateralOffset = 0.0f;
		}

		if (PIDVehicleControlFragment)
		{
			PIDVehicleControlFragment->ThrottleAndBrakeController = FMassTrafficPIDController();
			PIDVehicleControlFragment->SteeringController = FMassTrafficPIDController();
			PIDVehicleControlFragment->Throttle = 0.0f;
			PIDVehicleControlFragment->Brake = 0.0f;
			PIDVehicleControlFragment->Steering = 0.0f;
			PIDVehicleControlFragment->bHandbrake = false;
		}

		AppendDebugLog(FString::Printf(
			TEXT("MassClaimDetachTrafficControl vehicle=%s entity=%d:%d nextLane=%s nextIntersection=%d nextOpen=%d nextReady=%d laneRemaining=%.0f trafficSpeed=%.1f actorSpeed=%.1f cantStopBefore=%d reservedBefore=%d pid=%d"),
			*GetNameSafe(Vehicle),
			EntityHandle.Index,
			EntityHandle.SerialNumber,
			*NextLaneDebug,
			bNextLaneIntersection ? 1 : 0,
			bNextLaneOpen ? 1 : 0,
			bNextLaneReady ? 1 : 0,
			LaneRemaining,
			TrafficSpeed,
			Vehicle->GetVelocity().Size2D(),
			bWasCantStopAtLaneExit ? 1 : 0,
			ReservedBefore,
			PIDVehicleControlFragment ? 1 : 0));
	}

	if (OutClaimState)
	{
		OutClaimState->EntityHandle = EntityHandle;
		OutClaimState->bDetachedFromMassTraffic = bDetachedFromMassTraffic;
		OutClaimState->bHadTrafficTag = bHadTrafficTag;
		OutClaimState->bHadParkedTag = bHadParkedTag;
		OutClaimState->bHadDisturbedTag = bHadDisturbedTag;
		OutClaimState->bHadPlayerVehicleTag = bHadPlayerVehicleTag;
		OutClaimState->bHadRecyclableTag = bHadRecyclableTag;
	}

	if (bHadTrafficTag)
	{
		EntityManager.RemoveTagFromEntity(EntityHandle, FMassTrafficVehicleTag::StaticStruct());
	}
	if (bHadParkedTag)
	{
		EntityManager.RemoveTagFromEntity(EntityHandle, FMassTrafficParkedVehicleTag::StaticStruct());
	}
	if (bHadDisturbedTag)
	{
		EntityManager.RemoveTagFromEntity(EntityHandle, FMassTrafficDisturbedVehicleTag::StaticStruct());
	}
	if (bHadPlayerVehicleTag)
	{
		EntityManager.RemoveTagFromEntity(EntityHandle, FMassTrafficPlayerVehicleTag::StaticStruct());
	}
	if (bHadRecyclableTag)
	{
		EntityManager.RemoveTagFromEntity(EntityHandle, FMassTrafficRecyclableVehicleTag::StaticStruct());
	}

	AppendDebugLog(FString::Printf(
		TEXT("MassClaimDetachTags vehicle=%s entity=%d:%d traffic=%d parked=%d disturbed=%d player=%d recyclable=%d"),
		*GetNameSafe(Vehicle),
		EntityHandle.Index,
		EntityHandle.SerialNumber,
		bHadTrafficTag ? 1 : 0,
		bHadParkedTag ? 1 : 0,
		bHadDisturbedTag ? 1 : 0,
		bHadPlayerVehicleTag ? 1 : 0,
		bHadRecyclableTag ? 1 : 0));

	return bDetachedFromMassTraffic;
}

bool UPoliceResponseDirectorSubsystem::RestoreClaimedMassTrafficVehicle(
	const FPolicePursuitV2ActiveUnit& Unit,
	const FString& Reason) const
{
	ACitySampleVehicleBase* Vehicle = Unit.Vehicle.Get();
	const FPolicePursuitV2MassTrafficClaimState& ClaimState = Unit.MassTrafficClaimState;
	if (!ClaimState.bDetachedFromMassTraffic || !IsValid(Vehicle) || !GetWorld())
	{
		return false;
	}

	UMassActorSubsystem* MassActorSubsystem = UWorld::GetSubsystem<UMassActorSubsystem>(GetWorld());
	UMassEntitySubsystem* MassEntitySubsystem = UWorld::GetSubsystem<UMassEntitySubsystem>(GetWorld());
	if (!MassActorSubsystem || !MassEntitySubsystem)
	{
		AppendDebugLog(FString::Printf(
			TEXT("MassClaimRestoreFailed vehicle=%s reason=%s failure=NoMassSubsystem"),
			*GetNameSafe(Vehicle),
			*Reason));
		Vehicle->SetLifeSpan(0.1f);
		return false;
	}

	const FMassEntityHandle CurrentEntityHandle = MassActorSubsystem->GetEntityHandleFromActor(Vehicle);
	FMassEntityManager& EntityManager = MassEntitySubsystem->GetMutableEntityManager();
	if (!CurrentEntityHandle.IsSet() ||
		CurrentEntityHandle != ClaimState.EntityHandle ||
		!EntityManager.IsEntityValid(ClaimState.EntityHandle))
	{
		AppendDebugLog(FString::Printf(
			TEXT("MassClaimRestoreFailed vehicle=%s reason=%s failure=InvalidOrChangedEntity original=%d:%d current=%d:%d"),
			*GetNameSafe(Vehicle),
			*Reason,
			ClaimState.EntityHandle.Index,
			ClaimState.EntityHandle.SerialNumber,
			CurrentEntityHandle.Index,
			CurrentEntityHandle.SerialNumber));
		Vehicle->SetLifeSpan(0.1f);
		return false;
	}

	const FMassEntityView EntityView(EntityManager, ClaimState.EntityHandle);
	const bool bHasTrafficTag = EntityView.HasTag<FMassTrafficVehicleTag>();
	const bool bHasParkedTag = EntityView.HasTag<FMassTrafficParkedVehicleTag>();
	const bool bHasDisturbedTag = EntityView.HasTag<FMassTrafficDisturbedVehicleTag>();
	const bool bHasPlayerVehicleTag = EntityView.HasTag<FMassTrafficPlayerVehicleTag>();
	const bool bHasRecyclableTag = EntityView.HasTag<FMassTrafficRecyclableVehicleTag>();

	if (ClaimState.bHadTrafficTag && !bHasTrafficTag)
	{
		EntityManager.AddTagToEntity(ClaimState.EntityHandle, FMassTrafficVehicleTag::StaticStruct());
	}
	if (ClaimState.bHadParkedTag && !bHasParkedTag)
	{
		EntityManager.AddTagToEntity(ClaimState.EntityHandle, FMassTrafficParkedVehicleTag::StaticStruct());
	}
	if (ClaimState.bHadDisturbedTag && !bHasDisturbedTag)
	{
		EntityManager.AddTagToEntity(ClaimState.EntityHandle, FMassTrafficDisturbedVehicleTag::StaticStruct());
	}
	if (ClaimState.bHadPlayerVehicleTag && !bHasPlayerVehicleTag)
	{
		EntityManager.AddTagToEntity(ClaimState.EntityHandle, FMassTrafficPlayerVehicleTag::StaticStruct());
	}
	if (ClaimState.bHadRecyclableTag && !bHasRecyclableTag)
	{
		EntityManager.AddTagToEntity(ClaimState.EntityHandle, FMassTrafficRecyclableVehicleTag::StaticStruct());
	}

	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->SetLifeSpan(0.0f);
	AppendDebugLog(FString::Printf(
		TEXT("MassClaimRestore vehicle=%s reason=%s entity=%d:%d traffic=%d parked=%d disturbed=%d player=%d recyclable=%d"),
		*GetNameSafe(Vehicle),
		*Reason,
		ClaimState.EntityHandle.Index,
		ClaimState.EntityHandle.SerialNumber,
		ClaimState.bHadTrafficTag ? 1 : 0,
		ClaimState.bHadParkedTag ? 1 : 0,
		ClaimState.bHadDisturbedTag ? 1 : 0,
		ClaimState.bHadPlayerVehicleTag ? 1 : 0,
		ClaimState.bHadRecyclableTag ? 1 : 0));
	return true;
}

void UPoliceResponseDirectorSubsystem::PruneMassClaimCooldowns(const float CurrentTimeSeconds)
{
	for (int32 Index = RecentMassClaimCooldowns.Num() - 1; Index >= 0; --Index)
	{
		const FPolicePursuitV2MassClaimCooldown& Cooldown = RecentMassClaimCooldowns[Index];
		if (Cooldown.ExpireTimeSeconds <= CurrentTimeSeconds || (!Cooldown.Vehicle.IsValid() && !Cooldown.EntityHandle.IsSet()))
		{
			RecentMassClaimCooldowns.RemoveAtSwap(Index);
		}
	}
}

void UPoliceResponseDirectorSubsystem::MarkMassClaimCooldownForVehicle(
	ACitySampleVehicleBase* Vehicle,
	const FMassEntityHandle& EntityHandle,
	const FString& Reason,
	const float CurrentTimeSeconds)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const float CooldownSeconds = Settings ? FMath::Max(0.0f, Settings->MassClaimRetryCooldownSeconds) : 12.0f;
	if (!IsValid(Vehicle) || CooldownSeconds <= 0.0f)
	{
		return;
	}

	PruneMassClaimCooldowns(CurrentTimeSeconds);
	const float ExpireTimeSeconds = CurrentTimeSeconds + CooldownSeconds;
	for (FPolicePursuitV2MassClaimCooldown& Cooldown : RecentMassClaimCooldowns)
	{
		if (Cooldown.Vehicle.Get() == Vehicle || (EntityHandle.IsSet() && Cooldown.EntityHandle == EntityHandle))
		{
			Cooldown.Vehicle = Vehicle;
			Cooldown.EntityHandle = EntityHandle;
			Cooldown.ExpireTimeSeconds = ExpireTimeSeconds;
			Cooldown.Reason = Reason;
			AppendDebugLog(FString::Printf(
				TEXT("MassClaimCooldownRefresh vehicle=%s reason=%s expire=%.2f entity=%d:%d"),
				*GetNameSafe(Vehicle),
				*Reason,
				ExpireTimeSeconds,
				EntityHandle.Index,
				EntityHandle.SerialNumber));
			return;
		}
	}

	FPolicePursuitV2MassClaimCooldown& NewCooldown = RecentMassClaimCooldowns.AddDefaulted_GetRef();
	NewCooldown.Vehicle = Vehicle;
	NewCooldown.EntityHandle = EntityHandle;
	NewCooldown.ExpireTimeSeconds = ExpireTimeSeconds;
	NewCooldown.Reason = Reason;
	AppendDebugLog(FString::Printf(
		TEXT("MassClaimCooldownAdd vehicle=%s reason=%s expire=%.2f entity=%d:%d"),
		*GetNameSafe(Vehicle),
		*Reason,
		ExpireTimeSeconds,
		EntityHandle.Index,
		EntityHandle.SerialNumber));
}

void UPoliceResponseDirectorSubsystem::MarkMassClaimCooldown(
	const FPolicePursuitV2ActiveUnit& Unit,
	const FString& Reason,
	const float CurrentTimeSeconds)
{
	MarkMassClaimCooldownForVehicle(
		Unit.Vehicle.Get(),
		Unit.MassTrafficClaimState.EntityHandle,
		Reason,
		CurrentTimeSeconds);
}

bool UPoliceResponseDirectorSubsystem::IsMassClaimCoolingDown(
	const ACitySampleVehicleBase* Vehicle,
	const FMassEntityHandle& EntityHandle,
	FString& OutReason) const
{
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (const FPolicePursuitV2MassClaimCooldown& Cooldown : RecentMassClaimCooldowns)
	{
		if (Cooldown.ExpireTimeSeconds <= CurrentTimeSeconds)
		{
			continue;
		}

		if (Cooldown.Vehicle.Get() == Vehicle || (EntityHandle.IsSet() && Cooldown.EntityHandle == EntityHandle))
		{
			OutReason = FString::Printf(TEXT("%s remaining=%.2f"), *Cooldown.Reason, Cooldown.ExpireTimeSeconds - CurrentTimeSeconds);
			return true;
		}
	}

	return false;
}

void UPoliceResponseDirectorSubsystem::PrunePendingRetireCleanupVehicles()
{
	for (int32 Index = PendingRetireCleanupVehicles.Num() - 1; Index >= 0; --Index)
	{
		const ACitySampleVehicleBase* Vehicle = PendingRetireCleanupVehicles[Index].Vehicle.Get();
		if (!IsValid(Vehicle) || Vehicle->IsActorBeingDestroyed())
		{
			PendingRetireCleanupVehicles.RemoveAtSwap(Index);
		}
	}
}

bool UPoliceResponseDirectorSubsystem::IsVehiclePendingRetireCleanup(const ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return false;
	}

	for (const FPolicePursuitV2PendingRetireVehicle& PendingVehicle : PendingRetireCleanupVehicles)
	{
		if (PendingVehicle.Vehicle.Get() == Vehicle)
		{
			return true;
		}
	}

	return false;
}

void UPoliceResponseDirectorSubsystem::MarkVehiclePendingRetireCleanup(ACitySampleVehicleBase* Vehicle, const FString& Reason)
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	for (FPolicePursuitV2PendingRetireVehicle& PendingVehicle : PendingRetireCleanupVehicles)
	{
		if (PendingVehicle.Vehicle.Get() == Vehicle)
		{
			PendingVehicle.Reason = Reason;
			return;
		}
	}

	FPolicePursuitV2PendingRetireVehicle& PendingVehicle = PendingRetireCleanupVehicles.AddDefaulted_GetRef();
	PendingVehicle.Vehicle = Vehicle;
	PendingVehicle.Reason = Reason;
}

bool UPoliceResponseDirectorSubsystem::TryTriggerVehicleRetireDissolve(ACitySampleVehicleBase* Vehicle, FString& OutFunctionName) const
{
	OutFunctionName = TEXT("none");
	if (!IsValid(Vehicle))
	{
		return false;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const UPoliceVehiclePoolProfile* PoolProfile = Settings ? Settings->ResolveVehiclePoolProfile() : nullptr;
	if (!PoolProfile || !PoolProfile->bUseVisualRetireForDisabledVehicles)
	{
		return false;
	}

	for (const FName FunctionName : PoolProfile->VisualRetireFunctionNames)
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
			AppendDebugLog(FString::Printf(
				TEXT("DeadOfficerRetireDissolveFunctionSkipped vehicle=%s function=%s reason=HasParameters"),
				*GetNameSafe(Vehicle),
				*OutFunctionName));
			continue;
		}

		Vehicle->ProcessEvent(Function, nullptr);
		return true;
	}

	return false;
}

void UPoliceResponseDirectorSubsystem::DisableDeadOfficerVehicleForCleanup(
	ACitySampleVehicleBase* Vehicle,
	const FString& Reason,
	const float CleanupDelaySeconds,
	const FString& Source)
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	MarkVehiclePendingRetireCleanup(Vehicle, Reason);
	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->SetLifeSpan(0.0f);
	Vehicle->SetCanBeDamaged(false);
	Vehicle->SetActorTickEnabled(true);
	Vehicle->SetActorEnableCollision(false);
	SuppressVehicleInteractionCamera(Vehicle);

	if (UChaosWheeledVehicleMovementComponent* MovementComponent = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		MovementComponent->SetThrottleInput(0.0f);
		MovementComponent->SetBrakeInput(1.0f);
		MovementComponent->SetHandbrakeInput(true);
		MovementComponent->StopMovementImmediately();
	}

	const float InitialDelaySeconds = FMath::Max(0.0f, CleanupDelaySeconds);
	AppendDebugLog(FString::Printf(
		TEXT("DeadOfficerVehicleCleanupPending vehicle=%s reason=%s source=%s delay=%.2f"),
		*GetNameSafe(Vehicle),
		*Reason,
		*Source,
		InitialDelaySeconds));

	TWeakObjectPtr<ACitySampleVehicleBase> WeakVehicle = Vehicle;
	FTimerDelegate StartDissolveDelegate = FTimerDelegate::CreateWeakLambda(
		this,
		[this, WeakVehicle, Reason]()
		{
			ACitySampleVehicleBase* VehicleForDissolve = WeakVehicle.Get();
			if (!IsValid(VehicleForDissolve))
			{
				return;
			}

			FString TriggeredFunctionName;
			const bool bTriggeredDissolve = TryTriggerVehicleRetireDissolve(VehicleForDissolve, TriggeredFunctionName);
			const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
			const UPoliceVehiclePoolProfile* PoolProfile = Settings ? Settings->ResolveVehiclePoolProfile() : nullptr;
			const float VisualDelaySeconds = bTriggeredDissolve && PoolProfile
				? FMath::Max(0.0f, PoolProfile->VisualRetireDelaySeconds)
				: 0.0f;

			AppendDebugLog(FString::Printf(
				TEXT("DeadOfficerVehicleDissolveStart vehicle=%s reason=%s triggered=%d function=%s delay=%.2f"),
				*GetNameSafe(VehicleForDissolve),
				*Reason,
				bTriggeredDissolve ? 1 : 0,
				*TriggeredFunctionName,
				VisualDelaySeconds));

			if (!GetWorld() || VisualDelaySeconds <= KINDA_SMALL_NUMBER)
			{
				FinishDeadOfficerVehicleCleanup(WeakVehicle, Reason, bTriggeredDissolve, TriggeredFunctionName);
				return;
			}

			FTimerHandle FinishHandle;
			GetWorld()->GetTimerManager().SetTimer(
				FinishHandle,
				FTimerDelegate::CreateWeakLambda(
					this,
					[this, WeakVehicle, Reason, bTriggeredDissolve, TriggeredFunctionName]()
					{
						FinishDeadOfficerVehicleCleanup(WeakVehicle, Reason, bTriggeredDissolve, TriggeredFunctionName);
					}),
				VisualDelaySeconds,
				false);
		});

	if (!GetWorld() || InitialDelaySeconds <= KINDA_SMALL_NUMBER)
	{
		StartDissolveDelegate.ExecuteIfBound();
		return;
	}

	FTimerHandle StartHandle;
	GetWorld()->GetTimerManager().SetTimer(StartHandle, StartDissolveDelegate, InitialDelaySeconds, false);
}

void UPoliceResponseDirectorSubsystem::FinishDeadOfficerVehicleCleanup(
	TWeakObjectPtr<ACitySampleVehicleBase> Vehicle,
	const FString Reason,
	const bool bTriggeredDissolve,
	const FString TriggeredFunctionName)
{
	ACitySampleVehicleBase* VehicleForCleanup = Vehicle.Get();
	if (!IsValid(VehicleForCleanup))
	{
		return;
	}

	VehicleForCleanup->ResetPolicePursuitVehicleInputs();
	VehicleForCleanup->SetCanBeDamaged(false);
	VehicleForCleanup->SetActorEnableCollision(false);
	VehicleForCleanup->SetActorHiddenInGame(true);
	VehicleForCleanup->SetActorTickEnabled(false);
	VehicleForCleanup->SetLifeSpan(0.10f);

	AppendDebugLog(FString::Printf(
		TEXT("DeadOfficerVehicleCleanupComplete vehicle=%s reason=%s triggered=%d function=%s"),
		*GetNameSafe(VehicleForCleanup),
		*Reason,
		bTriggeredDissolve ? 1 : 0,
		*TriggeredFunctionName));
}

bool UPoliceResponseDirectorSubsystem::PrepareVehicleForPoliceControl(ACitySampleVehicleBase* Vehicle, const bool bSpawnedByDirector) const
{
	if (!IsValid(Vehicle))
	{
		return false;
	}

	FPoliceVehicleSpawnValidationResult InitialValidation;
	if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
		GetWorld(),
		Vehicle,
		Vehicle->GetActorTransform(),
		bSpawnedByDirector ? TEXT("SpawnActivation") : TEXT("MassClaimActivation"),
		0,
		ActiveTargetActor.Get(),
		InitialValidation))
	{
		AppendDebugLog(FString::Printf(
			TEXT("PreparePoliceControlRejected phase=BeforeStabilize vehicle=%s spawned=%d reason=%s actor=%s component=%s"),
			*GetNameSafe(Vehicle),
			bSpawnedByDirector ? 1 : 0,
			*InitialValidation.RejectionReason,
			*InitialValidation.BlockingActorName,
			*InitialValidation.BlockingComponentName));
		return false;
	}

	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("PHYSICS_STABILIZE_BEGIN"),
		FString::Printf(TEXT("function=PrepareVehicleForPoliceControl spawned=%d"), bSpawnedByDirector ? 1 : 0));
	const FTransform FinalTransform = Vehicle->GetActorTransform();
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("TELEPORT_TO_FINAL_TRANSFORM"),
		FString::Printf(
			TEXT("function=PrepareVehicleForPoliceControl loc=%s rot=%s teleport=TeleportPhysics"),
			*FinalTransform.GetLocation().ToCompactString(),
			*FinalTransform.Rotator().ToCompactString()));
	Vehicle->SetActorTransform(FinalTransform, false, nullptr, ETeleportType::TeleportPhysics);

	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("CALL SetActorEnableCollision"),
		FString::Printf(
			TEXT("function=PrepareVehicleForPoliceControl value=1 spawned=%d before=%d"),
			bSpawnedByDirector ? 1 : 0,
			Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorEnableCollision(true);
	Vehicle->LogPoliceVehiclePhysicsDebugEvent(
		TEXT("AFTER SetActorEnableCollision"),
		FString::Printf(
			TEXT("function=PrepareVehicleForPoliceControl value=1 after=%d"),
			Vehicle->GetActorEnableCollision() ? 1 : 0));
	Vehicle->SetActorTickEnabled(true);
	Vehicle->ResetPolicePursuitVehicleInputs();

	if (UChaosWheeledVehicleMovementComponent* MovementComponent = Cast<UChaosWheeledVehicleMovementComponent>(Vehicle->GetVehicleMovementComponent()))
	{
		MovementComponent->SetParked(false);
		MovementComponent->SetRequiresControllerForInputs(false);
		MovementComponent->SetUseAutomaticGears(true);
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("STOP_MOVEMENT_BEFORE_RESET"),
			TEXT("function=PrepareVehicleForPoliceControl movement=ChaosWheeled"));
		MovementComponent->StopMovementImmediately();
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("AFTER StopMovementImmediately"),
			TEXT("function=PrepareVehicleForPoliceControl movement=ChaosWheeled"));
		Vehicle->ClearPoliceVehicleActivationPhysicsVelocity(TEXT("CLEAR_VELOCITY_BEFORE_RESET"), TEXT("PrepareVehicleForPoliceControl"));
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforePrepareForPoliceControlResetVehicle"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("RESET_VEHICLE_CALLED"),
			TEXT("function=PrepareVehicleForPoliceControl movement=ChaosWheeled possiblePhysicsStateRebuild=1"));
		MovementComponent->ResetVehicle();
		Vehicle->LogPoliceVehiclePhysicsDebugEvent(
			TEXT("AFTER ResetVehicle"),
			TEXT("function=PrepareVehicleForPoliceControl movement=ChaosWheeled"));
		Vehicle->ClearPoliceVehicleActivationPhysicsVelocity(TEXT("CLEAR_VELOCITY_AFTER_RESET"), TEXT("PrepareVehicleForPoliceControl"));
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPrepareForPoliceControlResetVehicle"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));
	}

	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforePrepareForPoliceControlPrepareForGame"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));
	if (Vehicle->Implements<UMassActorPoolableInterface>())
	{
		IMassActorPoolableInterface::Execute_PrepareForGame(Vehicle);
	}
	else
	{
		Vehicle->PrepareForGame_Implementation();
	}
	SuppressVehicleInteractionCamera(Vehicle);
	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPrepareForPoliceControlPrepareForGame"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));

	if (bSpawnedByDirector)
	{
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("BeforeSpawnedVisualAttachmentRepair"), TEXT("DirectSpawn"));
		RepairSpawnedVehicleVisualAttachments(Vehicle);
		Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterSpawnedVisualAttachmentRepair"), TEXT("DirectSpawn"));
	}

	Vehicle->ResetPolicePursuitVehicleInputs();
	Vehicle->LogPoliceVehiclePhysicsDebugSnapshot(TEXT("AfterActivation"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));
	Vehicle->LogPoliceVehicleBodyPartDebugSnapshot(TEXT("AfterPrepareVehicleForPoliceControl"), bSpawnedByDirector ? TEXT("DirectSpawn") : TEXT("MassClaim"));

	FPoliceVehicleSpawnValidationResult FinalValidation;
	if (!UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
		GetWorld(),
		Vehicle,
		Vehicle->GetActorTransform(),
		bSpawnedByDirector ? TEXT("SpawnActivationAfterStabilize") : TEXT("MassClaimActivationAfterStabilize"),
		0,
		ActiveTargetActor.Get(),
		FinalValidation))
	{
		AppendDebugLog(FString::Printf(
			TEXT("PreparePoliceControlRejected phase=AfterStabilize vehicle=%s spawned=%d reason=%s actor=%s component=%s"),
			*GetNameSafe(Vehicle),
			bSpawnedByDirector ? 1 : 0,
			*FinalValidation.RejectionReason,
			*FinalValidation.BlockingActorName,
			*FinalValidation.BlockingComponentName));
		return false;
	}

	AppendDebugLog(FString::Printf(
		TEXT("PreparePoliceControl vehicle=%s spawned=%d mode=%s loc=%s"),
		*GetNameSafe(Vehicle),
		bSpawnedByDirector ? 1 : 0,
		bSpawnedByDirector ? TEXT("DirectSpawnPrepared") : TEXT("ClaimedMassDetach"),
		*Vehicle->GetActorLocation().ToCompactString()));
	return true;
}

void UPoliceResponseDirectorSubsystem::SuppressVehicleInteractionCamera(ACitySampleVehicleBase* Vehicle) const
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

void UPoliceResponseDirectorSubsystem::RepairSpawnedVehicleVisualAttachments(ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return;
	}

	USkeletalMeshComponent* VehicleMesh = Vehicle->GetMesh();
	if (!VehicleMesh)
	{
		AppendDebugLog(FString::Printf(TEXT("VisualAttachRepair skipped vehicle=%s reason=NoVehicleMesh"), *GetNameSafe(Vehicle)));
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
	int32 CheckedCount = 0;
	for (UStaticMeshComponent* Component : StaticMeshComponents)
	{
		if (!IsValid(Component))
		{
			continue;
		}

		const FString ComponentName = Component->GetName();
		FName DesiredSocketName = NAME_None;
		USceneComponent* DesiredParent = ResolveWheelVisualParent(ComponentName, DesiredSocketName);
		if (!DesiredParent)
		{
			continue;
		}

		++CheckedCount;
		const FVector OldWorldLocation = Component->GetComponentLocation();
		const USceneComponent* OldParent = Component->GetAttachParent();
		const FName OldSocketName = Component->GetAttachSocketName();
		const float DistanceFromVehicle = FVector::Dist(Component->GetComponentLocation(), Vehicle->GetActorLocation());
		bool bNeedsRepair =
			OldParent != DesiredParent ||
			OldSocketName != DesiredSocketName ||
			DistanceFromVehicle > 1000.0f ||
			Component->IsUsingAbsoluteLocation() ||
			Component->IsUsingAbsoluteRotation() ||
			Component->IsUsingAbsoluteScale();

		Component->SetUsingAbsoluteLocation(false);
		Component->SetUsingAbsoluteRotation(false);
		Component->SetUsingAbsoluteScale(false);

		if (bNeedsRepair)
		{
			const bool bAttachToWheelBone = DesiredParent == VehicleMesh && !DesiredSocketName.IsNone() && VehicleMesh->DoesSocketExist(DesiredSocketName);
			if (DesiredParent == VehicleMesh && !DesiredSocketName.IsNone() && !bAttachToWheelBone)
			{
				AppendDebugLog(FString::Printf(
					TEXT("VisualAttachRepairSocketMissing vehicle=%s component=%s socket=%s"),
					*GetNameSafe(Vehicle),
					*GetNameSafe(Component),
					*DesiredSocketName.ToString()));
			}

			Component->AttachToComponent(
				DesiredParent,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				bAttachToWheelBone ? DesiredSocketName : NAME_None);
			Component->UpdateComponentToWorld();
			Component->SetHiddenInGame(false);
			Component->SetVisibility(true, true);
			++RepairedCount;

			AppendDebugLog(FString::Printf(
				TEXT("VisualAttachRepair vehicle=%s component=%s oldParent=%s oldSocket=%s newParent=%s newSocket=%s oldWorld=%s newWorld=%s rel=%s"),
				*GetNameSafe(Vehicle),
				*GetNameSafe(Component),
				*GetNameSafe(OldParent),
				*OldSocketName.ToString(),
				*GetNameSafe(DesiredParent),
				*DesiredSocketName.ToString(),
				*OldWorldLocation.ToCompactString(),
				*Component->GetComponentLocation().ToCompactString(),
				*Component->GetRelativeLocation().ToCompactString()));
		}
		else
		{
			Component->UpdateComponentToWorld();
		}
	}

	AppendDebugLog(FString::Printf(
		TEXT("VisualAttachRepairSummary vehicle=%s checked=%d repaired=%d"),
		*GetNameSafe(Vehicle),
		CheckedCount,
		RepairedCount));
}

TSubclassOf<ACitySampleVehicleBase> UPoliceResponseDirectorSubsystem::ResolvePoliceVehicleClass() const
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (Settings)
	{
		if (TSubclassOf<ACitySampleVehicleBase> ConfiguredClass = Settings->DefaultPoliceVehicleClass.LoadSynchronous())
		{
			return ConfiguredClass;
		}

		AppendDebugLog(FString::Printf(
			TEXT("VehicleClassConfiguredPathFailed path=%s"),
			*Settings->DefaultPoliceVehicleClass.ToSoftObjectPath().ToString()));
	}

	static const TCHAR* FallbackClassPaths[] =
	{
		TEXT("/Game/Vehicle/vehCar_vehicle13/BP_vehCar_vehicle13_Sandbox.BP_vehCar_vehicle13_Sandbox_C"),
		TEXT("/Game/Vehicle/vehCar_vehicle13/BP_vehCar_vehicle13.BP_vehCar_vehicle13_C")
	};

	for (const TCHAR* FallbackClassPath : FallbackClassPaths)
	{
		if (UClass* LoadedClass = LoadClass<ACitySampleVehicleBase>(nullptr, FallbackClassPath))
		{
			return LoadedClass;
		}
		AppendDebugLog(FString::Printf(TEXT("VehicleClassFallbackPathFailed path=%s"), FallbackClassPath));
	}

	return nullptr;
}

bool UPoliceResponseDirectorSubsystem::FindSpawnTransform(
	AActor* TargetActor,
	const float SpawnDistance,
	const float SpawnDistanceJitter,
	FTransform& OutTransform,
	FPolicePursuitV2SpawnLaneGraphInfo* OutLaneGraphInfo,
	const FName ValidationSource) const
{
	if (!IsValid(TargetActor) || !GetWorld())
	{
		return false;
	}

	if (OutLaneGraphInfo)
	{
		OutLaneGraphInfo->Reset();
	}

	const FVector TargetLocation = TargetActor->GetActorLocation();
	const FVector TargetForward = TargetActor->GetActorForwardVector().GetSafeNormal2D();
	const FVector BaseDirection = TargetForward.IsNearlyZero() ? -FVector::ForwardVector : -TargetForward;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceV2SpawnProbe), false, TargetActor);
	const float SafeSpawnDistance = FMath::Max(1500.0f, SpawnDistance);
	const float SafeJitter = FMath::Max(0.0f, SpawnDistanceJitter);
	const UPolicePursuitV2Settings* PoliceSettings = UPolicePursuitV2Settings::Get();
	const float LaneQueryRadius = PoliceSettings ? FMath::Max(200.0f, PoliceSettings->SpawnTrafficLaneQueryRadiusCm) : 2200.0f;
	const float LaneVerticalTolerance = PoliceSettings ? FMath::Max(0.0f, PoliceSettings->SpawnTrafficLaneVerticalToleranceCm) : 900.0f;
	const float MinTrafficLaneLength = PoliceSettings ? FMath::Max(200.0f, PoliceSettings->SpawnTrafficLaneMinLengthCm) : 1200.0f;
	const float DesiredEndpointPadding = PoliceSettings ? FMath::Max(0.0f, PoliceSettings->SpawnTrafficLaneEndpointPaddingCm) : 450.0f;
	const float MinSpaceAvailable = PoliceSettings ? FMath::Max(0.0f, PoliceSettings->SpawnTrafficLaneMinSpaceAvailableCm) : 800.0f;
	const float LongRangeFallbackRadius = PoliceSettings ? FMath::Max(0.0f, PoliceSettings->SpawnTrafficLaneLongRangeFallbackRadiusCm) : 52000.0f;
	const int32 ValidationRetryBudget = PoliceSettings ? FMath::Clamp(PoliceSettings->PoliceVehicleValidationRetryCount, 1, 64) : 24;
	const FString ValidationSourcePath = ValidationSource.IsNone() ? FString(TEXT("Spawn")) : ValidationSource.ToString();
	int32 ValidationAttemptIndex = 0;

	const auto IsSpawnBlocked = [this, TargetActor, &ValidationSourcePath, &ValidationAttemptIndex](const FTransform& CandidateTransform)
	{
		FPoliceVehicleSpawnValidationResult ValidationResult;
		const bool bValid = UE::CitySample::PoliceV2::ValidatePoliceVehicleActivationTransform(
			GetWorld(),
			nullptr,
			CandidateTransform,
			ValidationSourcePath,
			ValidationAttemptIndex++,
			TargetActor,
			ValidationResult);
		return !bValid;
	};

	const UMassTrafficSettings* MassTrafficSettings = GetDefault<UMassTrafficSettings>();
	UZoneGraphSubsystem* ZoneGraphSubsystem = UWorld::GetSubsystem<UZoneGraphSubsystem>(GetWorld());
	const UMassTrafficSubsystem* MassTrafficSubsystem = GetWorld()->GetSubsystem<UMassTrafficSubsystem>();
	const bool bCanUseMassTrafficLaneSpawn = ZoneGraphSubsystem &&
		MassTrafficSubsystem &&
		MassTrafficSettings &&
		HasConfiguredZoneGraphTagFilter(MassTrafficSettings->TrafficLaneFilter);

	if (bCanUseMassTrafficLaneSpawn)
	{
		const FZoneGraphTagFilter TrafficLaneFilter = MassTrafficSettings->TrafficLaneFilter;
		int32 NumOverlappingLaneHandles = 0;
		int32 NumRegisteredMassTrafficLaneCandidates = 0;
		int32 NumLanesWithoutTrafficData = 0;
		int32 NumLaneTagFailures = 0;
		int32 NumPolicyRejectedLanes = 0;
		int32 NumLaneLocationFailures = 0;
		int32 NumEndpointClampFailures = 0;
		int32 NumDistanceRejectedLanes = 0;
		int32 NumBlockedLaneCandidates = 0;

		struct FPoliceV2LaneSpawnSearchPass
		{
			float DistanceScale = 1.0f;
			float RadiusScale = 1.0f;
			float MinAngleDegrees = -70.0f;
			float MaxAngleDegrees = 70.0f;
			int32 AttemptCount = 12;
			const TCHAR* DebugName = TEXT("rearFan");
		};

		const FPoliceV2LaneSpawnSearchPass SearchPasses[] =
		{
			{ 1.0f, 1.0f, -70.0f, 70.0f, 12, TEXT("rearFan") },
			{ 0.85f, 1.75f, -115.0f, 115.0f, 16, TEXT("wideRearFan") },
			{ 1.15f, 2.25f, -180.0f, 180.0f, 24, TEXT("fullOrbit") }
		};

		for (const FPoliceV2LaneSpawnSearchPass& SearchPass : SearchPasses)
		{
			const int32 AttemptCount = FMath::Max(1, FMath::Min(SearchPass.AttemptCount, ValidationRetryBudget));
			const float PassQueryRadius = FMath::Max(200.0f, LaneQueryRadius * FMath::Max(0.1f, SearchPass.RadiusScale));
			const float PassSpawnDistance = FMath::Max(1500.0f, SafeSpawnDistance * FMath::Max(0.25f, SearchPass.DistanceScale));
			for (int32 Attempt = 0; Attempt < AttemptCount; ++Attempt)
			{
				const float AngleAlpha = AttemptCount > 1
					? static_cast<float>(Attempt) / static_cast<float>(AttemptCount - 1)
					: 0.5f;
				const float AngleDegrees = FMath::Lerp(SearchPass.MinAngleDegrees, SearchPass.MaxAngleDegrees, AngleAlpha);
				const FVector Direction = BaseDirection.RotateAngleAxis(AngleDegrees, FVector::UpVector).GetSafeNormal();
				const float Distance = FMath::Max(1500.0f, PassSpawnDistance + FMath::FRandRange(-SafeJitter, SafeJitter));
				const FVector QueryCenter = TargetLocation + Direction * Distance;
				const FBox QueryBounds(
					QueryCenter - FVector(PassQueryRadius, PassQueryRadius, LaneVerticalTolerance),
					QueryCenter + FVector(PassQueryRadius, PassQueryRadius, LaneVerticalTolerance));

				TArray<FZoneGraphLaneHandle> OverlappingLaneHandles;
				if (!ZoneGraphSubsystem->FindOverlappingLanes(QueryBounds, TrafficLaneFilter, OverlappingLaneHandles))
				{
					continue;
				}

				NumOverlappingLaneHandles += OverlappingLaneHandles.Num();

				FZoneGraphLaneLocation BestLaneLocation;
				const FZoneGraphTrafficLaneData* BestTrafficLaneData = nullptr;
				float BestLaneDistanceSqr = TNumericLimits<float>::Max();

				for (const FZoneGraphLaneHandle& LaneHandle : OverlappingLaneHandles)
				{
					if (!LaneHandle.IsValid() || !MassTrafficSubsystem->HasTrafficDataForZoneGraph(LaneHandle.DataHandle))
					{
						++NumLanesWithoutTrafficData;
						continue;
					}

					const FZoneGraphTrafficLaneData* TrafficLaneData = MassTrafficSubsystem->GetTrafficLaneData(LaneHandle);
					if (!TrafficLaneData)
					{
						++NumLanesWithoutTrafficData;
						continue;
					}

					++NumRegisteredMassTrafficLaneCandidates;

					FZoneGraphTagMask LaneTags;
					if (!ZoneGraphSubsystem->GetLaneTags(LaneHandle, LaneTags))
					{
						++NumLaneTagFailures;
						continue;
					}

					if (!IsPoliceV2UsableMassTrafficSpawnLane(*TrafficLaneData, *MassTrafficSettings, LaneTags, MinTrafficLaneLength, MinSpaceAvailable))
					{
						++NumPolicyRejectedLanes;
						continue;
					}

					FZoneGraphLaneLocation LaneLocation;
					float LaneDistanceSqr = 0.0f;
					if (!ZoneGraphSubsystem->FindNearestLocationOnLane(LaneHandle, QueryBounds, LaneLocation, LaneDistanceSqr) || !LaneLocation.IsValid())
					{
						++NumLaneLocationFailures;
						continue;
					}

					const float EndpointPadding = FMath::Min(DesiredEndpointPadding, FMath::Max(0.0f, TrafficLaneData->Length * 0.5f - 1.0f));
					const float ClampedDistanceAlongLane = FMath::Clamp(
						LaneLocation.DistanceAlongLane,
						EndpointPadding,
						FMath::Max(EndpointPadding, TrafficLaneData->Length - EndpointPadding));
					if (!FMath::IsNearlyEqual(ClampedDistanceAlongLane, LaneLocation.DistanceAlongLane, 1.0f) &&
						!ZoneGraphSubsystem->CalculateLocationAlongLane(LaneHandle, ClampedDistanceAlongLane, LaneLocation))
					{
						++NumEndpointClampFailures;
						continue;
					}

					const float ClampedDistanceToQuerySqr = FVector::DistSquared2D(LaneLocation.Position, QueryCenter);
					if (ClampedDistanceToQuerySqr > FMath::Square(PassQueryRadius * 1.25f))
					{
						++NumDistanceRejectedLanes;
						continue;
					}

					const FVector LaneDirection = LaneLocation.Direction.GetSafeNormal();
					if (LaneDirection.IsNearlyZero())
					{
						++NumLaneLocationFailures;
						continue;
					}

					const FVector LaneUp = LaneLocation.Up.GetSafeNormal().IsNearlyZero()
						? FVector::UpVector
						: LaneLocation.Up.GetSafeNormal();
					const FQuat SpawnRotation = FRotationMatrix::MakeFromXZ(LaneDirection, LaneUp).ToQuat();
					const FVector CandidateLocation = LaneLocation.Position + LaneUp * PoliceV2SpawnLaneHeightOffset;
					if (IsSpawnBlocked(FTransform(SpawnRotation, CandidateLocation)))
					{
						++NumBlockedLaneCandidates;
						continue;
					}

					if (ClampedDistanceToQuerySqr < BestLaneDistanceSqr)
					{
						BestLaneLocation = LaneLocation;
						BestTrafficLaneData = TrafficLaneData;
						BestLaneDistanceSqr = ClampedDistanceToQuerySqr;
					}
				}

				if (!BestTrafficLaneData || !BestLaneLocation.IsValid())
				{
					continue;
				}

				const FVector LaneDirection = BestLaneLocation.Direction.GetSafeNormal();
				const FVector LaneUp = BestLaneLocation.Up.GetSafeNormal().IsNearlyZero()
					? FVector::UpVector
					: BestLaneLocation.Up.GetSafeNormal();
				const FQuat SpawnRotation = FRotationMatrix::MakeFromXZ(LaneDirection, LaneUp).ToQuat();
				const FVector CandidateLocation = BestLaneLocation.Position + LaneUp * PoliceV2SpawnLaneHeightOffset;
				OutTransform = FTransform(SpawnRotation, CandidateLocation);
				if (OutLaneGraphInfo)
				{
					*OutLaneGraphInfo = MakePoliceV2SpawnLaneInfo(BestLaneLocation);
				}

				AppendDebugLog(FString::Printf(
					TEXT("SpawnMassTrafficLane pass=%s lane=%s dist=%.0f len=%.0f next=%d vehicles=%d reserved=%d space=%.0f loc=%s dir=%s"),
					SearchPass.DebugName,
					*BestLaneLocation.LaneHandle.ToString(),
					FMath::Sqrt(BestLaneDistanceSqr),
					BestTrafficLaneData->Length,
					BestTrafficLaneData->NextLanes.Num(),
					BestTrafficLaneData->NumVehiclesOnLane,
					BestTrafficLaneData->NumReservedVehiclesOnLane,
					BestTrafficLaneData->SpaceAvailable,
					*CandidateLocation.ToCompactString(),
					*LaneDirection.ToCompactString()));
				return true;
			}
		}

		if (LongRangeFallbackRadius > LaneQueryRadius)
		{
			const float LongRangeVerticalTolerance = FMath::Max(LaneVerticalTolerance, 2500.0f);
			const FBox LongRangeQueryBounds(
				TargetLocation - FVector(LongRangeFallbackRadius, LongRangeFallbackRadius, LongRangeVerticalTolerance),
				TargetLocation + FVector(LongRangeFallbackRadius, LongRangeFallbackRadius, LongRangeVerticalTolerance));
			TArray<FZoneGraphLaneHandle> LongRangeLaneHandles;
			if (ZoneGraphSubsystem->FindOverlappingLanes(LongRangeQueryBounds, TrafficLaneFilter, LongRangeLaneHandles))
			{
				int32 LongRangeRegisteredCandidates = 0;
				int32 LongRangeRejectedCandidates = 0;
				int32 LongRangeBlockedCandidates = 0;
				FZoneGraphLaneLocation BestLaneLocation;
				const FZoneGraphTrafficLaneData* BestTrafficLaneData = nullptr;
				float BestTargetDistanceSqr = TNumericLimits<float>::Max();
				float BestTargetScore = TNumericLimits<float>::Max();

				for (const FZoneGraphLaneHandle& LaneHandle : LongRangeLaneHandles)
				{
					if (!LaneHandle.IsValid() || !MassTrafficSubsystem->HasTrafficDataForZoneGraph(LaneHandle.DataHandle))
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					const FZoneGraphTrafficLaneData* TrafficLaneData = MassTrafficSubsystem->GetTrafficLaneData(LaneHandle);
					FZoneGraphTagMask LaneTags;
					if (!TrafficLaneData ||
						!ZoneGraphSubsystem->GetLaneTags(LaneHandle, LaneTags) ||
						!IsPoliceV2UsableMassTrafficSpawnLane(*TrafficLaneData, *MassTrafficSettings, LaneTags, MinTrafficLaneLength, MinSpaceAvailable))
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					++LongRangeRegisteredCandidates;

					FZoneGraphLaneLocation LaneLocation;
					float LaneDistanceSqr = 0.0f;
					if (!ZoneGraphSubsystem->FindNearestLocationOnLane(LaneHandle, LongRangeQueryBounds, LaneLocation, LaneDistanceSqr) ||
						!LaneLocation.IsValid())
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					const float EndpointPadding = FMath::Min(DesiredEndpointPadding, FMath::Max(0.0f, TrafficLaneData->Length * 0.5f - 1.0f));
					const float ClampedDistanceAlongLane = FMath::Clamp(
						LaneLocation.DistanceAlongLane,
						EndpointPadding,
						FMath::Max(EndpointPadding, TrafficLaneData->Length - EndpointPadding));
					if (!FMath::IsNearlyEqual(ClampedDistanceAlongLane, LaneLocation.DistanceAlongLane, 1.0f) &&
						!ZoneGraphSubsystem->CalculateLocationAlongLane(LaneHandle, ClampedDistanceAlongLane, LaneLocation))
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					const float TargetDistanceSqr = FVector::DistSquared2D(LaneLocation.Position, TargetLocation);
					if (TargetDistanceSqr > FMath::Square(LongRangeFallbackRadius))
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					const FVector LaneDirection = LaneLocation.Direction.GetSafeNormal();
					if (LaneDirection.IsNearlyZero())
					{
						++LongRangeRejectedCandidates;
						continue;
					}

					const FVector LaneUp = LaneLocation.Up.GetSafeNormal().IsNearlyZero()
						? FVector::UpVector
						: LaneLocation.Up.GetSafeNormal();
					const FQuat SpawnRotation = FRotationMatrix::MakeFromXZ(LaneDirection, LaneUp).ToQuat();
					const FVector CandidateLocation = LaneLocation.Position + LaneUp * PoliceV2SpawnLaneHeightOffset;
					if (IsSpawnBlocked(FTransform(SpawnRotation, CandidateLocation)))
					{
						++LongRangeBlockedCandidates;
						continue;
					}

					const FVector DirectionToTarget = (TargetLocation - LaneLocation.Position).GetSafeNormal2D();
					const float DirectionDot = DirectionToTarget.IsNearlyZero()
						? 0.25f
						: FVector::DotProduct(LaneDirection.GetSafeNormal2D(), DirectionToTarget);
					const float TargetScore =
						FMath::Sqrt(TargetDistanceSqr) +
						static_cast<float>(TrafficLaneData->NumVehiclesOnLane) * 260.0f +
						static_cast<float>(TrafficLaneData->NumReservedVehiclesOnLane) * 900.0f +
						FMath::Max(0.0f, -DirectionDot) * 850.0f +
						FMath::Max(0.0f, 1200.0f - TrafficLaneData->SpaceAvailable) * 0.08f;
					if (TargetScore < BestTargetScore)
					{
						BestLaneLocation = LaneLocation;
						BestTrafficLaneData = TrafficLaneData;
						BestTargetDistanceSqr = TargetDistanceSqr;
						BestTargetScore = TargetScore;
					}
				}

				if (BestTrafficLaneData && BestLaneLocation.IsValid())
				{
					const FVector LaneDirection = BestLaneLocation.Direction.GetSafeNormal();
					const FVector LaneUp = BestLaneLocation.Up.GetSafeNormal().IsNearlyZero()
						? FVector::UpVector
						: BestLaneLocation.Up.GetSafeNormal();
					const FQuat SpawnRotation = FRotationMatrix::MakeFromXZ(LaneDirection, LaneUp).ToQuat();
					const FVector CandidateLocation = BestLaneLocation.Position + LaneUp * PoliceV2SpawnLaneHeightOffset;
					OutTransform = FTransform(SpawnRotation, CandidateLocation);
					if (OutLaneGraphInfo)
					{
						*OutLaneGraphInfo = MakePoliceV2SpawnLaneInfo(BestLaneLocation);
					}

					AppendDebugLog(FString::Printf(
						TEXT("SpawnMassTrafficLane pass=longRangeFallback lane=%s targetDist=%.0f score=%.0f len=%.0f next=%d vehicles=%d reserved=%d space=%.0f overlap=%d registered=%d rejected=%d blocked=%d loc=%s dir=%s"),
						*BestLaneLocation.LaneHandle.ToString(),
						FMath::Sqrt(BestTargetDistanceSqr),
						BestTargetScore,
						BestTrafficLaneData->Length,
						BestTrafficLaneData->NextLanes.Num(),
						BestTrafficLaneData->NumVehiclesOnLane,
						BestTrafficLaneData->NumReservedVehiclesOnLane,
						BestTrafficLaneData->SpaceAvailable,
						LongRangeLaneHandles.Num(),
						LongRangeRegisteredCandidates,
						LongRangeRejectedCandidates,
						LongRangeBlockedCandidates,
						*CandidateLocation.ToCompactString(),
						*LaneDirection.ToCompactString()));
					return true;
				}

				AppendDebugLog(FString::Printf(
					TEXT("SpawnMassTrafficLaneLongRangeFailed overlap=%d registered=%d rejected=%d blocked=%d radius=%.0f"),
					LongRangeLaneHandles.Num(),
					LongRangeRegisteredCandidates,
					LongRangeRejectedCandidates,
					LongRangeBlockedCandidates,
					LongRangeFallbackRadius));
			}
			else
			{
				AppendDebugLog(FString::Printf(
					TEXT("SpawnMassTrafficLaneLongRangeFailed overlap=0 registered=0 rejected=0 blocked=0 radius=%.0f"),
					LongRangeFallbackRadius));
			}
		}

		AppendDebugLog(FString::Printf(
			TEXT("SpawnMassTrafficLaneFailed reason=NoUsableRegisteredTrafficLane overlap=%d registered=%d noTrafficData=%d tagFail=%d policyReject=%d locationFail=%d endpointFail=%d tooFar=%d blocked=%d"),
			NumOverlappingLaneHandles,
			NumRegisteredMassTrafficLaneCandidates,
			NumLanesWithoutTrafficData,
			NumLaneTagFailures,
			NumPolicyRejectedLanes,
			NumLaneLocationFailures,
			NumEndpointClampFailures,
			NumDistanceRejectedLanes,
			NumBlockedLaneCandidates));
	}
	else
	{
		AppendDebugLog(FString::Printf(
			TEXT("SpawnMassTrafficLaneFailed reason=MissingSubsystemOrTrafficFilter zone=%d traffic=%d settings=%d filter=%d"),
			ZoneGraphSubsystem ? 1 : 0,
			MassTrafficSubsystem ? 1 : 0,
			MassTrafficSettings ? 1 : 0,
			(MassTrafficSettings && HasConfiguredZoneGraphTagFilter(MassTrafficSettings->TrafficLaneFilter)) ? 1 : 0));
	}

	if (!PoliceSettings || !PoliceSettings->bAllowUnsafeGroundSpawnFallback)
	{
		return false;
	}

	AppendDebugLog(TEXT("SpawnUnsafeGroundFallback enabled=1"));
	for (int32 Attempt = 0; Attempt < 12; ++Attempt)
	{
		const float AngleDegrees = -70.0f + static_cast<float>(Attempt) * (140.0f / 11.0f);
		const FVector Direction = BaseDirection.RotateAngleAxis(AngleDegrees, FVector::UpVector).GetSafeNormal();
		const float Distance = SafeSpawnDistance + FMath::FRandRange(-SafeJitter, SafeJitter);
		FVector CandidateLocation = TargetLocation + Direction * Distance + FVector(0.0f, 0.0f, 80.0f);

		FHitResult GroundHit;
		const FVector TraceStart = CandidateLocation + FVector(0.0f, 0.0f, 1200.0f);
		const FVector TraceEnd = CandidateLocation - FVector(0.0f, 0.0f, 2400.0f);
		if (GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) && GroundHit.bBlockingHit)
		{
			CandidateLocation = GroundHit.ImpactPoint + FVector(0.0f, 0.0f, 8.0f);
		}

		const FRotator SpawnRotation = (-Direction).Rotation();
		const bool bBlocked = IsSpawnBlocked(FTransform(SpawnRotation, CandidateLocation));
		if (bBlocked)
		{
			continue;
		}

		OutTransform = FTransform(SpawnRotation, CandidateLocation);
		return true;
	}

	return false;
}

EPolicePursuitV2UnitRole UPoliceResponseDirectorSubsystem::ChooseRoleForNextUnit()
{
	if (ActiveWantedLevel <= 0 || !ActiveTargetActor.IsValid())
	{
		++NextUnitRoleIndex;
		return EPolicePursuitV2UnitRole::Search;
	}

	int32 FollowerCount = 0;
	int32 InterceptorCount = 0;
	int32 PressureCount = 0;
	for (const FPolicePursuitV2ActiveUnit& Unit : ActiveUnits)
	{
		const UPoliceVehicleAgentComponent* Agent = Unit.Agent.Get();
		if (!Agent)
		{
			continue;
		}

		switch (Agent->GetUnitRole())
		{
		case EPolicePursuitV2UnitRole::Interceptor:
			++InterceptorCount;
			break;
		case EPolicePursuitV2UnitRole::Pressure:
			++PressureCount;
			break;
		case EPolicePursuitV2UnitRole::Follower:
			++FollowerCount;
			break;
		default:
			break;
		}
	}

	EPolicePursuitV2UnitRole Role = EPolicePursuitV2UnitRole::Follower;
	if (ActiveWantedLevel <= 1)
	{
		Role = EPolicePursuitV2UnitRole::Follower;
	}
	else if (ActiveWantedLevel == 2)
	{
		const EPolicePursuitV2UnitRole Roles[] =
		{
			EPolicePursuitV2UnitRole::Follower,
			EPolicePursuitV2UnitRole::Pressure
		};
		Role = Roles[FMath::Abs(NextUnitRoleIndex) % UE_ARRAY_COUNT(Roles)];
	}
	else if (ActiveWantedLevel == 3)
	{
		if (InterceptorCount <= 0)
		{
			Role = EPolicePursuitV2UnitRole::Interceptor;
		}
		else if (PressureCount <= 0)
		{
			Role = EPolicePursuitV2UnitRole::Pressure;
		}
		else
		{
			const EPolicePursuitV2UnitRole Roles[] =
			{
				EPolicePursuitV2UnitRole::Pressure,
				EPolicePursuitV2UnitRole::Follower,
				EPolicePursuitV2UnitRole::Interceptor
			};
			Role = Roles[FMath::Abs(NextUnitRoleIndex) % UE_ARRAY_COUNT(Roles)];
		}
	}
	else
	{
		const int32 DesiredPressureCount = ActiveWantedLevel >= 5 ? 3 : 2;
		const int32 DesiredInterceptorCount = ActiveWantedLevel >= 5 ? 2 : 1;
		if (InterceptorCount < DesiredInterceptorCount)
		{
			Role = EPolicePursuitV2UnitRole::Interceptor;
		}
		else if (PressureCount < DesiredPressureCount)
		{
			Role = EPolicePursuitV2UnitRole::Pressure;
		}
		else if (FollowerCount <= 0)
		{
			Role = EPolicePursuitV2UnitRole::Follower;
		}
		else
		{
			const EPolicePursuitV2UnitRole Roles[] =
			{
				EPolicePursuitV2UnitRole::Pressure,
				EPolicePursuitV2UnitRole::Interceptor,
				EPolicePursuitV2UnitRole::Pressure,
				EPolicePursuitV2UnitRole::Follower
			};
			Role = Roles[FMath::Abs(NextUnitRoleIndex) % UE_ARRAY_COUNT(Roles)];
		}
	}

	++NextUnitRoleIndex;
	return Role;
}

UPoliceVehicleAgentComponent* UPoliceResponseDirectorSubsystem::FindOrCreateAgentComponent(ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return nullptr;
	}

	if (UPoliceVehicleAgentComponent* ExistingComponent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>())
	{
		return ExistingComponent;
	}

	UPoliceVehicleAgentComponent* NewComponent = NewObject<UPoliceVehicleAgentComponent>(Vehicle, TEXT("PoliceV2Agent"));
	NewComponent->RegisterComponent();
	return NewComponent;
}

UPolicePursuitDriverComponent* UPoliceResponseDirectorSubsystem::FindOrCreateDriverComponent(ACitySampleVehicleBase* Vehicle) const
{
	if (!IsValid(Vehicle))
	{
		return nullptr;
	}

	if (UPolicePursuitDriverComponent* ExistingComponent = Vehicle->FindComponentByClass<UPolicePursuitDriverComponent>())
	{
		return ExistingComponent;
	}

	UPolicePursuitDriverComponent* NewComponent = NewObject<UPolicePursuitDriverComponent>(Vehicle, TEXT("PoliceV2PursuitDriver"));
	NewComponent->RegisterComponent();
	return NewComponent;
}

void UPoliceResponseDirectorSubsystem::ClearResponseUnits()
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UPoliceVehiclePoolSubsystem>() : nullptr;
	for (FPolicePursuitV2ActiveUnit& Unit : ActiveUnits)
	{
		if (UPolicePursuitDriverComponent* Driver = Unit.Driver.Get())
		{
			Driver->StopPursuit();
		}
		if (UPoliceVehicleAgentComponent* Agent = Unit.Agent.Get())
		{
			Agent->StopAssignedOfficerDismountVoice(TEXT("WantedClear"));
			Agent->SetEmergencyMode(false);
			Agent->SetPoliceVehicleState(EPolicePursuitV2VehicleState::Idle);
		}
		if (Unit.bManagedByPool)
		{
			if (ACitySampleVehicleBase* Vehicle = Unit.Vehicle.Get())
			{
				if (VehiclePoolSubsystem)
				{
					VehiclePoolSubsystem->ReturnVehicle(Vehicle, TEXT("WantedClear"));
				}
			}
			continue;
		}

		if (!Unit.bSpawnedByDirector && RestoreClaimedMassTrafficVehicle(Unit, TEXT("WantedClear")))
		{
			continue;
		}

		if (Settings && Settings->bDestroySpawnedUnitsOnClear && Unit.bSpawnedByDirector)
		{
			if (ACitySampleVehicleBase* Vehicle = Unit.Vehicle.Get())
			{
				Vehicle->SetLifeSpan(FMath::Max(0.0f, Settings->ClearIncidentDestroyDelaySeconds));
			}
		}
	}

	ActiveUnits.Reset();
}

void UPoliceResponseDirectorSubsystem::PruneInvalidUnits()
{
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	for (int32 Index = ActiveUnits.Num() - 1; Index >= 0; --Index)
	{
		if (!ActiveUnits[Index].Vehicle.IsValid())
		{
			RetireResponseUnitAt(Index, TEXT("InvalidActor"));
			continue;
		}

		FString RetireReason;
		if (IsVehicleRetiredForResponse(ActiveUnits[Index].Vehicle.Get(), RetireReason))
		{
			RetireResponseUnitAt(Index, RetireReason);
			continue;
		}

		if (UPoliceVehicleAgentComponent* Agent = ActiveUnits[Index].Agent.Get())
		{
			if (Agent->IsAssignedPoliceOfficerDead())
			{
				RetireResponseUnitAt(Index, TEXT("OfficerKilledDisabled"));
				continue;
			}
		}

		if (IsVehicleIneffectiveForResponse(ActiveUnits[Index], CurrentTimeSeconds, RetireReason))
		{
			RetireResponseUnitAt(Index, RetireReason);
		}
	}
}

bool UPoliceResponseDirectorSubsystem::IsVehicleRetiredForResponse(const ACitySampleVehicleBase* Vehicle, FString& OutReason) const
{
	if (!IsValid(Vehicle))
	{
		OutReason = TEXT("InvalidActor");
		return true;
	}

	if (Vehicle->IsActorBeingDestroyed())
	{
		OutReason = TEXT("ActorDestroying");
		return true;
	}

	if (Vehicle->GetVehicleDamageState() == ECitySampleVehicleDamageState::Exploded)
	{
		OutReason = TEXT("DamageDestroyed");
		return true;
	}

	const USkeletalMeshComponent* MeshComponent = Vehicle->GetMesh();
	const bool bActorHidden = Vehicle->IsHidden();
	const bool bActorCollisionDisabled = !Vehicle->GetActorEnableCollision();
	const bool bMeshHidden = !MeshComponent || !MeshComponent->IsVisible();
	const bool bMeshCollisionDisabled = MeshComponent && MeshComponent->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
	const bool bMeshBoundsEmpty = !MeshComponent || MeshComponent->Bounds.BoxExtent.IsNearlyZero(1.0f);
	const bool bFellOutOfWorld = Vehicle->GetActorLocation().Z < -10000.0f;

	if (bActorHidden || (bActorCollisionDisabled && bMeshHidden) || (bMeshCollisionDisabled && bMeshHidden && bMeshBoundsEmpty))
	{
		OutReason = TEXT("DestroyedVisualRetired");
		return true;
	}

	if (bFellOutOfWorld && (bActorCollisionDisabled || bMeshHidden || bMeshBoundsEmpty))
	{
		OutReason = TEXT("DestroyedOutOfWorld");
		return true;
	}

	return false;
}

bool UPoliceResponseDirectorSubsystem::IsVehicleIneffectiveForResponse(
	FPolicePursuitV2ActiveUnit& Unit,
	const float CurrentTimeSeconds,
	FString& OutReason) const
{
	ACitySampleVehicleBase* UnitVehicle = Unit.Vehicle.Get();
	if (!IsValid(UnitVehicle))
	{
		OutReason = TEXT("InvalidActor");
		return true;
	}

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const UPoliceVehicleBehaviorProfile* BehaviorProfile = Settings ? Settings->ResolveVehicleBehaviorProfile() : GetDefault<UPoliceVehicleBehaviorProfile>();
	if (!BehaviorProfile || !BehaviorProfile->bRetireIneffectiveUnits)
	{
		return false;
	}

	if (UPolicePursuitDriverComponent* Driver = Unit.Driver.Get())
	{
		FString ReadinessFailureReason;
		if (Driver->HasPursuitReadinessFailure(&ReadinessFailureReason))
		{
			OutReason = FString::Printf(TEXT("ReadinessFailed reason=%s"), *ReadinessFailureReason);
			return true;
		}
	}

	if (Unit.LastEffectivenessCheckTimeSeconds < -100.0f)
	{
		Unit.LastEffectivenessLocation = UnitVehicle->GetActorLocation();
		Unit.LastEffectivenessCheckTimeSeconds = CurrentTimeSeconds;
		Unit.LastProgressSampleTimeSeconds = CurrentTimeSeconds;
		Unit.IneffectiveAccumulatedSeconds = 0.0f;
		Unit.FlippedAccumulatedSeconds = 0.0f;
		return false;
	}

	const float DeltaSeconds = FMath::Clamp(CurrentTimeSeconds - Unit.LastEffectivenessCheckTimeSeconds, 0.0f, 2.0f);
	Unit.LastEffectivenessCheckTimeSeconds = CurrentTimeSeconds;

	const float Speed = FMath::Abs(UnitVehicle->GetForwardSpeed());
	const bool bFlipped = UnitVehicle->IsVehicleFlippedOver(BehaviorProfile->FlippedRetireRollThreshold);
	if (bFlipped && Speed <= BehaviorProfile->FlippedRetireMaxSpeed)
	{
		Unit.FlippedAccumulatedSeconds += DeltaSeconds;
	}
	else
	{
		Unit.FlippedAccumulatedSeconds = 0.0f;
	}

	if (Unit.FlippedAccumulatedSeconds >= BehaviorProfile->FlippedRetireSeconds)
	{
		OutReason = FString::Printf(
			TEXT("IneffectiveFlipped seconds=%.2f speed=%.1f"),
			Unit.FlippedAccumulatedSeconds,
			Speed);
		return true;
	}

	if (CurrentTimeSeconds - Unit.LastProgressSampleTimeSeconds < BehaviorProfile->IneffectiveSampleIntervalSeconds)
	{
		return false;
	}

	const FVector CurrentLocation = UnitVehicle->GetActorLocation();
	const float ProgressDistance = FVector::Dist2D(CurrentLocation, Unit.LastEffectivenessLocation);
	const float SampleSeconds = FMath::Max(0.0f, CurrentTimeSeconds - Unit.LastProgressSampleTimeSeconds);
	Unit.LastEffectivenessLocation = CurrentLocation;
	Unit.LastProgressSampleTimeSeconds = CurrentTimeSeconds;

	AActor* TargetActor = ActiveTargetActor.Get();
	const float TargetDistance = IsValid(TargetActor)
		? FVector::Dist2D(CurrentLocation, TargetActor->GetActorLocation())
		: TNumericLimits<float>::Max();
	const float RequiredTargetDistance = FMath::Max(
		BehaviorProfile->IneffectiveMinTargetDistance,
		BehaviorProfile->DesiredFollowDistance * 1.35f);
	const bool bFarFromTarget = TargetDistance > RequiredTargetDistance;
	const bool bLowSpeed = Speed <= BehaviorProfile->StuckSpeedThreshold;
	const bool bNoUsefulProgress = ProgressDistance < BehaviorProfile->IneffectiveMinProgressDistance;
	const float LaneDecisionRecentWindowSeconds = Settings
		? FMath::Max(0.1f, Settings->PursuitLaneGuidanceRecentWindowSeconds)
		: 1.25f;
	const UPolicePursuitDriverComponent* Driver = Unit.Driver.Get();
	const bool bRecentLaneGuidedPursuit = Driver && Driver->IsRecentLaneGuidedPursuit(CurrentTimeSeconds, LaneDecisionRecentWindowSeconds);
	const bool bRecentLaneTrafficQueuedPursuit = Driver && Driver->IsRecentLaneTrafficQueuedPursuit(CurrentTimeSeconds, LaneDecisionRecentWindowSeconds);
	const bool bRecentPedestrianLanePursuit = Driver && Driver->WasRecentPursuitTargetPedestrian(CurrentTimeSeconds, LaneDecisionRecentWindowSeconds);

	if (bFarFromTarget && bLowSpeed && bNoUsefulProgress)
	{
		Unit.IneffectiveAccumulatedSeconds += SampleSeconds;
	}
	else
	{
		Unit.IneffectiveAccumulatedSeconds = 0.0f;
	}

	float IneffectiveRetireSeconds = BehaviorProfile->IneffectiveRetireSeconds;
	if (Settings && bRecentLaneGuidedPursuit)
	{
		IneffectiveRetireSeconds = FMath::Max(IneffectiveRetireSeconds, Settings->PursuitLaneIneffectiveRetireSeconds);
		if (bRecentPedestrianLanePursuit)
		{
			IneffectiveRetireSeconds = FMath::Max(IneffectiveRetireSeconds, Settings->PursuitPedestrianLaneIneffectiveRetireSeconds);
		}
		if (bRecentLaneTrafficQueuedPursuit)
		{
			IneffectiveRetireSeconds = FMath::Max(
				IneffectiveRetireSeconds,
				Settings->PursuitLaneTrafficQueuedRetireSeconds);
		}
	}

	if (Unit.IneffectiveAccumulatedSeconds >= IneffectiveRetireSeconds)
	{
		const FString SteeringDebug = Driver ? Driver->GetRecentPursuitSteeringDebugString() : TEXT("mode=None age=-1.00 pedestrian=0 fallback=NoDriver");
		OutReason = FString::Printf(
			TEXT("IneffectiveStuck seconds=%.2f threshold=%.2f speed=%.1f progress=%.0f targetDist=%.0f laneGuided=%d trafficQueued=%d pedestrianLane=%d steering={%s}"),
			Unit.IneffectiveAccumulatedSeconds,
			IneffectiveRetireSeconds,
			Speed,
			ProgressDistance,
			TargetDistance,
			bRecentLaneGuidedPursuit ? 1 : 0,
			bRecentLaneTrafficQueuedPursuit ? 1 : 0,
			bRecentPedestrianLanePursuit ? 1 : 0,
			*SteeringDebug);
		return true;
	}

	return false;
}

void UPoliceResponseDirectorSubsystem::RetireResponseUnitAt(const int32 UnitIndex, const FString& Reason)
{
	if (!ActiveUnits.IsValidIndex(UnitIndex))
	{
		return;
	}

	FPolicePursuitV2ActiveUnit Unit = ActiveUnits[UnitIndex];

	if (UPolicePursuitDriverComponent* Driver = Unit.Driver.Get())
	{
		Driver->StopPursuit();
	}
	if (UPoliceVehicleAgentComponent* Agent = Unit.Agent.Get())
	{
		Agent->StopAssignedOfficerDismountVoice(FName(*Reason));
		Agent->SetEmergencyMode(false);
		Agent->SetPoliceVehicleState(EPolicePursuitV2VehicleState::Idle);
	}

	ACitySampleVehicleBase* Vehicle = Unit.Vehicle.Get();
	const bool bOfficerKilledDisable = Reason.Contains(TEXT("OfficerKilledDisabled"), ESearchCase::IgnoreCase);
	if (Unit.bManagedByPool && Vehicle)
	{
		if (UPoliceVehiclePoolSubsystem* VehiclePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UPoliceVehiclePoolSubsystem>() : nullptr)
		{
			VehiclePoolSubsystem->ReturnVehicle(Vehicle, Reason);
		}
	}
	else if (Vehicle && !Unit.bSpawnedByDirector)
	{
		if (!Reason.Equals(TEXT("WantedClear"), ESearchCase::IgnoreCase))
		{
			MarkMassClaimCooldown(Unit, Reason, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
		}

		if (bOfficerKilledDisable)
		{
			DisableDeadOfficerVehicleForCleanup(Vehicle, Reason, PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds, TEXT("RetireMassClaimed"));
		}
		else
		{
			RestoreClaimedMassTrafficVehicle(Unit, Reason);
		}
	}
	else if (Vehicle && Unit.bSpawnedByDirector)
	{
		const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
		if (bOfficerKilledDisable)
		{
			DisableDeadOfficerVehicleForCleanup(Vehicle, Reason, PoliceV2DeadOfficerVehiclePreDissolveDelaySeconds, TEXT("RetireSpawned"));
		}
		else if (Settings && Settings->bDestroySpawnedUnitsOnClear)
		{
			Vehicle->SetLifeSpan(FMath::Max(0.1f, Settings->ClearIncidentDestroyDelaySeconds));
		}
	}

	ActiveUnits.RemoveAtSwap(UnitIndex);

	if (bIncidentActive && ActiveWantedLevel > 0 && ActiveTargetActor.IsValid())
	{
		const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		NextDispatchTimeSeconds = FMath::Min(NextDispatchTimeSeconds, CurrentTimeSeconds);
		AccumulatedTickSeconds = TNumericLimits<float>::Max();
	}

	AppendDebugLog(FString::Printf(
		TEXT("RetireUnit reason=%s vehicle=%s managedByPool=%d spawnedByDirector=%d activeUnits=%d nextDispatch=%.2f"),
		*Reason,
		*GetNameSafe(Vehicle),
		Unit.bManagedByPool ? 1 : 0,
		Unit.bSpawnedByDirector ? 1 : 0,
		ActiveUnits.Num(),
		NextDispatchTimeSeconds));
}

void UPoliceResponseDirectorSubsystem::AppendDebugLog(const FString& Line) const
{
	const FString FullLine = FString::Printf(
		TEXT("%.2f\t%s"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		*Line);

	if (PoliceRuntimeValidationLogging::IsEnabled())
	{
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("V2/police_v2_director.log"), FullLine);
		return;
	}

#if !UE_BUILD_SHIPPING
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!Settings || Settings->DebugVerbosity == EPolicePursuitV2DebugVerbosity::Off)
	{
		return;
	}

	PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("V2/police_v2_director.log"), FullLine);
#endif
}
