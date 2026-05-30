#include "MyGame/Npc/Mass/Tasks/NPCMassStateTreeTasks.h"

#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassNavigationFragments.h"
#include "MassSignalSubsystem.h"
#include "MassActorSubsystem.h"
#include "MassStateTreeExecutionContext.h"
#include "MassStateTreeDependency.h"
#include "MassZoneGraphNavigationFragments.h"
#include "MassZoneGraphNavigationUtils.h"
#include "MyGame/AI/Debug/NPCDebugTraceSubsystem.h"
#include "MyGame/Npc/Mass/NPCMassReactionLogic.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"
#include "ZoneGraphQuery.h"
#include "ZoneGraphSubsystem.h"

namespace
{
const TCHAR* GetBoolTraceName(const bool bValue)
{
	return bValue ? TEXT("Yes") : TEXT("No");
}

template <typename TEnum>
FString GetEnumTraceName(TEnum Value)
{
	if (const UEnum* EnumType = StaticEnum<TEnum>())
	{
		return EnumType->GetNameStringByValue(static_cast<int64>(Value));
	}

	return TEXT("Unknown");
}

ENPCMassDecisionReason GetReasonFromStimulus(const ENPCThreatStimulusType StimulusType)
{
	switch (StimulusType)
	{
	case ENPCThreatStimulusType::WeaponDrawn:
		return ENPCMassDecisionReason::WeaponDrawn;

	case ENPCThreatStimulusType::Gunshot:
		return ENPCMassDecisionReason::Gunshot;

	case ENPCThreatStimulusType::DamageTaken:
		return ENPCMassDecisionReason::DamageTaken;

	case ENPCThreatStimulusType::DirectThreat:
		return ENPCMassDecisionReason::PoliceCommand;

	default:
		return ENPCMassDecisionReason::None;
	}
}

void ClearReactionRequest(FCrowdReactionFragment& Reaction)
{
	Reaction.bShouldAlert = false;
	Reaction.bShouldFlee = false;
	Reaction.bShouldSurrender = false;
	Reaction.ReactionState = ECrowdReactionState::Idle;
	Reaction.DesiredReaction = ECrowdResolvedReaction::None;
	Reaction.AlertEndTime = 0.0f;
	Reaction.FleeEndTime = 0.0f;
	Reaction.SurrenderEndTime = 0.0f;
	Reaction.ThreatLocation = FVector::ZeroVector;
	Reaction.FleeTargetLocation = FVector::ZeroVector;
	Reaction.bHasFleeTarget = false;
	Reaction.bRuntimeFleeRequested = false;
	Reaction.RuntimeFleeEndTime = 0.0f;
	Reaction.RuntimeFleeLastRequestTime = -1000.0f;
	Reaction.RuntimeFleeLastProgressTime = -1000.0f;
	Reaction.RuntimeFleeThreatLocation = FVector::ZeroVector;
	Reaction.RuntimeFleeTargetLocation = FVector::ZeroVector;
	Reaction.RuntimeFleeLastProgressLocation = FVector::ZeroVector;
	Reaction.bHasRuntimeFleeTarget = false;
}

void ClearPostFleeAvoidance(FNPCMassIntentFragment& Intent)
{
	Intent.PostFleeAvoidLocation = FVector::ZeroVector;
	Intent.PostFleeAvoidUntilTime = 0.0f;
	Intent.bHasPostFleeAvoidLocation = false;
}

void PrepareMoveRequestFromCurrentLane(
	const FZoneGraphLaneLocation& CurrentLocation,
	FMassMoveTargetFragment& MoveTarget,
	FMassZoneGraphPathRequestFragment& PathRequest,
	FMassZoneGraphShortPathFragment& ShortPath)
{
	PathRequest.PathRequest = FZoneGraphShortPathRequest();
	ShortPath.Reset();
	MoveTarget.Center = CurrentLocation.Position;
	MoveTarget.Forward = CurrentLocation.Tangent.IsNearlyZero()
		? FVector::ForwardVector
		: CurrentLocation.Tangent.GetSafeNormal();
	MoveTarget.DistanceToGoal = 0.0f;
	MoveTarget.EntityDistanceToGoal = FMassMoveTargetFragment::UnsetDistance;
	MoveTarget.SlackRadius = 0.0f;
	MoveTarget.bOffBoundaries = false;
	MoveTarget.bSteeringFallingBehind = false;
}

void TraceStateTreeEvent(
	FStateTreeExecutionContext& Context,
	const TStateTreeExternalDataHandle<FMassActorFragment, EStateTreeExternalDataRequirement::Optional>& ActorHandle,
	const TCHAR* Category,
	const FString& Message)
{
	const FMassActorFragment* ActorFragment = Context.GetExternalDataPtr(ActorHandle);
	const AActor* Actor = ActorFragment ? ActorFragment->Get() : nullptr;
	if (!IsValid(Actor))
	{
		return;
	}

	if (const UWorld* World = Actor->GetWorld())
	{
		if (UNPCDebugTraceSubsystem* TraceSubsystem = World->GetSubsystem<UNPCDebugTraceSubsystem>())
		{
			TraceSubsystem->RecordNPCEvent(Actor, Category, Message);
		}
	}
}

bool HasActiveThreatMemory(
	const FNPCMassThreatFragment& Threat,
	const FNPCMassBehaviorParameters& BehaviorParameters,
	const float Now)
{
	if (!Threat.bThreatActive ||
		Threat.ActiveStimulus == ENPCThreatStimulusType::None ||
		Threat.LastStimulusTime < 0.0f)
	{
		return false;
	}

	const float ThreatMemorySeconds = NPCMassBehavior::GetThreatMemorySecondsForStimulus(BehaviorParameters, Threat.ActiveStimulus);
	const float ThreatMemoryEndTime = Threat.LastStimulusTime + FMath::Max(0.0f, ThreatMemorySeconds);
	return Now <= ThreatMemoryEndTime;
}

bool HasActiveFleeThreat(
	const FNPCMassThreatFragment& Threat,
	const FCrowdReactionFragment& Reaction,
	const FNPCMassBehaviorParameters& BehaviorParameters,
	const float Now)
{
	if (!NPCMassReaction::WantsAnyFlee(
			BehaviorParameters,
			Threat.ActiveStimulus,
			Reaction.ReactionProfile))
	{
		return false;
	}

	return HasActiveThreatMemory(Threat, BehaviorParameters, Now);
}

void ClearExpiredThreat(FNPCMassThreatFragment& Threat, const float RecoveredFear, const float Now)
{
	Threat.ActiveStimulus = ENPCThreatStimulusType::None;
	Threat.SourceActor.Reset();
	Threat.StimulusStrength = 0.0f;
	Threat.CurrentFear = RecoveredFear;
	Threat.PendingFear = 0.0f;
	Threat.LastStimulusTime = -1.0f;
	Threat.LastFearUpdateTime = Now;
	Threat.bThreatActive = false;
	Threat.AlertHandledDecisionSerial = 0;
}

FMassMovementStyleRef ResolveMovementStyle(
	const FMassMovementParameters& MovementParams,
	const FMassMovementStyleRef& RequestedStyle)
{
	const FMassMovementStyleParameters* StyleParams = MovementParams.MovementStyles.FindByPredicate(
		[&RequestedStyle](const FMassMovementStyleParameters& Config)
		{
			if (RequestedStyle.ID.IsValid())
			{
				return Config.Style.ID == RequestedStyle.ID;
			}

			return !RequestedStyle.Name.IsNone() && Config.Style.Name == RequestedStyle.Name;
		});

	return StyleParams ? StyleParams->Style : RequestedStyle;
}

bool ChooseLinkedLane(
	const FZoneGraphStorage& ZoneGraphStorage,
	const FZoneGraphLaneHandle CurrentLane,
	const EZoneLaneLinkType LinkType,
	FZoneGraphLaneHandle& OutNextLane)
{
	TArray<FZoneGraphLinkedLane> LinkedLanes;
	UE::ZoneGraph::Query::GetLinkedLanes(
		ZoneGraphStorage,
		CurrentLane,
		LinkType,
		EZoneLaneLinkFlags::All,
		EZoneLaneLinkFlags::None,
		LinkedLanes);

	if (LinkedLanes.IsEmpty())
	{
		return false;
	}

	const int32 StartIndex = FMath::RandHelper(LinkedLanes.Num());
	for (int32 Offset = 0; Offset < LinkedLanes.Num(); ++Offset)
	{
		const FZoneGraphLinkedLane& Candidate = LinkedLanes[(StartIndex + Offset) % LinkedLanes.Num()];
		if (Candidate.DestLane.IsValid())
		{
			OutNextLane = Candidate.DestLane;
			return true;
		}
	}

	return false;
}
} // namespace

