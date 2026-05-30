#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MyGame/Npc/Combat/CombatNPCRoleProfileDataAsset.h"
#include "CombatNPCController.generated.h"

class ACombatNPCCharacter;

UENUM()
enum class ECombatNPCLightCoverState : uint8
{
	Inactive,
	MovingToHide,
	Hiding,
	MovingToExpose,
	Exposing,
	ReturningToHide
};

UENUM()
enum class ECombatNPCTacticalMoveState : uint8
{
	None,
	Repositioning,
	Retreating
};

UENUM()
enum class ECombatNPCMassReturnState : uint8
{
	Inactive,
	MovingToMassLane
};

struct FCombatNPCRuntimeSettings
{
	bool bAutoTargetPlayer = false;
	ECombatNPCFireDiscipline FireDiscipline = ECombatNPCFireDiscipline::WeaponDefault;
	float AttackRange = 0.0f;
	float ChaseAcceptanceRadius = 0.0f;
	float LoseTargetDistance = 0.0f;
	bool bChaseVisibleTargetOutsideAttackRange = false;
	float AimDelaySeconds = 0.0f;
	float SemiAutoShotIntervalSeconds = 0.0f;
	float SemiAutoShotIntervalJitterSeconds = 0.0f;
	float SemiAutoDoubleShotChance = 0.0f;
	float SemiAutoDoubleShotDelayMinSeconds = 0.0f;
	float SemiAutoDoubleShotDelayMaxSeconds = 0.0f;
	float SemiAutoPauseChance = 0.0f;
	float SemiAutoPauseExtraDelayMinSeconds = 0.0f;
	float SemiAutoPauseExtraDelayMaxSeconds = 0.0f;
	float AutomaticFireBurstSeconds = 0.0f;
	float AutomaticFireBurstJitterSeconds = 0.0f;
	float AutomaticFireCooldownSeconds = 0.0f;
	float AutomaticFireCooldownJitterSeconds = 0.0f;
	float MoveRequestIntervalSeconds = 0.0f;
	bool bInvestigateLostTarget = false;
	float InvestigationDurationSeconds = 0.0f;
	float InvestigationAcceptanceRadius = 0.0f;
	float InvestigationSearchRadius = 0.0f;
	float InvestigationMinMoveDistance = 0.0f;
	float InvestigationWaitMinSeconds = 0.0f;
	float InvestigationWaitMaxSeconds = 0.0f;
	bool bUseLightCover = false;
	float LightCoverSearchRadius = 0.0f;
	float LightCoverMinMoveDistance = 0.0f;
	float LightCoverExposeDistanceMinCm = 0.0f;
	float LightCoverExposeDistanceMaxCm = 0.0f;
	float LightCoverHideDurationMinSeconds = 0.0f;
	float LightCoverHideDurationMaxSeconds = 0.0f;
	float LightCoverExposeDurationMinSeconds = 0.0f;
	float LightCoverExposeDurationMaxSeconds = 0.0f;
	float LightCoverReuseCooldownMinSeconds = 0.0f;
	float LightCoverReuseCooldownMaxSeconds = 0.0f;
	float LightCoverForcedDurationSeconds = 0.0f;
	bool bUseExposedCombatCover = false;
	float ExposedCombatCoverDelayMinSeconds = 0.0f;
	float ExposedCombatCoverDelayMaxSeconds = 0.0f;
	float ExposedCombatCoverDurationSeconds = 0.0f;
	bool bUseProximityRetreat = false;
	float ProximityRetreatTriggerDistance = 0.0f;
	float ProximityRetreatMoveDistance = 0.0f;
	float ProximityRetreatCooldownSeconds = 0.0f;
	bool bProximityRetreatFireWhileMoving = false;
	bool bUseCombatReposition = false;
	float CombatRepositionRadius = 0.0f;
	float CombatRepositionMinMoveDistance = 0.0f;
	float CombatRepositionDelayMinSeconds = 0.0f;
	float CombatRepositionDelayMaxSeconds = 0.0f;
	float CombatRepositionPreferredDistanceMin = 0.0f;
	float CombatRepositionPreferredDistanceMax = 0.0f;
	float CombatRepositionCooldownMinSeconds = 0.0f;
	float CombatRepositionCooldownMaxSeconds = 0.0f;
	bool bCombatRepositionCanAdvance = false;
	bool bCombatRepositionFireWhileMoving = false;
	bool bUseCombatRepositionGroupSpacing = false;
	float CombatRepositionGroupRadius = 0.0f;
	int32 CombatRepositionMaxSimultaneousGroupMovers = 0;
	float CombatRepositionGroupRetryMinSeconds = 0.0f;
	float CombatRepositionGroupRetryMaxSeconds = 0.0f;
	bool bUseCombatRepositionSectorBias = false;
	float CombatRepositionFlankAngleMinDegrees = 0.0f;
	float CombatRepositionFlankAngleMaxDegrees = 0.0f;
	float CombatRepositionForwardPressureChance = 0.0f;
	float CombatRepositionSectorCrowdingAngleDegrees = 0.0f;
	float CombatRepositionSectorCrowdingPenalty = 0.0f;
	bool bUseSuppressionSupport = false;
	float SuppressionSupportRadius = 0.0f;
	int32 SuppressionMaxSupporters = 0;
	float SuppressionDurationSeconds = 0.0f;
	float SuppressionSemiAutoIntervalMultiplier = 0.0f;
	float SuppressionAutomaticBurstMultiplier = 0.0f;
	float SuppressionAutomaticCooldownMultiplier = 0.0f;
	bool bUseFriendlyFireDiscipline = false;
	float FriendlyFireTraceRadius = 0.0f;
	float FriendlyFireBlockedHoldSeconds = 0.0f;
	float FriendlyFireAdjustmentCooldownSeconds = 0.0f;
	float FriendlyFireAdjustmentDistance = 0.0f;
	float FriendlyFireRiskToleranceChance = 0.0f;
	float FriendlyFireCloseRangeRiskToleranceChance = 0.0f;
	bool bUseFriendlyFireCloseRangePressure = false;
	float FriendlyFireCloseRangePressureDistance = 0.0f;
	float FriendlyFireCloseRangeTraceRadius = 0.0f;
	bool bUseThreatMemoryPressure = false;
	float ThreatMemoryPressureDurationSeconds = 0.0f;
	float ThreatMemoryPressureStartDelaySeconds = 0.0f;
	float ThreatMemoryPressureMoveDelaySeconds = 0.0f;
	float ThreatMemoryPressureMoveRadius = 0.0f;
	float ThreatMemoryPressureMinMoveDistance = 0.0f;
	float ThreatMemoryPressureAdvanceChance = 0.0f;
	bool bThreatMemoryStopFire = false;
	bool bUseControlledSearchSweep = false;
	float SearchSweepRadius = 0.0f;
	float SearchSweepMinMoveDistance = 0.0f;
	float SearchSweepAdvanceChance = 0.0f;
	float SearchSweepFlankAngleMinDegrees = 0.0f;
	float SearchSweepFlankAngleMaxDegrees = 0.0f;
	float SearchSweepCoordinationRadius = 0.0f;
	float SearchSweepSectorCrowdingAngleDegrees = 0.0f;
	float SearchSweepSectorCrowdingPenalty = 0.0f;
	float SearchSweepWaitMinSeconds = 0.0f;
	float SearchSweepWaitMaxSeconds = 0.0f;
	bool bUseSearchSweepContainment = false;
	float SearchSweepContainmentChance = 0.0f;
	float SearchSweepProbeChance = 0.0f;
	float SearchSweepLookAroundRadius = 0.0f;
	float SearchSweepLookAroundIntervalMinSeconds = 0.0f;
	float SearchSweepLookAroundIntervalMaxSeconds = 0.0f;
	bool bUseTargetTrailHunt = false;
	float TargetTrailHuntMaxAgeSeconds = 0.0f;
	int32 TargetTrailHuntLookAheadPoints = 0;
	float TargetTrailHuntMinMoveDistance = 0.0f;
	float TargetTrailHuntAcceptanceRadius = 0.0f;
	float TargetTrailHuntRequestIntervalSeconds = 0.0f;
	float TargetTrailHuntPursuitDistance = 0.0f;
	bool bUseSharedTargetMemory = false;
	float SharedTargetMemoryRadius = 0.0f;
	int32 SharedTargetMemoryMaxReceivers = 0;
	float SharedTargetMemoryRefreshIntervalSeconds = 0.0f;
	float SharedTargetMemoryHoldSeconds = 0.0f;
	float SharedTargetMemoryMoveResetDistance = 0.0f;
	float SharedTargetMemoryPursuitDistance = 0.0f;
	bool bLogInvestigationDebug = false;
};

