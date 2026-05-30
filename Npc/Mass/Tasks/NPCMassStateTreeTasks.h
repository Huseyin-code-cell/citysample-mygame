#pragma once

#include "CoreMinimal.h"
#include "MassMovementTypes.h"
#include "MassStateTreeTypes.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "NPCMassStateTreeTasks.generated.h"

struct FAgentRadiusFragment;
struct FMassActorFragment;
struct FMassDesiredMovementFragment;
struct FMassForceFragment;
struct FMassMoveTargetFragment;
struct FMassMovementParameters;
struct FMassVelocityFragment;
struct FMassZoneGraphCachedLaneFragment;
struct FMassZoneGraphLaneLocationFragment;
struct FMassZoneGraphPathRequestFragment;
struct FMassZoneGraphShortPathFragment;
struct FStateTreeLinker;
class UZoneGraphSubsystem;
class UMassSignalSubsystem;
namespace UE::MassBehavior
{
	struct FStateTreeDependencyBuilder;
}

USTRUCT()
struct CITYSAMPLE_API FNPCMassIdleTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Parameter)
	ENPCMassDecisionReason Reason = ENPCMassDecisionReason::ManualReset;

	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bUseReactionMovementSettings = true;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "50.0"))
	float MoveDistance = 500.0f;

	UPROPERTY(EditAnywhere, Category = Parameter)
	FMassMovementStyleRef MovementStyle;
};

USTRUCT(meta = (DisplayName = "NPC Ambient Walk"))
struct CITYSAMPLE_API FNPCMassIdleTask : public FMassStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNPCMassIdleTaskInstanceData;

	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const override;

protected:
	void ApplyIdle(FStateTreeExecutionContext& Context) const;
	bool RequestAmbientMove(FStateTreeExecutionContext& Context, bool bPreferAwayFromThreat, const FVector& AvoidLocation, FVector& OutMoveTarget, FString& OutFailureReason) const;

	TStateTreeExternalDataHandle<FNPCMassStateFragment> StateHandle;
	TStateTreeExternalDataHandle<FNPCMassIntentFragment> IntentHandle;
	TStateTreeExternalDataHandle<FNPCMassThreatFragment> ThreatHandle;
	TStateTreeExternalDataHandle<FNPCMassDecisionFragment> DecisionHandle;
	TStateTreeExternalDataHandle<FCrowdReactionFragment> ReactionHandle;
	TStateTreeExternalDataHandle<FNPCMassBehaviorParameters> BehaviorParametersHandle;
	TStateTreeExternalDataHandle<FMassActorFragment, EStateTreeExternalDataRequirement::Optional> ActorHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphLaneLocationFragment, EStateTreeExternalDataRequirement::Optional> LaneLocationHandle;
	TStateTreeExternalDataHandle<FMassMoveTargetFragment, EStateTreeExternalDataRequirement::Optional> MoveTargetHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphPathRequestFragment, EStateTreeExternalDataRequirement::Optional> PathRequestHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphShortPathFragment, EStateTreeExternalDataRequirement::Optional> ShortPathHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphCachedLaneFragment, EStateTreeExternalDataRequirement::Optional> CachedLaneHandle;
	TStateTreeExternalDataHandle<FAgentRadiusFragment, EStateTreeExternalDataRequirement::Optional> AgentRadiusHandle;
	TStateTreeExternalDataHandle<FMassMovementParameters, EStateTreeExternalDataRequirement::Optional> MovementParamsHandle;
	TStateTreeExternalDataHandle<UZoneGraphSubsystem, EStateTreeExternalDataRequirement::Optional> ZoneGraphSubsystemHandle;
};

USTRUCT()
struct CITYSAMPLE_API FNPCMassAlertTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float OverrideAlertDuration = 0.0f;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float MinimumAlertDuration = 0.15f;
};

USTRUCT(meta = (DisplayName = "NPC Alert"))
struct CITYSAMPLE_API FNPCMassAlertTask : public FMassStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNPCMassAlertTaskInstanceData;

	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const override;