bool FNPCMassIdleTask::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(StateHandle);
	Linker.LinkExternalData(IntentHandle);
	Linker.LinkExternalData(ThreatHandle);
	Linker.LinkExternalData(DecisionHandle);
	Linker.LinkExternalData(ReactionHandle);
	Linker.LinkExternalData(BehaviorParametersHandle);
	Linker.LinkExternalData(ActorHandle);
	Linker.LinkExternalData(LaneLocationHandle);
	Linker.LinkExternalData(MoveTargetHandle);
	Linker.LinkExternalData(PathRequestHandle);
	Linker.LinkExternalData(ShortPathHandle);
	Linker.LinkExternalData(CachedLaneHandle);
	Linker.LinkExternalData(AgentRadiusHandle);
	Linker.LinkExternalData(MovementParamsHandle);
	Linker.LinkExternalData(ZoneGraphSubsystemHandle);
	return true;
}

void FNPCMassIdleTask::GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const
{
	Builder.AddReadWrite(StateHandle);
	Builder.AddReadWrite(IntentHandle);
	Builder.AddReadWrite(ThreatHandle);
	Builder.AddReadWrite(DecisionHandle);
	Builder.AddReadWrite(ReactionHandle);
	Builder.AddReadOnly(BehaviorParametersHandle);
	Builder.AddReadOnly(ActorHandle);
	Builder.AddReadWrite(LaneLocationHandle);
	Builder.AddReadWrite(MoveTargetHandle);
	Builder.AddReadWrite(PathRequestHandle);
	Builder.AddReadWrite(ShortPathHandle);
	Builder.AddReadWrite(CachedLaneHandle);
	Builder.AddReadOnly(AgentRadiusHandle);
	Builder.AddReadOnly(MovementParamsHandle);
	Builder.AddReadOnly(ZoneGraphSubsystemHandle);
}

EStateTreeRunStatus FNPCMassIdleTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	ApplyIdle(Context);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNPCMassIdleTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	ApplyIdle(Context);
	return EStateTreeRunStatus::Running;
}

void FNPCMassIdleTask::ApplyIdle(FStateTreeExecutionContext& Context) const
{
	FNPCMassStateFragment& State = Context.GetExternalData(StateHandle);
	FNPCMassIntentFragment& Intent = Context.GetExternalData(IntentHandle);
	FNPCMassThreatFragment& Threat = Context.GetExternalData(ThreatHandle);
	FNPCMassDecisionFragment& Decision = Context.GetExternalData(DecisionHandle);
	FCrowdReactionFragment& Reaction = Context.GetExternalData(ReactionHandle);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	const FMassZoneGraphShortPathFragment* ShortPath = Context.GetExternalDataPtr(ShortPathHandle);
	const FMassMoveTargetFragment* MoveTarget = Context.GetExternalDataPtr(MoveTargetHandle);

	const UWorld* World = Context.GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const bool bStateChanged = State.CurrentState != ENPCMassBehaviorState::Idle;
	const bool bIntentChanged = Intent.CurrentIntent != ENPCMassBehaviorIntent::Route;
	const bool bRepathAfterFlee =
		State.CurrentState == ENPCMassBehaviorState::Flee ||
		Intent.CurrentIntent == ENPCMassBehaviorIntent::Flee ||
		Reaction.bShouldFlee ||
		Reaction.bRuntimeFleeRequested ||
		Reaction.ReactionState == ECrowdReactionState::Flee;
	const bool bHadReaction = Reaction.bShouldFlee || Reaction.bRuntimeFleeRequested || Reaction.ReactionState != ECrowdReactionState::Idle;
	const FVector PostFleeAvoidLocation = !Reaction.RuntimeFleeThreatLocation.IsNearlyZero()
		? Reaction.RuntimeFleeThreatLocation
		: Threat.LastKnownThreatLocation;
	if (bRepathAfterFlee && !PostFleeAvoidLocation.IsNearlyZero())
	{
		Intent.PostFleeAvoidLocation = PostFleeAvoidLocation;
		Intent.PostFleeAvoidUntilTime = Now + FMath::Max(0.0f, BehaviorParameters.PostFleeAvoidanceSeconds);
		Intent.bHasPostFleeAvoidLocation = true;
	}
	const bool bClearedExpiredPostFleeAvoidance =
		Intent.bHasPostFleeAvoidLocation &&
		Now > Intent.PostFleeAvoidUntilTime;
	if (bClearedExpiredPostFleeAvoidance)
	{
		ClearPostFleeAvoidance(Intent);
	}

	const bool bUsePostFleeAvoidance =
		Intent.bHasPostFleeAvoidLocation &&
		Now <= Intent.PostFleeAvoidUntilTime &&
		!Intent.PostFleeAvoidLocation.IsNearlyZero();
	const FVector TracePostFleeAvoidLocation = Intent.PostFleeAvoidLocation;
	const bool bNeedsMoveRequest =
		bRepathAfterFlee ||
		MoveTarget == nullptr ||
		ShortPath == nullptr ||
		MoveTarget->GetCurrentAction() != EMassMovementAction::Move ||
		ShortPath->IsDone();

	if (bStateChanged)
	{
		State.PreviousState = State.CurrentState;
		State.CurrentState = ENPCMassBehaviorState::Idle;
		State.LastReason = InstanceData.Reason;
		State.StateEnteredTime = Now;
		State.LastTransitionTime = Now;
		State.bTransitionLocked = false;
		State.TransitionLockEndTime = 0.0f;
		Decision.LastDecisionTime = Now;
	}

	if (bIntentChanged)
	{
		Intent.PreviousIntent = Intent.CurrentIntent;
		Intent.CurrentIntent = ENPCMassBehaviorIntent::Route;
		Intent.LastIntentChangeTime = Now;
		Intent.IntentCooldownEndTime = 0.0f;
	}

	if (bRepathAfterFlee)
	{
		Intent.MoveTarget = FVector::ZeroVector;
		Intent.bHasMoveTarget = false;
	}

	ClearReactionRequest(Reaction);

	FVector RequestedMoveTarget = Intent.MoveTarget;
	FString MoveFailureReason;
	const bool bRequestedMove = bNeedsMoveRequest && RequestAmbientMove(
		Context,
		bUsePostFleeAvoidance,
		Intent.PostFleeAvoidLocation,
		RequestedMoveTarget,
		MoveFailureReason);
	if (bRequestedMove)
	{
		Intent.MoveTarget = RequestedMoveTarget;
		Intent.bHasMoveTarget = true;
	}

	if (bStateChanged || bIntentChanged || bHadReaction || bRequestedMove || bClearedExpiredPostFleeAvoidance || !MoveFailureReason.IsEmpty())
	{
		TraceStateTreeEvent(
			Context,
			ActorHandle,
			TEXT("StateTreeBrain"),
			FString::Printf(
				TEXT("task=AmbientWalk stateChanged=%s intentChanged=%s clearedReaction=%s repath=%s avoid=%s avoidExpired=%s moveRequested=%s target=%s failure=%s"),
				GetBoolTraceName(bStateChanged),
				GetBoolTraceName(bIntentChanged),
				GetBoolTraceName(bHadReaction),
				bRepathAfterFlee ? TEXT("PostFlee") : (bUsePostFleeAvoidance ? TEXT("PostFleeAvoid") : TEXT("None")),
				bUsePostFleeAvoidance ? *TracePostFleeAvoidLocation.ToCompactString() : TEXT("None"),
				GetBoolTraceName(bClearedExpiredPostFleeAvoidance),
				GetBoolTraceName(bRequestedMove),
				bRequestedMove ? *RequestedMoveTarget.ToCompactString() : TEXT("None"),
				MoveFailureReason.IsEmpty() ? TEXT("None") : *MoveFailureReason));
	}
}