UCLASS(Blueprintable)
class CITYSAMPLE_API ACombatNPCController : public AAIController
{
	GENERATED_BODY()

public:
	ACombatNPCController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;
	void RequestForcedLightCoverFromDamage(const FVector& ThreatLocation, AActor* DamageCauser);
	void BeginWeaponDrawnWarning(AActor* WarningTarget, float StandDownSeconds, bool bReturnToMassOnStandDown);
	bool AuthorizeCombatFire(AActor* NewTarget, const FVector& ThreatLocation, FName Reason);
	bool BeginRoadblockGuard(AActor* GuardTarget, AActor* SourceVehicle, FVector AnchorLocation, FVector GuardLocation, float LeashRadius, FName Reason);
	bool RequestWarningStandDown(FName Reason);
	bool BeginPassivePoliceCleanup(FName Reason);
	bool IsPassivePoliceCleanupActive() const { return bPassivePoliceCleanupActive; }

	void ApplyRuntimeCombatSettings(const FCombatNPCRuntimeSettings& Settings);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)")
	bool bAutoTargetPlayer = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)")
	ECombatNPCFireDiscipline FireDiscipline = ECombatNPCFireDiscipline::WeaponDefault;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float AttackRange = 1800.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float ChaseAcceptanceRadius = 650.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float LoseTargetDistance = 3200.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)")
	bool bChaseVisibleTargetOutsideAttackRange = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float AimDelaySeconds = 0.25f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoShotIntervalSeconds = 0.45f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoShotIntervalJitterSeconds = 0.12f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)")
	float SemiAutoDoubleShotChance = 0.25f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoDoubleShotDelayMinSeconds = 0.07f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoDoubleShotDelayMaxSeconds = 0.14f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)")
	float SemiAutoPauseChance = 0.18f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoPauseExtraDelayMinSeconds = 0.18f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float SemiAutoPauseExtraDelayMaxSeconds = 0.45f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float AutomaticFireBurstSeconds = 0.65f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float AutomaticFireBurstJitterSeconds = 0.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float AutomaticFireCooldownSeconds = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat Rhythm (Calisma Zamani)", meta = (Units = "s"))
	float AutomaticFireCooldownJitterSeconds = 0.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float MoveRequestIntervalSeconds = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)")
	bool bInvestigateLostTarget = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float InvestigationDurationSeconds = 8.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float InvestigationAcceptanceRadius = 125.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float InvestigationSearchRadius = 500.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "cm"))
	float InvestigationMinMoveDistance = 250.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float InvestigationWaitMinSeconds = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Combat (Calisma Zamani)", meta = (Units = "s"))
	float InvestigationWaitMaxSeconds = 3.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)")
	bool bUseLightCover = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "cm"))
	float LightCoverSearchRadius = 900.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "cm"))
	float LightCoverMinMoveDistance = 350.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "cm"))
	float LightCoverExposeDistanceMinCm = 110.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "cm"))
	float LightCoverExposeDistanceMaxCm = 220.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverHideDurationMinSeconds = 0.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverHideDurationMaxSeconds = 1.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverExposeDurationMinSeconds = 0.85f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverExposeDurationMaxSeconds = 1.75f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverReuseCooldownMinSeconds = 1.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverReuseCooldownMaxSeconds = 3.6f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float LightCoverForcedDurationSeconds = 6.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)")
	bool bUseExposedCombatCover = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float ExposedCombatCoverDelayMinSeconds = 2.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float ExposedCombatCoverDelayMaxSeconds = 4.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Light Cover (Calisma Zamani)", meta = (Units = "s"))
	float ExposedCombatCoverDurationSeconds = 6.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bUseProximityRetreat = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float ProximityRetreatTriggerDistance = 650.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float ProximityRetreatMoveDistance = 450.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float ProximityRetreatCooldownSeconds = 0.85f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bProximityRetreatFireWhileMoving = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bUseCombatReposition = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float CombatRepositionRadius = 500.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float CombatRepositionMinMoveDistance = 180.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionDelayMinSeconds = 1.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionDelayMaxSeconds = 3.4f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float CombatRepositionPreferredDistanceMin = 850.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float CombatRepositionPreferredDistanceMax = 1500.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionCooldownMinSeconds = 1.6f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionCooldownMaxSeconds = 3.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bCombatRepositionCanAdvance = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bCombatRepositionFireWhileMoving = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bUseCombatRepositionGroupSpacing = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "cm"))
	float CombatRepositionGroupRadius = 1400.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	int32 CombatRepositionMaxSimultaneousGroupMovers = 2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionGroupRetryMinSeconds = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "s"))
	float CombatRepositionGroupRetryMaxSeconds = 0.85f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	bool bUseCombatRepositionSectorBias = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "deg"))
	float CombatRepositionFlankAngleMinDegrees = 25.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "deg"))
	float CombatRepositionFlankAngleMaxDegrees = 70.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	float CombatRepositionForwardPressureChance = 0.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)", meta = (Units = "deg"))
	float CombatRepositionSectorCrowdingAngleDegrees = 32.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Tactical Movement (Calisma Zamani)")
	float CombatRepositionSectorCrowdingPenalty = 300.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)")
	bool bUseSuppressionSupport = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)", meta = (Units = "cm"))
	float SuppressionSupportRadius = 1800.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)")
	int32 SuppressionMaxSupporters = 3;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)", meta = (Units = "s"))
	float SuppressionDurationSeconds = 2.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)")
	float SuppressionSemiAutoIntervalMultiplier = 0.65f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)")
	float SuppressionAutomaticBurstMultiplier = 1.25f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Suppression Support (Calisma Zamani)")
	float SuppressionAutomaticCooldownMultiplier = 0.55f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)")
	bool bUseFriendlyFireDiscipline = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "cm"))
	float FriendlyFireTraceRadius = 35.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "s"))
	float FriendlyFireBlockedHoldSeconds = 0.3f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "s"))
	float FriendlyFireAdjustmentCooldownSeconds = 0.8f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "cm"))
	float FriendlyFireAdjustmentDistance = 320.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)")
	float FriendlyFireRiskToleranceChance = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)")
	float FriendlyFireCloseRangeRiskToleranceChance = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)")
	bool bUseFriendlyFireCloseRangePressure = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "cm"))
	float FriendlyFireCloseRangePressureDistance = 900.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Friendly Fire Discipline (Calisma Zamani)", meta = (Units = "cm"))
	float FriendlyFireCloseRangeTraceRadius = 12.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)")
	bool bUseThreatMemoryPressure = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)", meta = (Units = "s"))
	float ThreatMemoryPressureDurationSeconds = 2.4f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)", meta = (Units = "s"))
	float ThreatMemoryPressureStartDelaySeconds = 0.1f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)", meta = (Units = "s"))
	float ThreatMemoryPressureMoveDelaySeconds = 0.55f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)", meta = (Units = "cm"))
	float ThreatMemoryPressureMoveRadius = 550.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)", meta = (Units = "cm"))
	float ThreatMemoryPressureMinMoveDistance = 200.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)")
	float ThreatMemoryPressureAdvanceChance = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Threat Memory (Calisma Zamani)")
	bool bThreatMemoryStopFire = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	bool bUseControlledSearchSweep = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "cm"))
	float SearchSweepRadius = 700.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "cm"))
	float SearchSweepMinMoveDistance = 240.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	float SearchSweepAdvanceChance = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "deg"))
	float SearchSweepFlankAngleMinDegrees = 45.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "deg"))
	float SearchSweepFlankAngleMaxDegrees = 135.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "cm"))
	float SearchSweepCoordinationRadius = 1800.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "deg"))
	float SearchSweepSectorCrowdingAngleDegrees = 36.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	float SearchSweepSectorCrowdingPenalty = 450.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "s"))
	float SearchSweepWaitMinSeconds = 0.45f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "s"))
	float SearchSweepWaitMaxSeconds = 1.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	bool bUseSearchSweepContainment = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	float SearchSweepContainmentChance = 0.45f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)")
	float SearchSweepProbeChance = 0.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "cm"))
	float SearchSweepLookAroundRadius = 750.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "s"))
	float SearchSweepLookAroundIntervalMinSeconds = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Search Sweep (Calisma Zamani)", meta = (Units = "s"))
	float SearchSweepLookAroundIntervalMaxSeconds = 0.85f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)")
	bool bUseTargetTrailHunt = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)", meta = (Units = "s"))
	float TargetTrailHuntMaxAgeSeconds = 28.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)")
	int32 TargetTrailHuntLookAheadPoints = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)", meta = (Units = "cm"))
	float TargetTrailHuntMinMoveDistance = 120.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)", meta = (Units = "cm"))
	float TargetTrailHuntAcceptanceRadius = 145.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)", meta = (Units = "s"))
	float TargetTrailHuntRequestIntervalSeconds = 0.12f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Target Trail Hunt (Calisma Zamani)", meta = (Units = "cm"))
	float TargetTrailHuntPursuitDistance = 9000.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)")
	bool bUseSharedTargetMemory = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)", meta = (Units = "cm"))
	float SharedTargetMemoryRadius = 3200.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)")
	int32 SharedTargetMemoryMaxReceivers = 8;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)", meta = (Units = "s"))
	float SharedTargetMemoryRefreshIntervalSeconds = 0.35f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)", meta = (Units = "s"))
	float SharedTargetMemoryHoldSeconds = 8.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)", meta = (Units = "cm"))
	float SharedTargetMemoryMoveResetDistance = 550.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Shared Target Memory (Calisma Zamani)", meta = (Units = "cm"))
	float SharedTargetMemoryPursuitDistance = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt")
	bool bEnablePoliceSurrenderPrompt = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt", meta = (ClampMin = "0.25", Units = "s"))
	float PoliceSurrenderPromptDurationRealSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt", meta = (ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderAcceptedHoldRealSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt", meta = (ClampMin = "50.0", Units = "cm"))
	float PoliceSurrenderApproachAcceptanceRadius = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt", meta = (ClampMin = "0.05", Units = "s"))
	float PoliceSurrenderApproachMoveRequestIntervalSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police Surrender Prompt", meta = (ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderPromptRetryRealSeconds = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Runtime Debug (Calisma Zamani)")
	bool bLogInvestigationDebug = false;

