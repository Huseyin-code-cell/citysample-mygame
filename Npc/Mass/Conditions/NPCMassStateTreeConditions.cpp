#include "MyGame/Npc/Mass/Conditions/NPCMassStateTreeConditions.h"

#include "MyGame/Npc/Mass/NPCMassReactionLogic.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeLinker.h"

bool FNPCMassHasThreatCondition::Link(FStateTreeLinker& Linker)
{
	Linker.LinkExternalData(ThreatHandle);
	Linker.LinkExternalData(DecisionHandle);
	Linker.LinkExternalData(ReactionHandle);
	Linker.LinkExternalData(BehaviorParametersHandle);
	return true;
}

bool FNPCMassHasThreatCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData<FInstanceDataType>(*this);
	const FNPCMassThreatFragment& Threat = Context.GetExternalData(ThreatHandle);
	const FNPCMassDecisionFragment& Decision = Context.GetExternalData(DecisionHandle);
	const FCrowdReactionFragment& Reaction = Context.GetExternalData(ReactionHandle);
	const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetExternalData(BehaviorParametersHandle);

	const UWorld* World = Context.GetWorld();
	const float Now = World ? World->GetTimeSeconds() : 0.0f;
	const float ThreatMemorySeconds = NPCMassBehavior::GetThreatMemorySecondsForStimulus(BehaviorParameters, Threat.ActiveStimulus);
	const bool bHasThreatMemory =
		Threat.LastStimulusTime >= 0.0f &&
		(Now - Threat.LastStimulusTime) <= FMath::Max(0.0f, ThreatMemorySeconds);

	bool bStimulusMatches = false;
	switch (InstanceData.Mode)
	{
	case ENPCMassThreatConditionMode::WantsAlert:
		bStimulusMatches =
			NPCMassBehavior::WantsAlert(BehaviorParameters, Threat.ActiveStimulus) &&
			(Decision.SerialNumber == 0 || Threat.AlertHandledDecisionSerial != Decision.SerialNumber);
		break;

	case ENPCMassThreatConditionMode::WantsImmediateFlee:
		bStimulusMatches = NPCMassBehavior::WantsImmediateFlee(BehaviorParameters, Threat.ActiveStimulus);
		break;

	case ENPCMassThreatConditionMode::WantsAnyFlee:
		bStimulusMatches = NPCMassReaction::WantsAnyFlee(
			BehaviorParameters,
			Threat.ActiveStimulus,
			Reaction.ReactionProfile);
		break;

	case ENPCMassThreatConditionMode::SpecificStimulus:
	default:
		bStimulusMatches =
			InstanceData.RequiredStimulus == ENPCThreatStimulusType::None ||
			Threat.ActiveStimulus == InstanceData.RequiredStimulus;
		break;
	}

	const bool bPasses =
		Threat.bThreatActive &&
		bHasThreatMemory &&
		bStimulusMatches &&
		Threat.CurrentFear >= InstanceData.MinimumFear;

	return bPasses ^ bInvert;
}