bool FNPCMassIdleTask::RequestAmbientMove(
	FStateTreeExecutionContext& Context,
	const bool bPreferAwayFromThreat,
	const FVector& AvoidLocation,
	FVector& OutMoveTarget,
	FString& OutFailureReason) const
{
	FMassStateTreeExecutionContext& MassContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);

	FMassZoneGraphLaneLocationFragment* LaneLocation = Context.GetExternalDataPtr(LaneLocationHandle);
	FMassMoveTargetFragment* MoveTarget = Context.GetExternalDataPtr(MoveTargetHandle);
	FMassZoneGraphPathRequestFragment* PathRequest = Context.GetExternalDataPtr(PathRequestHandle);
	FMassZoneGraphShortPathFragment* ShortPath = Context.GetExternalDataPtr(ShortPathHandle);
	FMassZoneGraphCachedLaneFragment* CachedLane = Context.GetExternalDataPtr(CachedLaneHandle);
	const FAgentRadiusFragment* AgentRadius = Context.GetExternalDataPtr(AgentRadiusHandle);
	const FMassMovementParameters* MovementParams = Context.GetExternalDataPtr(MovementParamsHandle);
	const UZoneGraphSubsystem* ZoneGraphSubsystem = Context.GetExternalDataPtr(ZoneGraphSubsystemHandle);

	if (!LaneLocation || !MoveTarget || !PathRequest || !ShortPath || !CachedLane || !AgentRadius || !MovementParams || !ZoneGraphSubsystem)
	{
		OutFailureReason = FString::Printf(
			TEXT("MissingFragments lane=%s move=%s path=%s short=%s cache=%s radius=%s movement=%s zone=%s"),
			GetBoolTraceName(LaneLocation != nullptr),
			GetBoolTraceName(MoveTarget != nullptr),
			GetBoolTraceName(PathRequest != nullptr),
			GetBoolTraceName(ShortPath != nullptr),
			GetBoolTraceName(CachedLane != nullptr),
			GetBoolTraceName(AgentRadius != nullptr),
			GetBoolTraceName(MovementParams != nullptr),
			GetBoolTraceName(ZoneGraphSubsystem != nullptr));
		return false;
	}

	if (!LaneLocation->LaneHandle.IsValid())
	{
		OutFailureReason = TEXT("InvalidLane");
		return false;
	}

	const UWorld* World = Context.GetWorld();
	if (!World)
	{
		OutFailureReason = TEXT("NoWorld");
		return false;
	}

	const FZoneGraphStorage* ZoneGraphStorage = ZoneGraphSubsystem->GetZoneGraphStorage(LaneLocation->LaneHandle.DataHandle);
	if (!ZoneGraphStorage)
	{
		OutFailureReason = FString::Printf(TEXT("NoZoneGraphStorage lane=%s"), *LaneLocation->LaneHandle.ToString());
		return false;
	}

	FZoneGraphLaneLocation CurrentLocation;
	if (!UE::ZoneGraph::Query::CalculateLocationAlongLane(
			*ZoneGraphStorage,
			LaneLocation->LaneHandle,
			LaneLocation->DistanceAlongLane,
			CurrentLocation))
	{
		OutFailureReason = FString::Printf(TEXT("CalculateCurrentLaneLocationFailed lane=%s"), *LaneLocation->LaneHandle.ToString());
		return false;
	}

	const float TunedMoveDistance = InstanceData.bUseReactionMovementSettings
		? BehaviorParameters.AmbientMoveDistance
		: InstanceData.MoveDistance;
	const FMassMovementStyleRef MovementStyle = ResolveMovementStyle(
		*MovementParams,
		InstanceData.bUseReactionMovementSettings ? BehaviorParameters.AmbientMovementStyle : InstanceData.MovementStyle);
	const float SafeMoveDistance = FMath::Max(50.0f, TunedMoveDistance);

	struct FAmbientMoveCandidate
	{
		bool bValid = false;
		bool bMoveReverse = false;
		float TargetDistance = 0.0f;
		FZoneGraphLaneHandle NextLane;
		EZoneLaneLinkType NextExitLinkType = EZoneLaneLinkType::None;
		FVector EndLocation = FVector::ZeroVector;
		FString FailureReason;
	};

	auto BuildMoveCandidate = [&](const bool bCandidateReverse) -> FAmbientMoveCandidate
	{
		FAmbientMoveCandidate Candidate;
		Candidate.bMoveReverse = bCandidateReverse;

		const float DirectionSign = bCandidateReverse ? -1.0f : 1.0f;
		const float RequestedDistance = LaneLocation->DistanceAlongLane + DirectionSign * SafeMoveDistance;
		Candidate.TargetDistance = FMath::Clamp(RequestedDistance, 0.0f, LaneLocation->LaneLength);

		if (!bCandidateReverse && RequestedDistance >= LaneLocation->LaneLength - 1.0f)
		{
			if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Outgoing, Candidate.NextLane))
			{
				Candidate.NextExitLinkType = EZoneLaneLinkType::Outgoing;
				Candidate.TargetDistance = LaneLocation->LaneLength;
			}
			else if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Adjacent, Candidate.NextLane))
			{
				Candidate.NextExitLinkType = EZoneLaneLinkType::Adjacent;
				Candidate.TargetDistance = LaneLocation->DistanceAlongLane;
			}
			else if (LaneLocation->LaneLength - LaneLocation->DistanceAlongLane <= 10.0f)
			{
				Candidate.FailureReason = FString::Printf(TEXT("NoLinkedLane lane=%s"), *LaneLocation->LaneHandle.ToString());
				return Candidate;
			}
		}
		else if (bCandidateReverse && RequestedDistance <= 1.0f)
		{
			if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Incoming, Candidate.NextLane))
			{
				Candidate.NextExitLinkType = EZoneLaneLinkType::Incoming;
				Candidate.TargetDistance = 0.0f;
			}
			else if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Adjacent, Candidate.NextLane))
			{
				Candidate.NextExitLinkType = EZoneLaneLinkType::Adjacent;
				Candidate.TargetDistance = LaneLocation->DistanceAlongLane;
			}
			else if (LaneLocation->DistanceAlongLane <= 10.0f)
			{
				Candidate.FailureReason = FString::Printf(TEXT("NoIncomingLane lane=%s postFlee=%s"), *LaneLocation->LaneHandle.ToString(), GetBoolTraceName(bPreferAwayFromThreat));
				return Candidate;
			}
		}

		FZoneGraphLaneLocation TargetLocation;
		if (!UE::ZoneGraph::Query::CalculateLocationAlongLane(
				*ZoneGraphStorage,
				LaneLocation->LaneHandle,
				Candidate.TargetDistance,
				TargetLocation))
		{
			Candidate.FailureReason = FString::Printf(TEXT("CalculateAmbientTargetFailed lane=%s"), *LaneLocation->LaneHandle.ToString());
			return Candidate;
		}

		Candidate.EndLocation = TargetLocation.Position;
		Candidate.bValid = true;
		return Candidate;
	};

	FAmbientMoveCandidate ChosenCandidate;
	if (bPreferAwayFromThreat && !AvoidLocation.IsNearlyZero())
	{
		const FAmbientMoveCandidate ForwardCandidate = BuildMoveCandidate(false);
		const FAmbientMoveCandidate ReverseCandidate = BuildMoveCandidate(true);
		if (ForwardCandidate.bValid && ReverseCandidate.bValid)
		{
			const float ForwardDistanceSq = FVector::DistSquared2D(ForwardCandidate.EndLocation, AvoidLocation);
			const float ReverseDistanceSq = FVector::DistSquared2D(ReverseCandidate.EndLocation, AvoidLocation);
			ChosenCandidate = ForwardDistanceSq >= ReverseDistanceSq ? ForwardCandidate : ReverseCandidate;
		}
		else if (ForwardCandidate.bValid)
		{
			ChosenCandidate = ForwardCandidate;
		}
		else if (ReverseCandidate.bValid)
		{
			ChosenCandidate = ReverseCandidate;
		}
		else
		{
			OutFailureReason = !ForwardCandidate.FailureReason.IsEmpty() ? ForwardCandidate.FailureReason : ReverseCandidate.FailureReason;
			return false;
		}
	}
	else
	{
		ChosenCandidate = BuildMoveCandidate(false);
		if (!ChosenCandidate.bValid)
		{
			OutFailureReason = ChosenCandidate.FailureReason;
			return false;
		}
	}

	PrepareMoveRequestFromCurrentLane(CurrentLocation, *MoveTarget, *PathRequest, *ShortPath);

	FZoneGraphShortPathRequest& Request = PathRequest->PathRequest;
	Request.StartPosition = CurrentLocation.Position;
	Request.bMoveReverse = ChosenCandidate.bMoveReverse;
	Request.TargetDistance = ChosenCandidate.TargetDistance;
	Request.NextLaneHandle = ChosenCandidate.NextLane;
	Request.NextExitLinkType = ChosenCandidate.NextExitLinkType;
	Request.EndOfPathIntent = EMassMovementAction::Move;
	Request.AnticipationDistance.Set(50.0f);
	Request.EndOfPathOffset.Set(FMath::RandRange(-AgentRadius->Radius, AgentRadius->Radius));

	const float DesiredSpeed = FMath::Min(
		MovementParams->GenerateDesiredSpeed(MovementStyle, MassContext.GetEntity().Index),
		MovementParams->MaxSpeed);

	MoveTarget->CreateNewAction(EMassMovementAction::Move, *World);
	if (!UE::MassNavigation::ActivateActionMove(
			*World,
			Context.GetOwner(),
			MassContext.GetEntity(),
			*ZoneGraphSubsystem,
			*LaneLocation,
			Request,
			AgentRadius->Radius,
			DesiredSpeed,
			*MoveTarget,
			*ShortPath,
			*CachedLane))
	{
		OutFailureReason = FString::Printf(TEXT("ActivateMoveFailed lane=%s"), *LaneLocation->LaneHandle.ToString());
		return false;
	}

	if (ShortPath->NumPoints > 0)
	{
		OutMoveTarget = ShortPath->Points[ShortPath->NumPoints - 1].Position;
	}
	else
	{
		OutMoveTarget = MoveTarget->Center;
	}

	return true;
}

