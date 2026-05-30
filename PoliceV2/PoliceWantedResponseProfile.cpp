#include "MyGame/PoliceV2/PoliceWantedResponseProfile.h"

UPoliceWantedResponseProfile::UPoliceWantedResponseProfile()
{
	WantedRules = {
		FPoliceWantedLevelResponseRule{1, 1, 1.8f, 7000.0f, 1800.0f, 10.0f, 8.0f, EPolicePursuitV2Aggression::Restrained, false, false, false, 30.0f, 18.0f},
		FPoliceWantedLevelResponseRule{2, 2, 1.4f, 6800.0f, 1700.0f, 14.0f, 12.0f, EPolicePursuitV2Aggression::Standard, true, false, false, 28.0f, 18.0f},
		FPoliceWantedLevelResponseRule{3, 3, 1.0f, 6400.0f, 1600.0f, 18.0f, 16.0f, EPolicePursuitV2Aggression::HardRealistic, true, false, true, 24.0f, 16.0f},
		FPoliceWantedLevelResponseRule{4, 4, 0.8f, 6100.0f, 1500.0f, 22.0f, 20.0f, EPolicePursuitV2Aggression::HardRealistic, true, true, true, 22.0f, 14.0f},
		FPoliceWantedLevelResponseRule{5, 5, 0.6f, 5800.0f, 1400.0f, 28.0f, 26.0f, EPolicePursuitV2Aggression::HardRealistic, true, true, true, 18.0f, 12.0f}
	};
}

const FPoliceWantedLevelResponseRule* UPoliceWantedResponseProfile::FindRuleForWantedLevel(const int32 WantedLevel) const
{
	const FPoliceWantedLevelResponseRule* BestRule = nullptr;
	for (const FPoliceWantedLevelResponseRule& Rule : WantedRules)
	{
		if (Rule.WantedLevel <= WantedLevel && (!BestRule || Rule.WantedLevel > BestRule->WantedLevel))
		{
			BestRule = &Rule;
		}
	}

	if (!BestRule && WantedRules.Num() > 0)
	{
		BestRule = &WantedRules[0];
	}

	return BestRule;
}

FPoliceWantedLevelResponseRule UPoliceWantedResponseProfile::GetRuleForWantedLevel(const int32 WantedLevel) const
{
	if (const FPoliceWantedLevelResponseRule* Rule = FindRuleForWantedLevel(WantedLevel))
	{
		return *Rule;
	}

	return FPoliceWantedLevelResponseRule();
}