private:
	TWeakObjectPtr<AActor> CurrentTargetActor;
	FVector LastKnownTargetLocation = FVector::ZeroVector;
	FVector CurrentInvestigationMoveTarget = FVector::ZeroVector;
	FVector CurrentInvestigationLookTarget = FVector::ZeroVector;
	FVector CurrentTrailHuntMoveTarget = FVector::ZeroVector;
	FVector MassReturnMoveTarget = FVector::ZeroVector;
	FVector PassivePoliceCleanupMoveTarget = FVector::ZeroVector;
	FVector RoadblockGuardAnchorLocation = FVector::ZeroVector;
	FVector RoadblockGuardLocation = FVector::ZeroVector;
	FVector ThreatMemoryPressureLocation = FVector::ZeroVector;
	float AttackWindowStartTime = -1000.0f;
	float NextAttackAllowedTime = 0.0f;
	float NextMoveRequestTime = 0.0f;
	float AutomaticBurstEndTime = -1000.0f;
	float InvestigationEndTime = -1000.0f;
	float InvestigationWaitEndTime = -1000.0f;
	float PassivePoliceCleanupStartTime = -1000.0f;
	float PassivePoliceCleanupNextMoveTime = 0.0f;
	float PassivePoliceCleanupNextVisibleLogTime = -1000.0f;
	float RoadblockGuardNextMoveTime = 0.0f;
	float RoadblockGuardNextLogTime = -1000.0f;
	float RoadblockGuardLeashRadius = 0.0f;
	float LightCoverStateEndTime = -1000.0f;
	float NextLightCoverAttemptTime = 0.0f;
	float ForcedLightCoverEndTime = -1000.0f;
	float ExposedCombatCoverReadyTime = -1000.0f;
	float ExposedLightCoverEndTime = -1000.0f;
	float NextDamageLightCoverAttemptTime = 0.0f;
	float NextTacticalMoveAttemptTime = 0.0f;
	float NextProximityRetreatAttemptTime = 0.0f;
	float CombatRepositionReadyTime = -1000.0f;
	float SuppressionSupportEndTime = -1000.0f;
	float NextFriendlyFireAdjustmentAttemptTime = 0.0f;
	float LastFriendlyFireBlockLogTime = -1000.0f;
	float ThreatMemoryPressureStartTime = -1000.0f;
	float ThreatMemoryPressureEndTime = -1000.0f;
	float ThreatMemoryPressureMoveReadyTime = -1000.0f;
	float NextInvestigationLookSweepTime = 0.0f;
	float NextTrailHuntRequestTime = 0.0f;
	float NextSharedTargetMemoryBroadcastTime = 0.0f;
	float LastTrailHuntStateLogTime = -1000.0f;
	float MassReturnStartedTime = -1000.0f;
	float NextMassReturnRetryTime = 0.0f;
	double PoliceSurrenderPromptStartedRealSeconds = -1000000.0;
	double PoliceSurrenderPromptHoldUntilRealSeconds = -1000000.0;
	double NextPoliceSurrenderPromptRetryRealSeconds = -1000000.0;
	double NextPoliceSurrenderApproachMoveRealSeconds = -1000000.0;
	int32 InvestigationLookSweepStep = 0;
	int32 CurrentTrailHuntSerial = INDEX_NONE;
	int32 CurrentTrailHuntMoveSerial = INDEX_NONE;
	int32 MassReturnMoveFailureCount = 0;
	bool bAutomaticBurstActive = false;
	bool bAttackWindowActive = false;
	bool bHasLastKnownTargetLocation = false;
	bool bHasSeenCurrentTarget = false;
	bool bHasInvestigationMoveTarget = false;
	bool bHasTrailHuntMoveTarget = false;
	bool bHasMassReturnMoveTarget = false;
	bool bPassivePoliceCleanupActive = false;
	bool bHasPassivePoliceCleanupMoveTarget = false;
	bool bRoadblockGuardActive = false;
	bool bHasRoadblockGuardMoveTarget = false;
	bool bReturnToPassivePoliceCleanupOnWantedClear = false;
	bool bMassReturnFallbackToPassivePoliceCleanup = false;
	bool bTrailHuntMoveConsumesSerial = false;
	bool bTrailHuntMoveIsStaging = false;
	bool bIsWaitingAtInvestigationPoint = false;
	bool bWasInvestigatingLastTick = false;
	bool bThreatMemoryPressureActive = false;
	bool bCombatStoppedForDeath = false;
	bool bFireAuthorized = true;
	bool bWarningAimOnly = false;
	bool bReturnToMassOnWarningStandDown = false;
	bool bExposedLightCoverActive = false;
	bool bPoliceCombatExplicitlyActivated = false;
	bool bPoliceSurrenderPromptStartedForTarget = false;
	bool bPoliceSurrenderAcceptedHoldStarted = false;
	float WarningStandDownEndTime = -1000.0f;
	FVector LightCoverHideLocation = FVector::ZeroVector;
	FVector LightCoverExposeLocation = FVector::ZeroVector;
	FVector TacticalMoveTarget = FVector::ZeroVector;
	FName MassReturnFallbackPassiveCleanupReason = NAME_None;
	ECombatNPCLightCoverState LightCoverState = ECombatNPCLightCoverState::Inactive;
	ECombatNPCTacticalMoveState TacticalMoveState = ECombatNPCTacticalMoveState::None;
	ECombatNPCMassReturnState MassReturnState = ECombatNPCMassReturnState::Inactive;
	bool bForcedLightCoverActive = false;
	mutable TWeakObjectPtr<const AActor> CachedLineOfSightTargetActor;
	TWeakObjectPtr<AActor> RoadblockGuardTargetActor;
	TWeakObjectPtr<AActor> RoadblockGuardSourceVehicle;
	TWeakObjectPtr<AActor> PoliceSurrenderPromptTargetActor;
	mutable FVector CachedLineOfSightObserverLocation = FVector::ZeroVector;
	mutable FVector CachedLineOfSightTargetLocation = FVector::ZeroVector;
	mutable float CachedLineOfSightExpireTimeSeconds = -1000.0f;
	mutable bool bCachedLineOfSightResult = false;

	ACombatNPCCharacter* GetCombatCharacter() const;
	AActor* ResolveDesiredTarget() const;
	bool IsControlledLawEnforcement() const;
	bool IsExplicitPoliceCombatActivationReason(FName Reason) const;
	bool IsPlayerTargetAlive(const AActor* TargetActor) const;
	bool IsPlayerControlledCombatTarget(const AActor* TargetActor) const;
	bool IsPoliceCombatTargetAllowed(const ACombatNPCCharacter& CombatCharacter, const AActor* TargetActor, FName Reason, bool bAllowExplicitActivation) const;
	void ReportPoliceCombatEngagement(ACombatNPCCharacter& CombatCharacter, AActor* TargetActor, const FVector& EngagementLocation, FName Reason) const;
	void BindWantedStateDelegate();
	void UnbindWantedStateDelegate();
	void StandDownPoliceCombat(FName Reason);

	UFUNCTION()
	void HandleWantedLevelChanged(int32 NewWantedLevel, int32 PreviousWantedLevel);

	void StopCombatBehavior(const FString& Reason);
	void StartPassivePoliceCleanupState(ACombatNPCCharacter& CombatCharacter, FName Reason, const TCHAR* EventName);
	void UpdatePassivePoliceCleanup(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	bool UpdateRoadblockGuard(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	void ResetRoadblockGuardState();
	void LogRoadblockGuard(const TCHAR* Event, const ACombatNPCCharacter* CombatCharacter, const FString& Detail) const;
	bool TryReactivatePassivePoliceCleanup(ACombatNPCCharacter& CombatCharacter, int32 NewWantedLevel, int32 PreviousWantedLevel);
	bool TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(ACombatNPCCharacter& CombatCharacter, const TCHAR* FailureReason);
	bool TryRequestPassivePoliceCleanupDrift(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	bool IsPassivePoliceCleanupVisibleToLocalPlayer(const ACombatNPCCharacter& CombatCharacter) const;
	bool ShouldDespawnPassivePoliceCleanup(const ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds) const;
	void ResetPassivePoliceCleanupState();
	void LogPoliceInfantryLifecycle(const TCHAR* Event, const ACombatNPCCharacter* CombatCharacter, const FString& Detail) const;
	bool ShouldReturnToMassAfterStop(const FString& Reason, const ACombatNPCCharacter& CombatCharacter) const;
	bool TryStartReturnToMass(ACombatNPCCharacter& CombatCharacter, const FString& Reason, float CurrentTimeSeconds);
	bool TryRequestReturnToMassMove(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	void UpdateReturnToMassBehavior(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	void HandleReturnToMassMoveCompleted(ACombatNPCCharacter& CombatCharacter, const FPathFollowingResult& Result);
	bool TryCompleteReturnToMass(ACombatNPCCharacter& CombatCharacter, const TCHAR* Reason);
	void ResetReturnToMassState();
	void CompleteWarningStandDown(FName Reason);
	void UpdateTargetSelection(ACombatNPCCharacter& CombatCharacter, AActor* DesiredTarget, float CurrentTimeSeconds);
	void UpdateCombatBehavior(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	bool UpdatePoliceSurrenderPromptHold(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, bool bHasLineOfSight, bool bWithinAttackRange, float CurrentTimeSeconds);
	void ResetPoliceSurrenderPromptState();
	bool UpdateAttackFireBehavior(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	bool UpdateFriendlyFireDiscipline(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	bool IsFriendlyFireCloseRangePressureActive(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const;
	float ResolveFriendlyFireTraceRadius(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const;
	bool IsLineOfFireBlockedByFriendly(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, const FVector& TraceSourceLocation, AActor*& OutBlocker, FVector& OutBlockLocation) const;
	bool ShouldTreatAsLineOfFireBlocker(const AActor& HitActor, const AActor& TargetActor, const ACombatNPCCharacter& CombatCharacter) const;
	bool TryBeginFriendlyFireAdjustment(ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, float CurrentTimeSeconds);
	bool UpdateThreatMemoryPressure(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, bool bHasLineOfSight, float DistanceToTarget, float CurrentTimeSeconds);
	bool TryBeginThreatMemoryPressureMove(ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, float CurrentTimeSeconds);
	void ResetThreatMemoryPressure();
	bool UpdateTrailHuntBehavior(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, float CurrentTimeSeconds);
	bool TryBeginTrailHuntMove(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, float CurrentTimeSeconds);
	bool HasCombatLineOfSightToTarget(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const;
	void InvalidateCombatLineOfSightCache();
	bool DoesCombatSightTraceHitTarget(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, const FVector& TraceStart, const FVector& TraceEnd) const;
	void BroadcastSharedTargetMemory(ACombatNPCCharacter& SourceCharacter, AActor& TargetActor, float CurrentTimeSeconds);
	bool ReceiveSharedTargetMemory(ACombatNPCCharacter& ReceiverCharacter, AActor& TargetActor, const FVector& SharedTargetLocation, const ACombatNPCCharacter& SourceCharacter, float CurrentTimeSeconds);
	bool UpdateSuppressionSupportState(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, bool bCanSuppress, float CurrentTimeSeconds);
	bool IsSuppressionSupportActive(float CurrentTimeSeconds) const;
	void ResetInvestigationLoopState();
	void ResetLightCoverState();
	void ResetExposedCombatCoverState();
	void ScheduleExposedCombatCover(float CurrentTimeSeconds);
	void ResetTacticalMoveState();
	bool UpdateLightCoverBehavior(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, bool bWithinAttackRange, bool bHasLineOfSight, float CurrentTimeSeconds);
	bool TryBeginLightCover(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, float CurrentTimeSeconds);
	bool FindLightCoverPlan(ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, FVector& OutHideLocation, FVector& OutExposeLocation) const;
	bool HasLineOfSightToTargetFromPoint(const FVector& SourceLocation, const AActor& TargetActor) const;
	float ResolveLightCoverHideDurationSeconds() const;
	float ResolveLightCoverExposeDurationSeconds() const;
	float ResolveLightCoverReuseCooldownSeconds() const;
	float ResolveExposedCombatCoverDelaySeconds() const;
	bool UpdateTacticalMoveBehavior(ACombatNPCCharacter& CombatCharacter, AActor& TargetActor, bool bWithinAttackRange, bool bHasLineOfSight, float DistanceToTarget, float CurrentTimeSeconds);
	bool TryBeginProximityRetreat(ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, float DistanceToTarget, float CurrentTimeSeconds);
	bool TryBeginCombatReposition(ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, float DistanceToTarget, float CurrentTimeSeconds);
	bool RequestTacticalMove(ACombatNPCCharacter& CombatCharacter, const FVector& MoveTarget, ECombatNPCTacticalMoveState NewMoveState, float CurrentTimeSeconds, const TCHAR* Reason);
	int32 CountNearbyActiveCombatRepositioners(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const;
	int32 CountNearbyActiveSuppressionRepositioners(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const;
	int32 CountNearbyActiveSuppressionSupporters(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor, float CurrentTimeSeconds) const;
	float ResolveCombatRepositionDelaySeconds() const;
	float ResolveCombatRepositionCooldownSeconds() const;
	float ResolveCombatRepositionGroupRetrySeconds() const;
	FString BuildCombatTraceFilePath() const;
	void AppendCombatTraceLine(const FString& Line) const;
	FString BuildTrailHuntTraceFilePath() const;
	void AppendTrailHuntTraceLine(const FString& Line) const;
	void LogTrailHuntTrace(const FString& Message) const;
	bool HasFreshTargetTrail(const AActor& TargetActor) const;
	void LogTrailHuntStateSnapshot(
		const ACombatNPCCharacter& CombatCharacter,
		const AActor& TargetActor,
		float CurrentTimeSeconds,
		bool bHasLineOfSight,
		bool bCanInvestigateLostTarget,
		const TCHAR* Phase);
	FString BuildTrailDebugSummary(const AActor& TargetActor) const;
	bool TryBeginInvestigationMove(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	void UpdateInvestigationLookSweep(ACombatNPCCharacter& CombatCharacter, float CurrentTimeSeconds);
	float ResolveNextSemiAutoIntervalSeconds() const;
	float ResolveAutomaticBurstDurationSeconds() const;
	float ResolveAutomaticCooldownSeconds() const;
	void LogInvestigationDebug(const FString& Message) const;
};