bool FNPCMassFleeTask::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(StateHandle);
	Linker.LinkExternalData(IntentHandle);
	Linker.LinkExternalData(ThreatHandle);
	Linker.LinkExternalData(DecisionHandle);
	Linker.LinkExternalData(ReactionHandle);
	Linker.LinkExternalData(BehaviorParametersHandle);
	Linker.LinkExternalData(ActorHandle);
	Linker.LinkExternalData(LaneLocationHandle);
	Linker.LinkExternalData(MoveTargetHandle);
	Linker.LinkExternalData(PathRequestHandle);
	Linker.LinkExternalData(ShortPathHandle);
	Linker.LinkExternalData(CachedLaneHandle);
	Linker.LinkExternalData(AgentRadiusHandle);
	Linker.LinkExternalData(MovementParamsHandle);
	Linker.LinkExternalData(ZoneGraphSubsystemHandle);
	return true;
}

bool FNPCMassAlertTask::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(StateHandle);
	Linker.LinkExternalData(IntentHandle);
	Linker.LinkExternalData(ThreatHandle);
	Linker.LinkExternalData(DecisionHandle);
	Linker.LinkExternalData(ReactionHandle);
	Linker.LinkExternalData(BehaviorParametersHandle);
	Linker.LinkExternalData(ActorHandle);
	Linker.LinkExternalData(LaneLocationHandle);
	Linker.LinkExternalData(MoveTargetHandle);
	Linker.LinkExternalData(ShortPathHandle);
	Linker.LinkExternalData(CachedLaneHandle);
	Linker.LinkExternalData(VelocityHandle);
	Linker.LinkExternalData(DesiredMovementHandle);
	Linker.LinkExternalData(ForceHandle);
	Linker.LinkExternalData(ZoneGraphSubsystemHandle);
	Linker.LinkExternalData(SignalSubsystemHandle);
	return true;
}

void FNPCMassAlertTask::GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const
{
	Builder.AddReadWrite(StateHandle);
	Builder.AddReadWrite(IntentHandle);
	Builder.AddReadWrite(ThreatHandle);
	Builder.AddReadWrite(DecisionHandle);
	Builder.AddReadWrite(ReactionHandle);
	Builder.AddReadOnly(BehaviorParametersHandle);
	Builder.AddReadOnly(ActorHandle);
	Builder.AddReadWrite(LaneLocationHandle);
	Builder.AddReadWrite(MoveTargetHandle);
	Builder.AddReadWrite(ShortPathHandle);
	Builder.AddReadWrite(CachedLaneHandle);
	Builder.AddReadWrite(VelocityHandle);
	Builder.AddReadWrite(DesiredMovementHandle);
	Builder.AddReadWrite(ForceHandle);
	Builder.AddReadOnly(ZoneGraphSubsystemHandle);
	Builder.AddReadWrite(SignalSubsystemHandle);
}

EStateTreeRunStatus FNPCMassAlertTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return ApplyAlert(Context);
}

