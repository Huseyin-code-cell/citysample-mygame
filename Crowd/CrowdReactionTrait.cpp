#include "MyGame/Crowd/CrowdReactionTrait.h"

#include "MassEntityUtils.h"
#include "MassEntityTemplateRegistry.h"
#include "Math/UnrealMathUtility.h"
#include "MyGame/Crime/CrimeSettings.h"

UCrowdReactionTrait::UCrowdReactionTrait()
{
	AmbientMovementStyle.Name = TEXT("Walk");
	FleeMovementStyle.Name = TEXT("Walk Panic");
}

void UCrowdReactionTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	FMassEntityManager& EntityManager = UE::Mass::Utils::GetEntityManagerChecked(World);
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();

	const float ConfigAlertDuration = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->AlertDuration) : DefaultAlertDuration;
	const float ConfigSurrenderDuration = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->SurrenderDuration) : 3.0f;
	const float ConfigFleeDuration = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->FleeDuration) : DefaultFleeDuration;
	const float ConfigInitialFear = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->InitialFear) : DefaultInitialFear;
	const float ConfigMinimumFear = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->MinimumFear) : MinimumFear;
	const float ConfigMaximumFear = CrimeSettings ? FMath::Max(ConfigMinimumFear, CrimeSettings->MaximumFear) : FMath::Max(MinimumFear, MaximumFear);
	const float ConfigFearRecovery = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->FearRecoveryPerSecond) : FearRecoveryPerSecond;
	const float ConfigThreatMemory = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->ThreatMemorySeconds) : ThreatMemorySeconds;
	const float ConfigDecisionCooldown = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->DecisionCooldownSeconds) : DecisionCooldownSeconds;
	const float ConfigStateLockMin = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->StateLockMinSeconds) : StateLockMinSeconds;
	const float ConfigWeaponDrawnFearImpulse = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WeaponDrawnFearImpulse) : WeaponDrawnFearImpulse;
	const float ConfigGunshotFearImpulse = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->GunshotFearImpulse) : GunshotFearImpulse;
	const float ConfigDamageTakenFearImpulse = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->DamageTakenFearImpulse) : DamageTakenFearImpulse;
	const float ConfigWeaponDrawnThreatMemory = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WeaponDrawnThreatMemorySeconds) : WeaponDrawnThreatMemorySeconds;
	const float ConfigGunshotThreatMemory = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->GunshotThreatMemorySeconds) : GunshotThreatMemorySeconds;
	const float ConfigDamageTakenThreatMemory = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->DamageTakenThreatMemorySeconds) : DamageTakenThreatMemorySeconds;
	const ENPCMassThreatResponseMode ConfigWeaponDrawnResponse = CrimeSettings ? CrimeSettings->WeaponDrawnResponse : WeaponDrawnResponse;
	const ENPCMassThreatResponseMode ConfigGunshotResponse = CrimeSettings ? CrimeSettings->GunshotResponse : GunshotResponse;
	const ENPCMassThreatResponseMode ConfigDamageTakenResponse = CrimeSettings ? CrimeSettings->DamageTakenResponse : DamageTakenResponse;
	const float ConfigFleeDistance = CrimeSettings ? FMath::Max(100.0f, CrimeSettings->FleeDistance) : FleeDistance;
	const float ConfigPostFleeAvoidance = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->PostFleeAvoidanceSeconds) : PostFleeAvoidanceSeconds;

	FCrowdReactionFragment& ReactionFragment = BuildContext.AddFragment_GetRef<FCrowdReactionFragment>();
	FNPCMassStateFragment& CoreStateFragment = BuildContext.AddFragment_GetRef<FNPCMassStateFragment>();
	FNPCMassIntentFragment& CoreIntentFragment = BuildContext.AddFragment_GetRef<FNPCMassIntentFragment>();
	FNPCMassThreatFragment& CoreThreatFragment = BuildContext.AddFragment_GetRef<FNPCMassThreatFragment>();
	FNPCMassDecisionFragment& CoreDecisionFragment = BuildContext.AddFragment_GetRef<FNPCMassDecisionFragment>();

	ReactionFragment.bShouldAlert = false;
	ReactionFragment.bShouldFlee = false;
	ReactionFragment.bShouldSurrender = false;
	ReactionFragment.bProfileInitialized = !bUseRandomProfile;

	ReactionFragment.bWantsRandomProfile = bUseRandomProfile;
	ReactionFragment.ConfigDefaultProfile = DefaultReactionProfile;
	ReactionFragment.ReactionProfile = DefaultReactionProfile;

	ReactionFragment.ThreatLocation = FVector::ZeroVector;
	ReactionFragment.FleeTargetLocation = FVector::ZeroVector;
	ReactionFragment.bHasFleeTarget = false;
	ReactionFragment.bRuntimeFleeRequested = false;
	ReactionFragment.RuntimeFleeEndTime = 0.0f;
	ReactionFragment.RuntimeFleeLastRequestTime = -1000.0f;
	ReactionFragment.RuntimeFleeLastProgressTime = -1000.0f;
	ReactionFragment.RuntimeFleeThreatLocation = FVector::ZeroVector;
	ReactionFragment.RuntimeFleeTargetLocation = FVector::ZeroVector;
	ReactionFragment.RuntimeFleeLastProgressLocation = FVector::ZeroVector;
	ReactionFragment.bHasRuntimeFleeTarget = false;
	ReactionFragment.ReactionState = ECrowdReactionState::Idle;
	ReactionFragment.DesiredReaction = ECrowdResolvedReaction::None;

	ReactionFragment.AlertEndTime = 0.0f;
	ReactionFragment.AlertDuration = ConfigAlertDuration;

	ReactionFragment.SurrenderEndTime = 0.0f;
	ReactionFragment.SurrenderDuration = ConfigSurrenderDuration;

	ReactionFragment.FleeEndTime = 0.0f;
	ReactionFragment.FleeDuration = ConfigFleeDuration;

	CoreStateFragment.CurrentState = DefaultCoreState;
	CoreStateFragment.PreviousState = ENPCMassBehaviorState::None;
	CoreStateFragment.LastReason = ENPCMassDecisionReason::Spawn;
	CoreStateFragment.StateEnteredTime = 0.0f;
	CoreStateFragment.LastTransitionTime = 0.0f;
	CoreStateFragment.bTransitionLocked = false;
	CoreStateFragment.TransitionLockEndTime = 0.0f;

	CoreIntentFragment.CurrentIntent = ENPCMassBehaviorIntent::None;
	CoreIntentFragment.PreviousIntent = ENPCMassBehaviorIntent::None;
	CoreIntentFragment.MoveTarget = FVector::ZeroVector;
	CoreIntentFragment.bHasMoveTarget = false;
	CoreIntentFragment.LastIntentChangeTime = 0.0f;
	CoreIntentFragment.IntentCooldownEndTime = 0.0f;
	CoreIntentFragment.PostFleeAvoidLocation = FVector::ZeroVector;
	CoreIntentFragment.PostFleeAvoidUntilTime = 0.0f;
	CoreIntentFragment.bHasPostFleeAvoidLocation = false;

	CoreThreatFragment.ActiveStimulus = ENPCThreatStimulusType::None;
	CoreThreatFragment.SourceActor.Reset();
	CoreThreatFragment.LastKnownThreatLocation = FVector::ZeroVector;
	CoreThreatFragment.StimulusStrength = 0.0f;
	CoreThreatFragment.CurrentFear = FMath::Clamp(ConfigInitialFear, ConfigMinimumFear, ConfigMaximumFear);
	CoreThreatFragment.PendingFear = 0.0f;
	CoreThreatFragment.LastStimulusTime = -1.0f;
	CoreThreatFragment.LastFearUpdateTime = 0.0f;
	CoreThreatFragment.bThreatActive = false;
	CoreThreatFragment.AlertHandledDecisionSerial = 0;

	CoreDecisionFragment.NextDecisionAllowedTime = 0.0f;
	CoreDecisionFragment.LastDecisionTime = 0.0f;
	CoreDecisionFragment.SerialNumber = 0;

	FNPCMassBehaviorParameters BehaviorParameters;
	BehaviorParameters.DefaultState = DefaultCoreState;
	BehaviorParameters.InitialFear = ConfigInitialFear;
	BehaviorParameters.MinimumFear = ConfigMinimumFear;
	BehaviorParameters.MaximumFear = ConfigMaximumFear;
	BehaviorParameters.FearRecoveryPerSecond = ConfigFearRecovery;
	BehaviorParameters.ThreatMemorySeconds = ConfigThreatMemory;
	BehaviorParameters.DecisionCooldownSeconds = ConfigDecisionCooldown;
	BehaviorParameters.StateLockMinSeconds = ConfigStateLockMin;
	BehaviorParameters.WeaponDrawnFearImpulse = ConfigWeaponDrawnFearImpulse;
	BehaviorParameters.GunshotFearImpulse = ConfigGunshotFearImpulse;
	BehaviorParameters.DamageTakenFearImpulse = ConfigDamageTakenFearImpulse;
	BehaviorParameters.WeaponDrawnThreatMemorySeconds = ConfigWeaponDrawnThreatMemory;
	BehaviorParameters.GunshotThreatMemorySeconds = ConfigGunshotThreatMemory;
	BehaviorParameters.DamageTakenThreatMemorySeconds = ConfigDamageTakenThreatMemory;
	BehaviorParameters.WeaponDrawnResponse = ConfigWeaponDrawnResponse;
	BehaviorParameters.GunshotResponse = ConfigGunshotResponse;
	BehaviorParameters.DamageTakenResponse = ConfigDamageTakenResponse;
	BehaviorParameters.AmbientMoveDistance = AmbientMoveDistance;
	BehaviorParameters.AmbientMovementStyle = AmbientMovementStyle;
	BehaviorParameters.FleeDistance = ConfigFleeDistance;
	BehaviorParameters.FleeMovementStyle = FleeMovementStyle;
	BehaviorParameters.PostFleeAvoidanceSeconds = ConfigPostFleeAvoidance;

	const FConstSharedStruct BehaviorSharedFragment = EntityManager.GetOrCreateConstSharedFragment(BehaviorParameters);
	BuildContext.AddConstSharedFragment(BehaviorSharedFragment);
}
