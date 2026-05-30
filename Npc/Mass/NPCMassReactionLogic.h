#pragma once

#include "CoreMinimal.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"

namespace NPCMassReaction
{
	FORCEINLINE ECrowdResolvedReaction ResolveAlertReaction(const ECrowdReactionProfile ReactionProfile)
	{
		switch (ReactionProfile)
		{
		case ECrowdReactionProfile::Compliant:
			return ECrowdResolvedReaction::Surrender;

		case ECrowdReactionProfile::Brave:
			return ECrowdResolvedReaction::BackAway;

		case ECrowdReactionProfile::Hostile:
			return ECrowdResolvedReaction::CombatReady;

		case ECrowdReactionProfile::Coward:
		default:
			return ECrowdResolvedReaction::Alert;
		}
	}

	FORCEINLINE ECrowdResolvedReaction ResolveDesiredReaction(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType,
		const ECrowdReactionProfile ReactionProfile)
	{
		switch (NPCMassBehavior::GetThreatResponseForStimulus(BehaviorParameters, StimulusType))
		{
		case ENPCMassThreatResponseMode::AlertThenFlee:
			return ResolveAlertReaction(ReactionProfile);

		case ENPCMassThreatResponseMode::DirectFlee:
			return ECrowdResolvedReaction::Flee;

		case ENPCMassThreatResponseMode::Ignore:
		default:
			return ECrowdResolvedReaction::None;
		}
	}

	FORCEINLINE bool WantsAnyFlee(
		const FNPCMassBehaviorParameters& BehaviorParameters,
		const ENPCThreatStimulusType StimulusType,
		const ECrowdReactionProfile ReactionProfile)
	{
		switch (NPCMassBehavior::GetThreatResponseForStimulus(BehaviorParameters, StimulusType))
		{
		case ENPCMassThreatResponseMode::DirectFlee:
			return true;

		case ENPCMassThreatResponseMode::AlertThenFlee:
			if (StimulusType == ENPCThreatStimulusType::WeaponDrawn)
			{
				return false;
			}

			return ReactionProfile == ECrowdReactionProfile::Coward;

		case ENPCMassThreatResponseMode::Ignore:
		default:
			return false;
		}
	}

	FORCEINLINE ENPCMassBehaviorState ResolveBehaviorState(const ECrowdResolvedReaction DesiredReaction)
	{
		switch (DesiredReaction)
		{
		case ECrowdResolvedReaction::Surrender:
			return ENPCMassBehaviorState::Surrender;

		case ECrowdResolvedReaction::Flee:
			return ENPCMassBehaviorState::Flee;

		case ECrowdResolvedReaction::Alert:
		case ECrowdResolvedReaction::BackAway:
		case ECrowdResolvedReaction::CombatReady:
			return ENPCMassBehaviorState::Alert;

		case ECrowdResolvedReaction::None:
		default:
			return ENPCMassBehaviorState::Idle;
		}
	}

	FORCEINLINE ENPCMassBehaviorIntent ResolveBehaviorIntent(const ECrowdResolvedReaction DesiredReaction)
	{
		switch (DesiredReaction)
		{
		case ECrowdResolvedReaction::Surrender:
			return ENPCMassBehaviorIntent::Surrender;

		case ECrowdResolvedReaction::Flee:
			return ENPCMassBehaviorIntent::Flee;

		case ECrowdResolvedReaction::Alert:
		case ECrowdResolvedReaction::BackAway:
		case ECrowdResolvedReaction::CombatReady:
			return ENPCMassBehaviorIntent::Hold;

		case ECrowdResolvedReaction::None:
		default:
			return ENPCMassBehaviorIntent::None;
		}
	}

	FORCEINLINE ECrowdReactionState ResolveReactionState(const ECrowdResolvedReaction DesiredReaction)
	{
		switch (DesiredReaction)
		{
		case ECrowdResolvedReaction::Surrender:
			return ECrowdReactionState::Surrender;

		case ECrowdResolvedReaction::Flee:
			return ECrowdReactionState::Flee;

		case ECrowdResolvedReaction::Alert:
		case ECrowdResolvedReaction::BackAway:
		case ECrowdResolvedReaction::CombatReady:
			return ECrowdReactionState::Alert;

		case ECrowdResolvedReaction::None:
		default:
			return ECrowdReactionState::Idle;
		}
	}
}