EStateTreeRunStatus FNPCMassAlertTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return ApplyAlert(Context);
}

EStateTreeRunStatus FNPCMassAlertTask::ApplyAlert(FStateTreeExecutionContext& Context) const
{
	FNPCMassStateFragment& State = Context.GetExternalData(StateHandle);
	FNPCMassIntentFragment& Intent = Context.GetExternalData(IntentHandle);
	FNPCMassThreatFragment& Threat = Context.GetExternalData(ThreatHandle);
	FNPCMassDecisionFragment& Decision = Context.GetExternalData(DecisionHandle);
	FCrowdReactionFragment& Reaction = Context.GetExternalData(ReactionHandle);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);

	FMassZoneGraphLaneLocationFragment* LaneLocation = Context.GetExternalDataPtr(LaneLocationHandle);
	FMassMoveTargetFragment* MoveTarget = Context.GetExternalDataPtr(MoveTargetHandle);
	FMassZoneGraphShortPathFragment* ShortPath = Context.GetExternalDataPtr(ShortPathHandle);
	FMassZoneGraphCachedLaneFragment* CachedLane = Context.GetExternalDataPtr(CachedLaneHandle);
	FMassVelocityFragment* Velocity = Context.GetExternalDataPtr(VelocityHandle);
	FMassDesiredMovementFragment* DesiredMovement = Context.GetExternalDataPtr(DesiredMovementHandle);
	FMassForceFragment* Force = Context.GetExternalDataPtr(ForceHandle);
	const UZoneGraphSubsystem* ZoneGraphSubsystem = Context.GetExternalDataPtr(ZoneGraphSubsystemHandle);
	UMassSignalSubsystem* SignalSubsystem = Context.GetExternalDataPtr(SignalSubsystemHandle);

	const UWorld* World = Context.GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const bool bHasThreatMemory = HasActiveThreatMemory(Threat, BehaviorParameters, Now);
	const ECrowdResolvedReaction DesiredReaction = NPCMassReaction::ResolveDesiredReaction(
		BehaviorParameters,
		Threat.ActiveStimulus,
		Reaction.ReactionProfile);
	const ENPCMassBehaviorState TargetState = NPCMassReaction::ResolveBehaviorState(DesiredReaction);
	const ENPCMassBehaviorIntent TargetIntent = NPCMassReaction::ResolveBehaviorIntent(DesiredReaction);
	const ECrowdReactionState TargetReactionState = NPCMassReaction::ResolveReactionState(DesiredReaction);
	const bool bShouldSurrender = DesiredReaction == ECrowdResolvedReaction::Surrender;
	const bool bShouldAlert = DesiredReaction != ECrowdResolvedReaction::None && DesiredReaction != ECrowdResolvedReaction::Flee;
	const bool bStateChanged = State.CurrentState != TargetState;
	const bool bIntentChanged = Intent.CurrentIntent != TargetIntent;
	const float ConfiguredAlertDuration = InstanceData.OverrideAlertDuration > 0.0f
		? InstanceData.OverrideAlertDuration
		: Reaction.AlertDuration;
	const float AlertDuration = FMath::Max(InstanceData.MinimumAlertDuration, ConfiguredAlertDuration);
	const float SurrenderDuration = FMath::Max(InstanceData.MinimumAlertDuration, Reaction.SurrenderDuration);
	const float ActiveReactionDuration = bShouldSurrender ? SurrenderDuration : AlertDuration;
	const bool bWaitForWeaponDrawnReactionFinish =
		Threat.ActiveStimulus == ENPCThreatStimulusType::WeaponDrawn &&
		DesiredReaction != ECrowdResolvedReaction::None &&
		DesiredReaction != ECrowdResolvedReaction::Flee;
	const float ActiveReactionEndTime =
		bWaitForWeaponDrawnReactionFinish
			? 0.0f
			: (bShouldSurrender ? Reaction.SurrenderEndTime : Reaction.AlertEndTime);
	const bool bAlertFinished = !bWaitForWeaponDrawnReactionFinish && ActiveReactionEndTime > 0.0f && Now >= ActiveReactionEndTime;
	const bool bNewRequest =
		bStateChanged ||
		bIntentChanged ||
		Reaction.bShouldAlert != bShouldAlert ||
		Reaction.bShouldSurrender != bShouldSurrender ||
		Reaction.ReactionState != TargetReactionState ||
		Reaction.DesiredReaction != DesiredReaction;

	if (DesiredReaction == ECrowdResolvedReaction::Flee)
	{
		const bool bHadAlertOwnership =
			Reaction.bShouldAlert ||
			Reaction.bShouldSurrender ||
			Reaction.ReactionState == ECrowdReactionState::Alert ||
			Reaction.ReactionState == ECrowdReactionState::Surrender ||
			Reaction.DesiredReaction == ECrowdResolvedReaction::Alert ||
			Reaction.DesiredReaction == ECrowdResolvedReaction::BackAway ||
			Reaction.DesiredReaction == ECrowdResolvedReaction::CombatReady ||
			Reaction.DesiredReaction == ECrowdResolvedReaction::Surrender;

		if (bHadAlertOwnership)
		{
			ClearReactionRequest(Reaction);
			Intent.MoveTarget = FVector::ZeroVector;
			Intent.bHasMoveTarget = false;

			TraceStateTreeEvent(
				Context,
				ActorHandle,
				TEXT("StateTreeBrain"),
				FString::Printf(
					TEXT("task=Alert redirect=Flee state=%s intent=%s threat=%s fear=%.1f"),
					*GetEnumTraceName(State.CurrentState),
					*GetEnumTraceName(Intent.CurrentIntent),
					*GetEnumTraceName(Threat.ActiveStimulus),
					Threat.CurrentFear));
		}

		return EStateTreeRunStatus::Succeeded;
	}

	if (!bHasThreatMemory)
	{
		const bool bHadAlertState =
			State.CurrentState == ENPCMassBehaviorState::Alert ||
			State.CurrentState == ENPCMassBehaviorState::Surrender ||
			Intent.CurrentIntent == ENPCMassBehaviorIntent::Hold ||
			Intent.CurrentIntent == ENPCMassBehaviorIntent::Surrender ||
			Reaction.bShouldAlert ||
			Reaction.bShouldSurrender ||
			Reaction.ReactionState == ECrowdReactionState::Alert ||
			Reaction.ReactionState == ECrowdReactionState::Surrender;

		if (bHadAlertState)
		{
			ClearReactionRequest(Reaction);
			ClearExpiredThreat(Threat, BehaviorParameters.MinimumFear, Now);
			Intent.MoveTarget = FVector::ZeroVector;
			Intent.bHasMoveTarget = false;

			TraceStateTreeEvent(
				Context,
				ActorHandle,
				TEXT("StateTreeBrain"),
				FString::Printf(
					TEXT("task=Alert completed=Yes reason=ThreatExpired state=%s intent=%s threat=%s fear=%.1f"),
					*GetEnumTraceName(State.CurrentState),
					*GetEnumTraceName(Intent.CurrentIntent),
					*GetEnumTraceName(Threat.ActiveStimulus),
					Threat.CurrentFear));
		}

		return EStateTreeRunStatus::Succeeded;
	}

	if (bStateChanged)
	{
		State.PreviousState = State.CurrentState;
		State.CurrentState = TargetState;
		State.LastReason = GetReasonFromStimulus(Threat.ActiveStimulus);
		State.StateEnteredTime = Now;
		State.LastTransitionTime = Now;
		State.bTransitionLocked = true;
		State.TransitionLockEndTime = Now + FMath::Max(0.0f, BehaviorParameters.StateLockMinSeconds);
		Decision.LastDecisionTime = Now;
		Decision.NextDecisionAllowedTime = Now + FMath::Max(0.0f, BehaviorParameters.DecisionCooldownSeconds);
	}

	if (bIntentChanged)
	{
		Intent.PreviousIntent = Intent.CurrentIntent;
		Intent.CurrentIntent = TargetIntent;
		Intent.LastIntentChangeTime = Now;
		Intent.IntentCooldownEndTime = Now + FMath::Max(0.0f, BehaviorParameters.DecisionCooldownSeconds);
	}

	if (bNewRequest)
	{
		ClearReactionRequest(Reaction);
		Threat.AlertHandledDecisionSerial = Decision.SerialNumber;
		Reaction.bShouldAlert = bShouldAlert;
		Reaction.bShouldSurrender = bShouldSurrender;
		Reaction.ReactionState = TargetReactionState;
		Reaction.DesiredReaction = DesiredReaction;
		Reaction.ThreatLocation = Threat.LastKnownThreatLocation;
		if (bShouldSurrender)
		{
			Reaction.SurrenderEndTime = bWaitForWeaponDrawnReactionFinish ? 0.0f : (Now + ActiveReactionDuration);
			Reaction.AlertEndTime = 0.0f;
		}
		else
		{
			Reaction.AlertEndTime = bWaitForWeaponDrawnReactionFinish ? 0.0f : (Now + ActiveReactionDuration);
			Reaction.SurrenderEndTime = 0.0f;
		}
		Intent.MoveTarget = FVector::ZeroVector;
		Intent.bHasMoveTarget = false;

		// WeaponDrawn one-shot reactions now exit when presentation clears the threat.
		// Other alert states still need a delayed wake-up for timer-based completion.
		if (!bWaitForWeaponDrawnReactionFinish && World && SignalSubsystem)
		{
			SignalSubsystem->DelaySignalEntity(
				UE::Mass::Signals::NewStateTreeTaskRequired,
				static_cast<FMassStateTreeExecutionContext&>(Context).GetEntity(),
				ActiveReactionDuration);
		}
	}

	if (bAlertFinished)
	{
		Reaction.bShouldAlert = false;
		Reaction.bShouldSurrender = false;
		Reaction.ReactionState = ECrowdReactionState::Idle;
		Reaction.DesiredReaction = ECrowdResolvedReaction::None;
		Reaction.AlertEndTime = 0.0f;
		Reaction.SurrenderEndTime = 0.0f;

		TraceStateTreeEvent(
			Context,
			ActorHandle,
			TEXT("StateTreeBrain"),
			FString::Printf(
				TEXT("task=Alert state=%s intent=%s reaction=%s newRequest=%s stand=Yes completed=Yes until=%.2f threat=%s fear=%.1f failure=None"),
				*GetEnumTraceName(State.CurrentState),
				*GetEnumTraceName(Intent.CurrentIntent),
				*GetEnumTraceName(DesiredReaction),
				GetBoolTraceName(bNewRequest),
				Now,
				*GetEnumTraceName(Threat.ActiveStimulus),
				Threat.CurrentFear));

		return EStateTreeRunStatus::Succeeded;
	}

	const bool bNeedsStandAction =
		bNewRequest ||
		MoveTarget == nullptr ||
		MoveTarget->GetCurrentAction() != EMassMovementAction::Stand;

	bool bStandApplied = !bNeedsStandAction;
	FString StandFailureReason;
	if (bNeedsStandAction)
	{
		if (!World)
		{
			StandFailureReason = TEXT("NoWorld");
		}
		else if (!LaneLocation || !MoveTarget || !ShortPath || !CachedLane || !ZoneGraphSubsystem || !LaneLocation->LaneHandle.IsValid())
		{
			StandFailureReason = FString::Printf(
				TEXT("MissingStandFragments lane=%s move=%s short=%s cache=%s zone=%s validLane=%s"),
				GetBoolTraceName(LaneLocation != nullptr),
				GetBoolTraceName(MoveTarget != nullptr),
				GetBoolTraceName(ShortPath != nullptr),
				GetBoolTraceName(CachedLane != nullptr),
				GetBoolTraceName(ZoneGraphSubsystem != nullptr),
				GetBoolTraceName(LaneLocation != nullptr && LaneLocation->LaneHandle.IsValid()));
		}
		else
		{
			MoveTarget->CreateNewAction(EMassMovementAction::Stand, *World);
			bStandApplied = UE::MassNavigation::ActivateActionStand(
				*World,
				Context.GetOwner(),
				static_cast<FMassStateTreeExecutionContext&>(Context).GetEntity(),
				*ZoneGraphSubsystem,
				*LaneLocation,
				0.0f,
				*MoveTarget,
				*ShortPath,
				*CachedLane);

			if (!bStandApplied)
			{
				StandFailureReason = FString::Printf(TEXT("ActivateStandFailed lane=%s"), *LaneLocation->LaneHandle.ToString());
			}
		}
	}

	if (Velocity)
	{
		Velocity->Value = FVector::ZeroVector;
	}

	if (DesiredMovement)
	{
		DesiredMovement->DesiredVelocity = FVector::ZeroVector;
		DesiredMovement->DesiredMaxSpeedOverride = 0.0f;
	}

	if (Force)
	{
		Force->Value = FVector::ZeroVector;
	}

	if (bStateChanged || bIntentChanged || bNewRequest || bNeedsStandAction || bAlertFinished || !StandFailureReason.IsEmpty())
	{
		TraceStateTreeEvent(
			Context,
			ActorHandle,
			TEXT("StateTreeBrain"),
			FString::Printf(
				TEXT("task=Alert state=%s intent=%s newRequest=%s stand=%s completed=%s until=%.2f threat=%s fear=%.1f failure=%s"),
				*GetEnumTraceName(State.CurrentState),
				*GetEnumTraceName(Intent.CurrentIntent),
				GetBoolTraceName(bNewRequest),
				GetBoolTraceName(bStandApplied),
				GetBoolTraceName(bAlertFinished),
				bAlertFinished ? Now : Reaction.AlertEndTime,
				*GetEnumTraceName(Threat.ActiveStimulus),
				Threat.CurrentFear,
				StandFailureReason.IsEmpty() ? TEXT("None") : *StandFailureReason));
	}

	if (!StandFailureReason.IsEmpty())
	{
		return EStateTreeRunStatus::Failed;
	}

	return bAlertFinished ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

