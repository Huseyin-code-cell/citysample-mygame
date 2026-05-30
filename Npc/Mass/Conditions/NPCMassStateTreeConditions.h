#pragma once

#include "CoreMinimal.h"
#include "StateTreeConditionBase.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "NPCMassStateTreeConditions.generated.h"

struct FStateTreeLinker;

UENUM(BlueprintType)
enum class ENPCMassThreatConditionMode : uint8
{
	SpecificStimulus   UMETA(DisplayName = "Specific Stimulus"),
	WantsAlert         UMETA(DisplayName = "Wants Alert"),
	WantsImmediateFlee UMETA(DisplayName = "Wants Immediate Flee"),
	WantsAnyFlee       UMETA(DisplayName = "Wants Any Flee")
};

USTRUCT()
struct CITYSAMPLE_API FNPCMassHasThreatConditionInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Parameter)
	ENPCMassThreatConditionMode Mode = ENPCMassThreatConditionMode::SpecificStimulus;

	UPROPERTY(EditAnywhere, Category = Parameter)
	ENPCThreatStimulusType RequiredStimulus = ENPCThreatStimulusType::WeaponDrawn;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float MinimumFear = 0.0f;
};

USTRUCT(meta = (DisplayName = "NPC Has Active Threat"))
struct CITYSAMPLE_API FNPCMassHasThreatCondition : public FStateTreeConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNPCMassHasThreatConditionInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

	UPROPERTY(EditAnywhere, Category = Condition)
	bool bInvert = false;

protected:
	TStateTreeExternalDataHandle<FNPCMassThreatFragment> ThreatHandle;
	TStateTreeExternalDataHandle<FNPCMassDecisionFragment> DecisionHandle;
	TStateTreeExternalDataHandle<FCrowdReactionFragment> ReactionHandle;
	TStateTreeExternalDataHandle<FNPCMassBehaviorParameters> BehaviorParametersHandle;
};
