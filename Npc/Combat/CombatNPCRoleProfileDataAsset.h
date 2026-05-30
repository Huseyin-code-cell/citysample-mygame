#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/Components/WeaponStateComponent.h"

#include "CombatNPCRoleProfileDataAsset.generated.h"

UENUM(BlueprintType)
enum class ECombatNPCRoleType : uint8
{
	Custom   UMETA(DisplayName = "Custom"),
	Police   UMETA(DisplayName = "Police"),
	Hostile  UMETA(DisplayName = "Hostile"),
	Security UMETA(DisplayName = "Security")
};

UENUM(BlueprintType)
enum class ECombatNPCFireDiscipline : uint8
{
	WeaponDefault UMETA(DisplayName = "Weapon Default"),
	AutomaticBurst UMETA(DisplayName = "Automatic Burst"),
	SemiAuto UMETA(DisplayName = "Semi Auto"),
	SingleShot UMETA(DisplayName = "Single Shot")
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UCombatNPCRoleProfileDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	ECombatNPCRoleType RoleType = ECombatNPCRoleType::Custom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FName RoleId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	bool bIsLawEnforcement = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	bool bIsAggressive = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	EWeaponState CombatWeaponState = EWeaponState::Rifle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	ECombatNPCFireDiscipline FireDiscipline = ECombatNPCFireDiscipline::WeaponDefault;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (DisplayName = "Fire Discipline Overrides Weapon Fire Mode", ToolTip = "When enabled, Automatic Burst makes the NPC hold fire even if the active weapon definition is semi-automatic. Weapon Default still follows the weapon definition."))
	bool bFireDisciplineOverridesWeaponFireMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 PreferredCombatWeaponSlotIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presentation", meta = (ClampMin = "0.0", Units = "deg/s"))
	float CombatFacingInterpSpeedDegrees = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (DisplayName = "Auto Target Player", ClampMin = "0"))
	bool bAutoTargetPlayer = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "100.0", Units = "cm"))
	float AttackRange = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "100.0", Units = "cm"))
	float ChaseAcceptanceRadius = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "100.0", Units = "cm"))
	float LoseTargetDistance = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bChaseVisibleTargetOutsideAttackRange = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", Units = "s"))
	float AimDelaySeconds = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoShotIntervalSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoShotIntervalJitterSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SemiAutoDoubleShotChance = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoDoubleShotDelayMinSeconds = 0.07f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoDoubleShotDelayMaxSeconds = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SemiAutoPauseChance = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoPauseExtraDelayMinSeconds = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float SemiAutoPauseExtraDelayMaxSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", Units = "s"))
	float AutomaticFireBurstSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float AutomaticFireBurstJitterSeconds = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", Units = "s"))
	float AutomaticFireCooldownSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Rhythm", meta = (ClampMin = "0.0", Units = "s"))
	float AutomaticFireCooldownJitterSeconds = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", Units = "s"))
	float MoveRequestIntervalSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bUseProximityRetreat = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "100.0", Units = "cm"))
	float ProximityRetreatTriggerDistance = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float ProximityRetreatMoveDistance = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float ProximityRetreatCooldownSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bProximityRetreatFireWhileMoving = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bUseCombatReposition = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CombatRepositionRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CombatRepositionMinMoveDistance = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionDelayMinSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionDelayMaxSeconds = 3.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CombatRepositionPreferredDistanceMin = 850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CombatRepositionPreferredDistanceMax = 1500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionCooldownMinSeconds = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionCooldownMaxSeconds = 3.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bCombatRepositionCanAdvance = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bCombatRepositionFireWhileMoving = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bUseCombatRepositionGroupSpacing = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "cm"))
	float CombatRepositionGroupRadius = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "1"))
	int32 CombatRepositionMaxSimultaneousGroupMovers = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionGroupRetryMinSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", Units = "s"))
	float CombatRepositionGroupRetryMaxSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement")
	bool bUseCombatRepositionSectorBias = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float CombatRepositionFlankAngleMinDegrees = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float CombatRepositionFlankAngleMaxDegrees = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CombatRepositionForwardPressureChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float CombatRepositionSectorCrowdingAngleDegrees = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Tactical Movement", meta = (ClampMin = "0.0"))
	float CombatRepositionSectorCrowdingPenalty = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support")
	bool bUseSuppressionSupport = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "0.0", Units = "cm"))
	float SuppressionSupportRadius = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "1"))
	int32 SuppressionMaxSupporters = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "0.0", Units = "s"))
	float SuppressionDurationSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float SuppressionSemiAutoIntervalMultiplier = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "1.0", ClampMax = "3.0"))
	float SuppressionAutomaticBurstMultiplier = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Suppression Support", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float SuppressionAutomaticCooldownMultiplier = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline")
	bool bUseFriendlyFireDiscipline = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm"))
	float FriendlyFireTraceRadius = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "s"))
	float FriendlyFireBlockedHoldSeconds = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "s"))
	float FriendlyFireAdjustmentCooldownSeconds = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm"))
	float FriendlyFireAdjustmentDistance = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FriendlyFireRiskToleranceChance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FriendlyFireCloseRangeRiskToleranceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline")
	bool bUseFriendlyFireCloseRangePressure = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm"))
	float FriendlyFireCloseRangePressureDistance = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Friendly Fire Discipline", meta = (ClampMin = "0.0", Units = "cm"))
	float FriendlyFireCloseRangeTraceRadius = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory")
	bool bUseThreatMemoryPressure = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", Units = "s"))
	float ThreatMemoryPressureDurationSeconds = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", Units = "s"))
	float ThreatMemoryPressureStartDelaySeconds = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", Units = "s"))
	float ThreatMemoryPressureMoveDelaySeconds = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", Units = "cm"))
	float ThreatMemoryPressureMoveRadius = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", Units = "cm"))
	float ThreatMemoryPressureMinMoveDistance = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ThreatMemoryPressureAdvanceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Threat Memory")
	bool bThreatMemoryStopFire = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep")
	bool bUseControlledSearchSweep = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchSweepRadius = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchSweepMinMoveDistance = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SearchSweepAdvanceChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float SearchSweepFlankAngleMinDegrees = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float SearchSweepFlankAngleMaxDegrees = 135.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchSweepCoordinationRadius = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
	float SearchSweepSectorCrowdingAngleDegrees = 36.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0"))
	float SearchSweepSectorCrowdingPenalty = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "s"))
	float SearchSweepWaitMinSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "s"))
	float SearchSweepWaitMaxSeconds = 1.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep")
	bool bUseSearchSweepContainment = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SearchSweepContainmentChance = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SearchSweepProbeChance = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchSweepLookAroundRadius = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "s"))
	float SearchSweepLookAroundIntervalMinSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Search Sweep", meta = (ClampMin = "0.0", Units = "s"))
	float SearchSweepLookAroundIntervalMaxSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt")
	bool bUseTargetTrailHunt = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "0.0", Units = "s"))
	float TargetTrailHuntMaxAgeSeconds = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "0"))
	int32 TargetTrailHuntLookAheadPoints = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "0.0", Units = "cm"))
	float TargetTrailHuntMinMoveDistance = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "25.0", Units = "cm"))
	float TargetTrailHuntAcceptanceRadius = 145.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "0.0", Units = "s"))
	float TargetTrailHuntRequestIntervalSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Target Trail Hunt", meta = (ClampMin = "0.0", Units = "cm"))
	float TargetTrailHuntPursuitDistance = 9000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory")
	bool bUseSharedTargetMemory = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "0.0", Units = "cm"))
	float SharedTargetMemoryRadius = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "1"))
	int32 SharedTargetMemoryMaxReceivers = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "0.0", Units = "s"))
	float SharedTargetMemoryRefreshIntervalSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "0.0", Units = "s"))
	float SharedTargetMemoryHoldSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "0.0", Units = "cm"))
	float SharedTargetMemoryMoveResetDistance = 550.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Shared Target Memory", meta = (ClampMin = "100.0", Units = "cm"))
	float SharedTargetMemoryPursuitDistance = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Accuracy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MissShotChance = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Accuracy", meta = (ClampMin = "0.0", Units = "cm"))
	float MissLateralOffsetMinCm = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Accuracy", meta = (ClampMin = "0.0", Units = "cm"))
	float MissLateralOffsetMaxCm = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Accuracy", meta = (ClampMin = "0.0", Units = "cm"))
	float MissVerticalOffsetMaxCm = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation")
	bool bInvestigateLostTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "0.0", Units = "s"))
	float InvestigationDurationSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "25.0", Units = "cm"))
	float InvestigationAcceptanceRadius = 125.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "0.0", Units = "cm"))
	float InvestigationSearchRadius = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "0.0", Units = "cm"))
	float InvestigationMinMoveDistance = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "0.0", Units = "s"))
	float InvestigationWaitMinSeconds = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Investigation", meta = (ClampMin = "0.0", Units = "s"))
	float InvestigationWaitMaxSeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover")
	bool bUseLightCover = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "cm"))
	float LightCoverSearchRadius = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "cm"))
	float LightCoverMinMoveDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "cm"))
	float LightCoverExposeDistanceMinCm = 110.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "cm"))
	float LightCoverExposeDistanceMaxCm = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverHideDurationMinSeconds = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverHideDurationMaxSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverExposeDurationMinSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverExposeDurationMaxSeconds = 1.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverReuseCooldownMinSeconds = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverReuseCooldownMaxSeconds = 3.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover", meta = (ClampMin = "0.0", Units = "s"))
	float LightCoverForcedDurationSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover|Exposed Combat")
	bool bUseExposedCombatCover = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s"))
	float ExposedCombatCoverDelayMinSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s"))
	float ExposedCombatCoverDelayMaxSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LightCover|Exposed Combat", meta = (ClampMin = "0.0", Units = "s"))
	float ExposedCombatCoverDurationSeconds = 6.0f;
};