void FNPCMassFleeTask::GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const
{
	Builder.AddReadWrite(StateHandle);
	Builder.AddReadWrite(IntentHandle);
	Builder.AddReadWrite(ThreatHandle);
	Builder.AddReadWrite(DecisionHandle);
	Builder.AddReadWrite(ReactionHandle);
	Builder.AddReadOnly(BehaviorParametersHandle);
	Builder.AddReadOnly(ActorHandle);
	Builder.AddReadWrite(LaneLocationHandle);
	Builder.AddReadWrite(MoveTargetHandle);
	Builder.AddReadWrite(PathRequestHandle);
	Builder.AddReadWrite(ShortPathHandle);
	Builder.AddReadWrite(CachedLaneHandle);
	Builder.AddReadOnly(AgentRadiusHandle);
	Builder.AddReadOnly(MovementParamsHandle);
	Builder.AddReadOnly(ZoneGraphSubsystemHandle);
}

EStateTreeRunStatus FNPCMassFleeTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return ApplyFlee(Context) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNPCMassFleeTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return ApplyFlee(Context) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

bool FNPCMassFleeTask::ApplyFlee(FStateTreeExecutionContext& Context) const
{
	FNPCMassStateFragment& State = Context.GetExternalData(StateHandle);
	FNPCMassIntentFragment& Intent = Context.GetExternalData(IntentHandle);
	FNPCMassThreatFragment& Threat = Context.GetExternalData(ThreatHandle);
	FNPCMassDecisionFragment& Decision = Context.GetExternalData(DecisionHandle);
	FCrowdReactionFragment& Reaction = Context.GetExternalData(ReactionHandle);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	const FMassZoneGraphShortPathFragment* ShortPath = Context.GetExternalDataPtr(ShortPathHandle);
	const FMassMoveTargetFragment* MoveTarget = Context.GetExternalDataPtr(MoveTargetHandle);

	const UWorld* World = Context.GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const bool bHasThreatMemory = HasActiveThreatMemory(Threat, BehaviorParameters, Now);
	const float StimulusMemorySeconds = NPCMassBehavior::GetThreatMemorySecondsForStimulus(BehaviorParameters, Threat.ActiveStimulus);
	const float ConfiguredFleeDuration = InstanceData.OverrideFleeDuration > 0.0f
		? InstanceData.OverrideFleeDuration
		: StimulusMemorySeconds;
	const float FleeDuration = FMath::Max(
		FMath::Max(InstanceData.MinimumFleeDuration, Reaction.FleeDuration),
		ConfiguredFleeDuration);

	if (!bHasThreatMemory)
	{
		ClearReactionRequest(Reaction);
		ClearExpiredThreat(Threat, BehaviorParameters.MinimumFear, Now);
		return false;
	}

	if (!HasActiveFleeThreat(Threat, Reaction, BehaviorParameters, Now))
	{
		return false;
	}

	const bool bStateChanged = State.CurrentState != ENPCMassBehaviorState::Flee;
	const bool bIntentChanged = Intent.CurrentIntent != ENPCMassBehaviorIntent::Flee;
	const bool bNewRequest =
		bStateChanged ||
		bIntentChanged ||
		!Reaction.bShouldFlee ||
		Reaction.ReactionState != ECrowdReactionState::Flee ||
		Reaction.DesiredReaction != ECrowdResolvedReaction::Flee ||
		Reaction.RuntimeFleeLastRequestTime < Threat.LastStimulusTime;
	const float FleeEndTime = Threat.LastStimulusTime + FMath::Max(InstanceData.MinimumFleeDuration, FleeDuration);

	if (bStateChanged)
	{
		State.PreviousState = State.CurrentState;
		State.CurrentState = ENPCMassBehaviorState::Flee;
		State.LastReason = GetReasonFromStimulus(Threat.ActiveStimulus);
		State.StateEnteredTime = Now;
		State.LastTransitionTime = Now;
		State.bTransitionLocked = true;
		State.TransitionLockEndTime = Now + FMath::Max(0.0f, BehaviorParameters.StateLockMinSeconds);
		Decision.LastDecisionTime = Now;
		Decision.NextDecisionAllowedTime = Now + FMath::Max(0.0f, BehaviorParameters.DecisionCooldownSeconds);
	}

	if (bIntentChanged)
	{
		Intent.PreviousIntent = Intent.CurrentIntent;
		Intent.CurrentIntent = ENPCMassBehaviorIntent::Flee;
		Intent.LastIntentChangeTime = Now;
		Intent.IntentCooldownEndTime = Now + FMath::Max(0.0f, BehaviorParameters.DecisionCooldownSeconds);
	}

	Reaction.bShouldAlert = false;
	Reaction.bShouldSurrender = false;
	Reaction.bShouldFlee = true;
	Reaction.ReactionState = ECrowdReactionState::Flee;
	Reaction.DesiredReaction = ECrowdResolvedReaction::Flee;
	Reaction.ThreatLocation = Threat.LastKnownThreatLocation;
	Reaction.FleeEndTime = FleeEndTime;
	Reaction.bRuntimeFleeRequested = true;
	Reaction.RuntimeFleeEndTime = FleeEndTime;
	Reaction.RuntimeFleeThreatLocation = Threat.LastKnownThreatLocation;

	if (bNewRequest)
	{
		Reaction.FleeTargetLocation = FVector::ZeroVector;
		Reaction.bHasFleeTarget = false;
		Reaction.RuntimeFleeLastRequestTime = Now;
		Reaction.RuntimeFleeLastProgressTime = -1000.0f;
		Reaction.RuntimeFleeTargetLocation = FVector::ZeroVector;
		Reaction.RuntimeFleeLastProgressLocation = FVector::ZeroVector;
		Reaction.bHasRuntimeFleeTarget = false;
	}

	const bool bNeedsMoveRequest =
		bNewRequest ||
		!Intent.bHasMoveTarget ||
		MoveTarget == nullptr ||
		ShortPath == nullptr ||
		MoveTarget->GetCurrentAction() != EMassMovementAction::Move ||
		ShortPath->IsDone();

	FVector RequestedMoveTarget = Intent.MoveTarget;
	FString MoveFailureReason;
	const bool bRequestedMove = bNeedsMoveRequest && RequestFleeMove(Context, Threat.LastKnownThreatLocation, RequestedMoveTarget, MoveFailureReason);
	if (bRequestedMove)
	{
		Intent.MoveTarget = RequestedMoveTarget;
		Intent.bHasMoveTarget = true;
		Reaction.FleeTargetLocation = RequestedMoveTarget;
		Reaction.bHasFleeTarget = true;
		Reaction.RuntimeFleeTargetLocation = RequestedMoveTarget;
		Reaction.RuntimeFleeLastProgressLocation = RequestedMoveTarget;
		Reaction.bHasRuntimeFleeTarget = true;
	}

	if (bStateChanged || bIntentChanged || bNewRequest || bRequestedMove || !MoveFailureReason.IsEmpty())
	{
		TraceStateTreeEvent(
			Context,
			ActorHandle,
			TEXT("StateTreeBrain"),
			FString::Printf(
				TEXT("task=Flee state=%s intent=%s newRequest=%s moveRequested=%s target=%s failure=%s until=%.2f threat=%s fear=%.1f"),
				*GetEnumTraceName(State.CurrentState),
				*GetEnumTraceName(Intent.CurrentIntent),
				GetBoolTraceName(bNewRequest),
				GetBoolTraceName(bRequestedMove),
				bRequestedMove ? *RequestedMoveTarget.ToCompactString() : TEXT("None"),
				MoveFailureReason.IsEmpty() ? TEXT("None") : *MoveFailureReason,
				FleeEndTime,
				*GetEnumTraceName(Threat.ActiveStimulus),
				Threat.CurrentFear));
	}

	return true;
}