protected:
	EStateTreeRunStatus ApplyAlert(FStateTreeExecutionContext& Context) const;

	TStateTreeExternalDataHandle<FNPCMassStateFragment> StateHandle;
	TStateTreeExternalDataHandle<FNPCMassIntentFragment> IntentHandle;
	TStateTreeExternalDataHandle<FNPCMassThreatFragment> ThreatHandle;
	TStateTreeExternalDataHandle<FNPCMassDecisionFragment> DecisionHandle;
	TStateTreeExternalDataHandle<FCrowdReactionFragment> ReactionHandle;
	TStateTreeExternalDataHandle<FNPCMassBehaviorParameters> BehaviorParametersHandle;
	TStateTreeExternalDataHandle<FMassActorFragment, EStateTreeExternalDataRequirement::Optional> ActorHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphLaneLocationFragment, EStateTreeExternalDataRequirement::Optional> LaneLocationHandle;
	TStateTreeExternalDataHandle<FMassMoveTargetFragment, EStateTreeExternalDataRequirement::Optional> MoveTargetHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphShortPathFragment, EStateTreeExternalDataRequirement::Optional> ShortPathHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphCachedLaneFragment, EStateTreeExternalDataRequirement::Optional> CachedLaneHandle;
	TStateTreeExternalDataHandle<FMassVelocityFragment, EStateTreeExternalDataRequirement::Optional> VelocityHandle;
	TStateTreeExternalDataHandle<FMassDesiredMovementFragment, EStateTreeExternalDataRequirement::Optional> DesiredMovementHandle;
	TStateTreeExternalDataHandle<FMassForceFragment, EStateTreeExternalDataRequirement::Optional> ForceHandle;
	TStateTreeExternalDataHandle<UZoneGraphSubsystem, EStateTreeExternalDataRequirement::Optional> ZoneGraphSubsystemHandle;
	TStateTreeExternalDataHandle<UMassSignalSubsystem, EStateTreeExternalDataRequirement::Optional> SignalSubsystemHandle;
};

USTRUCT()
struct CITYSAMPLE_API FNPCMassFleeTaskInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float OverrideFleeDuration = 0.0f;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "0.0"))
	float MinimumFleeDuration = 0.25f;

	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bUseReactionMovementSettings = true;

	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = "100.0"))
	float FleeDistance = 1200.0f;

	UPROPERTY(EditAnywhere, Category = Parameter)
	FMassMovementStyleRef MovementStyle;
};

USTRUCT(meta = (DisplayName = "NPC Request Flee"))
struct CITYSAMPLE_API FNPCMassFleeTask : public FMassStateTreeTaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNPCMassFleeTaskInstanceData;

	virtual bool Link(FStateTreeLinker& Linker) override;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void GetDependencies(UE::MassBehavior::FStateTreeDependencyBuilder& Builder) const override;

protected:
	bool ApplyFlee(FStateTreeExecutionContext& Context) const;
	bool RequestFleeMove(FStateTreeExecutionContext& Context, const FVector& ThreatLocation, FVector& OutMoveTarget, FString& OutFailureReason) const;

	TStateTreeExternalDataHandle<FNPCMassStateFragment> StateHandle;
	TStateTreeExternalDataHandle<FNPCMassIntentFragment> IntentHandle;
	TStateTreeExternalDataHandle<FNPCMassThreatFragment> ThreatHandle;
	TStateTreeExternalDataHandle<FNPCMassDecisionFragment> DecisionHandle;
	TStateTreeExternalDataHandle<FCrowdReactionFragment> ReactionHandle;
	TStateTreeExternalDataHandle<FNPCMassBehaviorParameters> BehaviorParametersHandle;
	TStateTreeExternalDataHandle<FMassActorFragment, EStateTreeExternalDataRequirement::Optional> ActorHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphLaneLocationFragment, EStateTreeExternalDataRequirement::Optional> LaneLocationHandle;
	TStateTreeExternalDataHandle<FMassMoveTargetFragment, EStateTreeExternalDataRequirement::Optional> MoveTargetHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphPathRequestFragment, EStateTreeExternalDataRequirement::Optional> PathRequestHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphShortPathFragment, EStateTreeExternalDataRequirement::Optional> ShortPathHandle;
	TStateTreeExternalDataHandle<FMassZoneGraphCachedLaneFragment, EStateTreeExternalDataRequirement::Optional> CachedLaneHandle;
	TStateTreeExternalDataHandle<FAgentRadiusFragment, EStateTreeExternalDataRequirement::Optional> AgentRadiusHandle;
	TStateTreeExternalDataHandle<FMassMovementParameters, EStateTreeExternalDataRequirement::Optional> MovementParamsHandle;
	TStateTreeExternalDataHandle<UZoneGraphSubsystem, EStateTreeExternalDataRequirement::Optional> ZoneGraphSubsystemHandle;
};