bool FNPCMassFleeTask::RequestFleeMove(
	FStateTreeExecutionContext& Context,
	const FVector& ThreatLocation,
	FVector& OutMoveTarget,
	FString& OutFailureReason) const
{
	FMassStateTreeExecutionContext& MassContext = static_cast<FMassStateTreeExecutionContext&>(Context);
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);

	FMassZoneGraphLaneLocationFragment* LaneLocation = Context.GetExternalDataPtr(LaneLocationHandle);
	FMassMoveTargetFragment* MoveTarget = Context.GetExternalDataPtr(MoveTargetHandle);
	FMassZoneGraphPathRequestFragment* PathRequest = Context.GetExternalDataPtr(PathRequestHandle);
	FMassZoneGraphShortPathFragment* ShortPath = Context.GetExternalDataPtr(ShortPathHandle);
	FMassZoneGraphCachedLaneFragment* CachedLane = Context.GetExternalDataPtr(CachedLaneHandle);
	const FAgentRadiusFragment* AgentRadius = Context.GetExternalDataPtr(AgentRadiusHandle);
	const FMassMovementParameters* MovementParams = Context.GetExternalDataPtr(MovementParamsHandle);
	const UZoneGraphSubsystem* ZoneGraphSubsystem = Context.GetExternalDataPtr(ZoneGraphSubsystemHandle);

	if (!LaneLocation || !MoveTarget || !PathRequest || !ShortPath || !CachedLane || !AgentRadius || !MovementParams || !ZoneGraphSubsystem)
	{
		OutFailureReason = FString::Printf(
			TEXT("MissingFragments lane=%s move=%s path=%s short=%s cache=%s radius=%s movement=%s zone=%s"),
			GetBoolTraceName(LaneLocation != nullptr),
			GetBoolTraceName(MoveTarget != nullptr),
			GetBoolTraceName(PathRequest != nullptr),
			GetBoolTraceName(ShortPath != nullptr),
			GetBoolTraceName(CachedLane != nullptr),
			GetBoolTraceName(AgentRadius != nullptr),
			GetBoolTraceName(MovementParams != nullptr),
			GetBoolTraceName(ZoneGraphSubsystem != nullptr));
		return false;
	}

	if (!LaneLocation->LaneHandle.IsValid())
	{
		OutFailureReason = TEXT("InvalidLane");
		return false;
	}

	const UWorld* World = Context.GetWorld();
	if (!World)
	{
		OutFailureReason = TEXT("NoWorld");
		return false;
	}

	const FZoneGraphStorage* ZoneGraphStorage = ZoneGraphSubsystem->GetZoneGraphStorage(LaneLocation->LaneHandle.DataHandle);
	if (!ZoneGraphStorage)
	{
		OutFailureReason = FString::Printf(TEXT("NoZoneGraphStorage lane=%s"), *LaneLocation->LaneHandle.ToString());
		return false;
	}

	FZoneGraphLaneLocation CurrentLocation;
	if (!UE::ZoneGraph::Query::CalculateLocationAlongLane(
			*ZoneGraphStorage,
			LaneLocation->LaneHandle,
			LaneLocation->DistanceAlongLane,
			CurrentLocation))
	{
		OutFailureReason = FString::Printf(TEXT("CalculateCurrentLaneLocationFailed lane=%s"), *LaneLocation->LaneHandle.ToString());
		return false;
	}

	const FVector AwayFromThreat = (CurrentLocation.Position - ThreatLocation).GetSafeNormal2D();
	const float ForwardDot = FVector::DotProduct(CurrentLocation.Tangent.GetSafeNormal2D(), AwayFromThreat);
	const bool bMoveReverse = ForwardDot < 0.0f;
	const float DirectionSign = bMoveReverse ? -1.0f : 1.0f;
	const float TunedFleeDistance = InstanceData.bUseReactionMovementSettings
		? BehaviorParameters.FleeDistance
		: InstanceData.FleeDistance;
	const FMassMovementStyleRef MovementStyle = ResolveMovementStyle(
		*MovementParams,
		InstanceData.bUseReactionMovementSettings ? BehaviorParameters.FleeMovementStyle : InstanceData.MovementStyle);
	const float SafeFleeDistance = FMath::Max(100.0f, TunedFleeDistance);
	const float RequestedDistance = LaneLocation->DistanceAlongLane + DirectionSign * SafeFleeDistance;
	float TargetDistance = FMath::Clamp(RequestedDistance, 0.0f, LaneLocation->LaneLength);
	FZoneGraphLaneHandle NextLane;
	EZoneLaneLinkType NextExitLinkType = EZoneLaneLinkType::None;

	if (!bMoveReverse && RequestedDistance >= LaneLocation->LaneLength - 1.0f)
	{
		if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Outgoing, NextLane))
		{
			NextExitLinkType = EZoneLaneLinkType::Outgoing;
			TargetDistance = LaneLocation->LaneLength;
		}
		else if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Adjacent, NextLane))
		{
			NextExitLinkType = EZoneLaneLinkType::Adjacent;
			TargetDistance = LaneLocation->DistanceAlongLane;
		}
	}
	else if (bMoveReverse && RequestedDistance <= 1.0f)
	{
		if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Incoming, NextLane))
		{
			NextExitLinkType = EZoneLaneLinkType::Incoming;
			TargetDistance = 0.0f;
		}
		else if (ChooseLinkedLane(*ZoneGraphStorage, LaneLocation->LaneHandle, EZoneLaneLinkType::Adjacent, NextLane))
		{
			NextExitLinkType = EZoneLaneLinkType::Adjacent;
			TargetDistance = LaneLocation->DistanceAlongLane;
		}
	}

	if (FMath::IsNearlyEqual(TargetDistance, LaneLocation->DistanceAlongLane, 5.0f) && !NextLane.IsValid())
	{
		OutFailureReason = FString::Printf(TEXT("NoFleeDistance lane=%s reverse=%s"), *LaneLocation->LaneHandle.ToString(), GetBoolTraceName(bMoveReverse));
		return false;
	}

	PrepareMoveRequestFromCurrentLane(CurrentLocation, *MoveTarget, *PathRequest, *ShortPath);

	FZoneGraphShortPathRequest& Request = PathRequest->PathRequest;
	Request.StartPosition = CurrentLocation.Position;
	Request.bMoveReverse = bMoveReverse;
	Request.TargetDistance = TargetDistance;
	Request.NextLaneHandle = NextLane;
	Request.NextExitLinkType = NextExitLinkType;
	Request.EndOfPathIntent = EMassMovementAction::Move;
	Request.AnticipationDistance.Set(50.0f);
	Request.EndOfPathOffset.Set(FMath::RandRange(-AgentRadius->Radius, AgentRadius->Radius));

	const float DesiredSpeed = FMath::Min(
		MovementParams->GenerateDesiredSpeed(MovementStyle, MassContext.GetEntity().Index),
		MovementParams->MaxSpeed);

	MoveTarget->CreateNewAction(EMassMovementAction::Move, *World);
	if (!UE::MassNavigation::ActivateActionMove(
			*World,
			Context.GetOwner(),
			MassContext.GetEntity(),
			*ZoneGraphSubsystem,
			*LaneLocation,
			Request,
			AgentRadius->Radius,
			DesiredSpeed,
			*MoveTarget,
			*ShortPath,
			*CachedLane))
	{
		OutFailureReason = FString::Printf(TEXT("ActivateMoveFailed lane=%s reverse=%s"), *LaneLocation->LaneHandle.ToString(), GetBoolTraceName(bMoveReverse));
		return false;
	}

	if (ShortPath->NumPoints > 0)
	{
		OutMoveTarget = ShortPath->Points[ShortPath->NumPoints - 1].Position;
	}
	else
	{
		OutMoveTarget = MoveTarget->Center;
	}

	return true;
}
