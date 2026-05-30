#include "MyGame/Npc/Combat/CombatNPCController.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MyGame/AI/CombatTargetTrailSubsystem.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Character/MyGamePlayerController.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/Npc/MassGASPNPCCharacter.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "EngineUtils.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
TAutoConsoleVariable<int32> CVarCombatTrailDebugPath(
	TEXT("CombatTrail.DebugPath"),
	0,
	TEXT("Draws accepted and rejected trail hunt nav paths. 0=off, 1=on."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCombatTrailFileLog(
	TEXT("CombatTrail.FileLog"),
	0,
	TEXT("Writes detailed trail hunt decision logs to Saved/AI/CombatTrail. 0=off, 1=on."),
	ECVF_Default);

TAutoConsoleVariable<float> CVarCombatTrailFileLogInterval(
	TEXT("CombatTrail.FileLogInterval"),
	0.5f,
	TEXT("Seconds between repeated trail hunt state snapshot file logs per NPC."),
	ECVF_Default);

constexpr float CombatLineOfSightCacheIntervalSeconds = 0.1f;
constexpr float CombatLineOfSightCacheMoveToleranceCm = 85.0f;
constexpr float PassivePoliceCleanupDespawnDistance = 9000.0f;
constexpr float PassivePoliceCleanupMaxLifetimeSeconds = 55.0f;
constexpr float PassivePoliceCleanupMoveRadiusMin = 280.0f;
constexpr float PassivePoliceCleanupMoveRadiusMax = 720.0f;
constexpr float PassivePoliceCleanupMoveIntervalMin = 2.2f;
constexpr float PassivePoliceCleanupMoveIntervalMax = 4.0f;
constexpr float PassivePoliceCleanupMoveAcceptanceRadius = 140.0f;
constexpr float PassivePoliceCleanupRecentRenderTolerance = 0.35f;
constexpr float PassivePoliceCleanupViewConePaddingDegrees = 10.0f;
constexpr float PassivePoliceCleanupVisibleLogIntervalSeconds = 3.0f;

FString WorldTypeToString(const UWorld* World)
{
	if (!World)
	{
		return TEXT("Unknown");
	}

	switch (World->WorldType)
	{
	case EWorldType::PIE:
		return TEXT("PIE");
	case EWorldType::Game:
		return TEXT("Game");
	case EWorldType::GamePreview:
		return TEXT("GamePreview");
	default:
		return TEXT("Editor");
	}
}

FString SanitizePoliceInfantryLifecycleField(FString Value)
{
	Value.ReplaceInline(TEXT("\t"), TEXT(" "));
	Value.ReplaceInline(TEXT("\r"), TEXT(" "));
	Value.ReplaceInline(TEXT("\n"), TEXT(" "));
	return Value;
}

FString ResolvePoliceInfantryLifecycleStage5LogPath()
{
	return FPaths::ProjectSavedDir() / TEXT("AI/PoliceInfantryLifecycle_Stage5.log");
}

void AppendPoliceInfantryLifecycleStage5LogLine(const FString& Line)
{
	static bool bInitialized = false;
	const FString LogFilePath = ResolvePoliceInfantryLifecycleStage5LogPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(LogFilePath), true);
	if (!bInitialized)
	{
		bInitialized = true;
		if (!FPaths::FileExists(LogFilePath))
		{
			FFileHelper::SaveStringToFile(
				TEXT("time\tevent\tnpc\ttarget\tdistanceToPlayer\tvisible\tmassReturn\tpassiveCleanup\tmoveStatus\tmoveTarget\tdetail\n"),
				*LogFilePath);
		}
	}

	FFileHelper::SaveStringToFile(
		Line + LINE_TERMINATOR,
		*LogFilePath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}
}

ACombatNPCController::ACombatNPCController()
{
	PrimaryActorTick.bCanEverTick = true;
	bAttachToPawn = true;
}

void ACombatNPCController::ApplyRuntimeCombatSettings(const FCombatNPCRuntimeSettings& Settings)
{
	bAutoTargetPlayer = Settings.bAutoTargetPlayer;
	FireDiscipline = Settings.FireDiscipline;
	AttackRange = FMath::Max(100.0f, Settings.AttackRange);
	ChaseAcceptanceRadius = FMath::Max(100.0f, Settings.ChaseAcceptanceRadius);
	LoseTargetDistance = FMath::Max(100.0f, Settings.LoseTargetDistance);
	bChaseVisibleTargetOutsideAttackRange = Settings.bChaseVisibleTargetOutsideAttackRange;
	AimDelaySeconds = FMath::Max(0.0f, Settings.AimDelaySeconds);
	SemiAutoShotIntervalSeconds = FMath::Max(0.0f, Settings.SemiAutoShotIntervalSeconds);
	SemiAutoShotIntervalJitterSeconds = FMath::Max(0.0f, Settings.SemiAutoShotIntervalJitterSeconds);
	SemiAutoDoubleShotChance = FMath::Clamp(Settings.SemiAutoDoubleShotChance, 0.0f, 1.0f);
	SemiAutoDoubleShotDelayMinSeconds = FMath::Max(0.0f, Settings.SemiAutoDoubleShotDelayMinSeconds);
	SemiAutoDoubleShotDelayMaxSeconds = FMath::Max(SemiAutoDoubleShotDelayMinSeconds, Settings.SemiAutoDoubleShotDelayMaxSeconds);
	SemiAutoPauseChance = FMath::Clamp(Settings.SemiAutoPauseChance, 0.0f, 1.0f);
	SemiAutoPauseExtraDelayMinSeconds = FMath::Max(0.0f, Settings.SemiAutoPauseExtraDelayMinSeconds);
	SemiAutoPauseExtraDelayMaxSeconds = FMath::Max(SemiAutoPauseExtraDelayMinSeconds, Settings.SemiAutoPauseExtraDelayMaxSeconds);
	AutomaticFireBurstSeconds = FMath::Max(0.0f, Settings.AutomaticFireBurstSeconds);
	AutomaticFireBurstJitterSeconds = FMath::Max(0.0f, Settings.AutomaticFireBurstJitterSeconds);
	AutomaticFireCooldownSeconds = FMath::Max(0.0f, Settings.AutomaticFireCooldownSeconds);
	AutomaticFireCooldownJitterSeconds = FMath::Max(0.0f, Settings.AutomaticFireCooldownJitterSeconds);
	MoveRequestIntervalSeconds = FMath::Max(0.0f, Settings.MoveRequestIntervalSeconds);
	bInvestigateLostTarget = Settings.bInvestigateLostTarget;
	InvestigationDurationSeconds = FMath::Max(0.0f, Settings.InvestigationDurationSeconds);
	InvestigationAcceptanceRadius = FMath::Max(25.0f, Settings.InvestigationAcceptanceRadius);
	InvestigationSearchRadius = FMath::Max(0.0f, Settings.InvestigationSearchRadius);
	InvestigationMinMoveDistance = FMath::Max(0.0f, Settings.InvestigationMinMoveDistance);
	InvestigationWaitMinSeconds = FMath::Max(0.0f, Settings.InvestigationWaitMinSeconds);
	InvestigationWaitMaxSeconds = FMath::Max(InvestigationWaitMinSeconds, Settings.InvestigationWaitMaxSeconds);
	bUseLightCover = Settings.bUseLightCover;
	LightCoverSearchRadius = FMath::Max(0.0f, Settings.LightCoverSearchRadius);
	LightCoverMinMoveDistance = FMath::Max(0.0f, Settings.LightCoverMinMoveDistance);
	LightCoverExposeDistanceMinCm = FMath::Max(0.0f, Settings.LightCoverExposeDistanceMinCm);
	LightCoverExposeDistanceMaxCm = FMath::Max(LightCoverExposeDistanceMinCm, Settings.LightCoverExposeDistanceMaxCm);
	LightCoverHideDurationMinSeconds = FMath::Max(0.0f, Settings.LightCoverHideDurationMinSeconds);
	LightCoverHideDurationMaxSeconds = FMath::Max(LightCoverHideDurationMinSeconds, Settings.LightCoverHideDurationMaxSeconds);
	LightCoverExposeDurationMinSeconds = FMath::Max(0.0f, Settings.LightCoverExposeDurationMinSeconds);
	LightCoverExposeDurationMaxSeconds = FMath::Max(LightCoverExposeDurationMinSeconds, Settings.LightCoverExposeDurationMaxSeconds);
	LightCoverReuseCooldownMinSeconds = FMath::Max(0.0f, Settings.LightCoverReuseCooldownMinSeconds);
	LightCoverReuseCooldownMaxSeconds = FMath::Max(LightCoverReuseCooldownMinSeconds, Settings.LightCoverReuseCooldownMaxSeconds);
	LightCoverForcedDurationSeconds = FMath::Max(0.0f, Settings.LightCoverForcedDurationSeconds);
	bUseExposedCombatCover = Settings.bUseExposedCombatCover;
	ExposedCombatCoverDelayMinSeconds = FMath::Max(0.0f, Settings.ExposedCombatCoverDelayMinSeconds);
	ExposedCombatCoverDelayMaxSeconds = FMath::Max(ExposedCombatCoverDelayMinSeconds, Settings.ExposedCombatCoverDelayMaxSeconds);
	ExposedCombatCoverDurationSeconds = FMath::Max(0.0f, Settings.ExposedCombatCoverDurationSeconds);
	bUseProximityRetreat = Settings.bUseProximityRetreat;
	ProximityRetreatTriggerDistance = FMath::Max(100.0f, Settings.ProximityRetreatTriggerDistance);
	ProximityRetreatMoveDistance = FMath::Max(0.0f, Settings.ProximityRetreatMoveDistance);
	ProximityRetreatCooldownSeconds = FMath::Max(0.0f, Settings.ProximityRetreatCooldownSeconds);
	bProximityRetreatFireWhileMoving = Settings.bProximityRetreatFireWhileMoving;
	bUseCombatReposition = Settings.bUseCombatReposition;
	CombatRepositionRadius = FMath::Max(0.0f, Settings.CombatRepositionRadius);
	CombatRepositionMinMoveDistance = FMath::Max(0.0f, Settings.CombatRepositionMinMoveDistance);
	CombatRepositionDelayMinSeconds = FMath::Max(0.0f, Settings.CombatRepositionDelayMinSeconds);
	CombatRepositionDelayMaxSeconds = FMath::Max(CombatRepositionDelayMinSeconds, Settings.CombatRepositionDelayMaxSeconds);
	CombatRepositionPreferredDistanceMin = FMath::Max(0.0f, Settings.CombatRepositionPreferredDistanceMin);
	CombatRepositionPreferredDistanceMax = FMath::Max(CombatRepositionPreferredDistanceMin, Settings.CombatRepositionPreferredDistanceMax);
	CombatRepositionCooldownMinSeconds = FMath::Max(0.0f, Settings.CombatRepositionCooldownMinSeconds);
	CombatRepositionCooldownMaxSeconds = FMath::Max(CombatRepositionCooldownMinSeconds, Settings.CombatRepositionCooldownMaxSeconds);
	bCombatRepositionCanAdvance = Settings.bCombatRepositionCanAdvance;
	bCombatRepositionFireWhileMoving = Settings.bCombatRepositionFireWhileMoving;
	bUseCombatRepositionGroupSpacing = Settings.bUseCombatRepositionGroupSpacing;
	CombatRepositionGroupRadius = FMath::Max(0.0f, Settings.CombatRepositionGroupRadius);
	CombatRepositionMaxSimultaneousGroupMovers = FMath::Max(1, Settings.CombatRepositionMaxSimultaneousGroupMovers);
	CombatRepositionGroupRetryMinSeconds = FMath::Max(0.0f, Settings.CombatRepositionGroupRetryMinSeconds);
	CombatRepositionGroupRetryMaxSeconds = FMath::Max(CombatRepositionGroupRetryMinSeconds, Settings.CombatRepositionGroupRetryMaxSeconds);
	bUseCombatRepositionSectorBias = Settings.bUseCombatRepositionSectorBias;
	CombatRepositionFlankAngleMinDegrees = FMath::Clamp(Settings.CombatRepositionFlankAngleMinDegrees, 0.0f, 180.0f);
	CombatRepositionFlankAngleMaxDegrees = FMath::Clamp(FMath::Max(CombatRepositionFlankAngleMinDegrees, Settings.CombatRepositionFlankAngleMaxDegrees), 0.0f, 180.0f);
	CombatRepositionForwardPressureChance = FMath::Clamp(Settings.CombatRepositionForwardPressureChance, 0.0f, 1.0f);
	CombatRepositionSectorCrowdingAngleDegrees = FMath::Clamp(Settings.CombatRepositionSectorCrowdingAngleDegrees, 0.0f, 180.0f);
	CombatRepositionSectorCrowdingPenalty = FMath::Max(0.0f, Settings.CombatRepositionSectorCrowdingPenalty);
	bUseSuppressionSupport = Settings.bUseSuppressionSupport;
	SuppressionSupportRadius = FMath::Max(0.0f, Settings.SuppressionSupportRadius);
	SuppressionMaxSupporters = FMath::Max(1, Settings.SuppressionMaxSupporters);
	SuppressionDurationSeconds = FMath::Max(0.0f, Settings.SuppressionDurationSeconds);
	SuppressionSemiAutoIntervalMultiplier = FMath::Clamp(Settings.SuppressionSemiAutoIntervalMultiplier, 0.1f, 1.0f);
	SuppressionAutomaticBurstMultiplier = FMath::Clamp(Settings.SuppressionAutomaticBurstMultiplier, 1.0f, 3.0f);
	SuppressionAutomaticCooldownMultiplier = FMath::Clamp(Settings.SuppressionAutomaticCooldownMultiplier, 0.1f, 1.0f);
	bUseFriendlyFireDiscipline = Settings.bUseFriendlyFireDiscipline;
	FriendlyFireTraceRadius = FMath::Max(0.0f, Settings.FriendlyFireTraceRadius);
	FriendlyFireBlockedHoldSeconds = FMath::Max(0.0f, Settings.FriendlyFireBlockedHoldSeconds);
	FriendlyFireAdjustmentCooldownSeconds = FMath::Max(0.0f, Settings.FriendlyFireAdjustmentCooldownSeconds);
	FriendlyFireAdjustmentDistance = FMath::Max(0.0f, Settings.FriendlyFireAdjustmentDistance);
	FriendlyFireRiskToleranceChance = FMath::Clamp(Settings.FriendlyFireRiskToleranceChance, 0.0f, 1.0f);
	FriendlyFireCloseRangeRiskToleranceChance = FMath::Clamp(Settings.FriendlyFireCloseRangeRiskToleranceChance, 0.0f, 1.0f);
	bUseFriendlyFireCloseRangePressure = Settings.bUseFriendlyFireCloseRangePressure;
	FriendlyFireCloseRangePressureDistance = FMath::Max(0.0f, Settings.FriendlyFireCloseRangePressureDistance);
	FriendlyFireCloseRangeTraceRadius = FMath::Max(0.0f, Settings.FriendlyFireCloseRangeTraceRadius);
	bUseThreatMemoryPressure = Settings.bUseThreatMemoryPressure;
	ThreatMemoryPressureDurationSeconds = FMath::Max(0.0f, Settings.ThreatMemoryPressureDurationSeconds);
	ThreatMemoryPressureStartDelaySeconds = FMath::Max(0.0f, Settings.ThreatMemoryPressureStartDelaySeconds);
	ThreatMemoryPressureMoveDelaySeconds = FMath::Max(0.0f, Settings.ThreatMemoryPressureMoveDelaySeconds);
	ThreatMemoryPressureMoveRadius = FMath::Max(0.0f, Settings.ThreatMemoryPressureMoveRadius);
	ThreatMemoryPressureMinMoveDistance = FMath::Max(0.0f, Settings.ThreatMemoryPressureMinMoveDistance);
	ThreatMemoryPressureAdvanceChance = FMath::Clamp(Settings.ThreatMemoryPressureAdvanceChance, 0.0f, 1.0f);
	bThreatMemoryStopFire = Settings.bThreatMemoryStopFire;
	bUseControlledSearchSweep = Settings.bUseControlledSearchSweep;
	SearchSweepRadius = FMath::Max(0.0f, Settings.SearchSweepRadius);
	SearchSweepMinMoveDistance = FMath::Max(0.0f, Settings.SearchSweepMinMoveDistance);
	SearchSweepAdvanceChance = FMath::Clamp(Settings.SearchSweepAdvanceChance, 0.0f, 1.0f);
	SearchSweepFlankAngleMinDegrees = FMath::Clamp(Settings.SearchSweepFlankAngleMinDegrees, 0.0f, 180.0f);
	SearchSweepFlankAngleMaxDegrees = FMath::Clamp(FMath::Max(SearchSweepFlankAngleMinDegrees, Settings.SearchSweepFlankAngleMaxDegrees), 0.0f, 180.0f);
	SearchSweepCoordinationRadius = FMath::Max(0.0f, Settings.SearchSweepCoordinationRadius);
	SearchSweepSectorCrowdingAngleDegrees = FMath::Clamp(Settings.SearchSweepSectorCrowdingAngleDegrees, 0.0f, 180.0f);
	SearchSweepSectorCrowdingPenalty = FMath::Max(0.0f, Settings.SearchSweepSectorCrowdingPenalty);
	SearchSweepWaitMinSeconds = FMath::Max(0.0f, Settings.SearchSweepWaitMinSeconds);
	SearchSweepWaitMaxSeconds = FMath::Max(SearchSweepWaitMinSeconds, Settings.SearchSweepWaitMaxSeconds);
	bUseSearchSweepContainment = Settings.bUseSearchSweepContainment;
	SearchSweepContainmentChance = FMath::Clamp(Settings.SearchSweepContainmentChance, 0.0f, 1.0f);
	SearchSweepProbeChance = FMath::Clamp(Settings.SearchSweepProbeChance, 0.0f, 1.0f);
	SearchSweepLookAroundRadius = FMath::Max(0.0f, Settings.SearchSweepLookAroundRadius);
	SearchSweepLookAroundIntervalMinSeconds = FMath::Max(0.0f, Settings.SearchSweepLookAroundIntervalMinSeconds);
	SearchSweepLookAroundIntervalMaxSeconds = FMath::Max(SearchSweepLookAroundIntervalMinSeconds, Settings.SearchSweepLookAroundIntervalMaxSeconds);
	bUseTargetTrailHunt = Settings.bUseTargetTrailHunt;
	TargetTrailHuntMaxAgeSeconds = FMath::Max(0.0f, Settings.TargetTrailHuntMaxAgeSeconds);
	TargetTrailHuntLookAheadPoints = FMath::Max(0, Settings.TargetTrailHuntLookAheadPoints);
	TargetTrailHuntMinMoveDistance = FMath::Max(0.0f, Settings.TargetTrailHuntMinMoveDistance);
	TargetTrailHuntAcceptanceRadius = FMath::Max(25.0f, Settings.TargetTrailHuntAcceptanceRadius);
	TargetTrailHuntRequestIntervalSeconds = FMath::Max(0.0f, Settings.TargetTrailHuntRequestIntervalSeconds);
	TargetTrailHuntPursuitDistance = FMath::Max(LoseTargetDistance, Settings.TargetTrailHuntPursuitDistance);
	bUseSharedTargetMemory = Settings.bUseSharedTargetMemory;
	SharedTargetMemoryRadius = FMath::Max(0.0f, Settings.SharedTargetMemoryRadius);
	SharedTargetMemoryMaxReceivers = FMath::Max(1, Settings.SharedTargetMemoryMaxReceivers);
	SharedTargetMemoryRefreshIntervalSeconds = FMath::Max(0.0f, Settings.SharedTargetMemoryRefreshIntervalSeconds);
	SharedTargetMemoryHoldSeconds = FMath::Max(0.0f, Settings.SharedTargetMemoryHoldSeconds);
	SharedTargetMemoryMoveResetDistance = FMath::Max(0.0f, Settings.SharedTargetMemoryMoveResetDistance);
	SharedTargetMemoryPursuitDistance = FMath::Max(LoseTargetDistance, Settings.SharedTargetMemoryPursuitDistance);
	bLogInvestigationDebug = Settings.bLogInvestigationDebug;

	LogInvestigationDebug(FString::Printf(
		TEXT("ApplyRuntimeCombatSettings fireDiscipline=%s attackRange=%.2f loseTargetDistance=%.2f semiInterval=%.2f semiJitter=%.2f doubleShotChance=%.2f autoBurst=%.2f autoBurstJitter=%.2f autoCooldown=%.2f autoCooldownJitter=%.2f investigate=%d investigationDuration=%.2f searchRadius=%.2f minMoveDistance=%.2f waitMin=%.2f waitMax=%.2f lightCover=%d lightCoverSearch=%.2f lightCoverMinMove=%.2f exposedCover=%d exposedDelay=%.2f-%.2f exposedDuration=%.2f proximityRetreat=%d retreatTrigger=%.2f retreatMove=%.2f combatReposition=%d repositionRadius=%.2f repositionMinMove=%.2f repositionDelay=%.2f-%.2f preferredDistance=%.2f-%.2f repositionCooldown=%.2f-%.2f advance=%d fireWhileMoving=%d groupSpacing=%d groupRadius=%.2f groupMax=%d groupRetry=%.2f-%.2f sectorBias=%d flankAngle=%.2f-%.2f forwardPressure=%.2f crowdAngle=%.2f crowdPenalty=%.2f suppression=%d suppressionRadius=%.2f supporters=%d suppressionDuration=%.2f suppressionSemi=%.2f suppressionBurst=%.2f suppressionCooldown=%.2f friendlyFire=%d friendlyTraceRadius=%.2f friendlyHold=%.2f friendlyAdjustCooldown=%.2f friendlyAdjustDistance=%.2f friendlyRisk=%.2f friendlyCloseRisk=%.2f friendlyClosePressure=%d friendlyCloseDistance=%.2f friendlyCloseTraceRadius=%.2f threatMemory=%d threatDuration=%.2f threatStartDelay=%.2f threatMoveDelay=%.2f threatRadius=%.2f threatMinMove=%.2f threatAdvance=%.2f threatStopFire=%d searchSweep=%d sweepRadius=%.2f sweepMinMove=%.2f sweepAdvance=%.2f sweepFlank=%.2f-%.2f sweepCoordRadius=%.2f sweepCrowdAngle=%.2f sweepCrowdPenalty=%.2f sweepWait=%.2f-%.2f sweepContain=%d containChance=%.2f probeChance=%.2f lookRadius=%.2f lookInterval=%.2f-%.2f sharedMemory=%d sharedRadius=%.2f sharedMax=%d sharedRefresh=%.2f sharedHold=%.2f sharedMoveReset=%.2f sharedPursuit=%.2f"),
		*UEnum::GetValueAsString(FireDiscipline),
		AttackRange,
		LoseTargetDistance,
		SemiAutoShotIntervalSeconds,
		SemiAutoShotIntervalJitterSeconds,
		SemiAutoDoubleShotChance,
		AutomaticFireBurstSeconds,
		AutomaticFireBurstJitterSeconds,
		AutomaticFireCooldownSeconds,
		AutomaticFireCooldownJitterSeconds,
		bInvestigateLostTarget ? 1 : 0,
		InvestigationDurationSeconds,
		InvestigationSearchRadius,
		InvestigationMinMoveDistance,
		InvestigationWaitMinSeconds,
		InvestigationWaitMaxSeconds,
		bUseLightCover ? 1 : 0,
		LightCoverSearchRadius,
		LightCoverMinMoveDistance,
		bUseExposedCombatCover ? 1 : 0,
		ExposedCombatCoverDelayMinSeconds,
		ExposedCombatCoverDelayMaxSeconds,
		ExposedCombatCoverDurationSeconds,
		bUseProximityRetreat ? 1 : 0,
		ProximityRetreatTriggerDistance,
		ProximityRetreatMoveDistance,
		bUseCombatReposition ? 1 : 0,
		CombatRepositionRadius,
		CombatRepositionMinMoveDistance,
		CombatRepositionDelayMinSeconds,
		CombatRepositionDelayMaxSeconds,
		CombatRepositionPreferredDistanceMin,
		CombatRepositionPreferredDistanceMax,
		CombatRepositionCooldownMinSeconds,
		CombatRepositionCooldownMaxSeconds,
		bCombatRepositionCanAdvance ? 1 : 0,
		bCombatRepositionFireWhileMoving ? 1 : 0,
		bUseCombatRepositionGroupSpacing ? 1 : 0,
		CombatRepositionGroupRadius,
		CombatRepositionMaxSimultaneousGroupMovers,
		CombatRepositionGroupRetryMinSeconds,
		CombatRepositionGroupRetryMaxSeconds,
		bUseCombatRepositionSectorBias ? 1 : 0,
		CombatRepositionFlankAngleMinDegrees,
		CombatRepositionFlankAngleMaxDegrees,
		CombatRepositionForwardPressureChance,
		CombatRepositionSectorCrowdingAngleDegrees,
		CombatRepositionSectorCrowdingPenalty,
		bUseSuppressionSupport ? 1 : 0,
		SuppressionSupportRadius,
		SuppressionMaxSupporters,
		SuppressionDurationSeconds,
		SuppressionSemiAutoIntervalMultiplier,
		SuppressionAutomaticBurstMultiplier,
		SuppressionAutomaticCooldownMultiplier,
		bUseFriendlyFireDiscipline ? 1 : 0,
		FriendlyFireTraceRadius,
		FriendlyFireBlockedHoldSeconds,
		FriendlyFireAdjustmentCooldownSeconds,
		FriendlyFireAdjustmentDistance,
		FriendlyFireRiskToleranceChance,
		FriendlyFireCloseRangeRiskToleranceChance,
		bUseFriendlyFireCloseRangePressure ? 1 : 0,
		FriendlyFireCloseRangePressureDistance,
		FriendlyFireCloseRangeTraceRadius,
		bUseThreatMemoryPressure ? 1 : 0,
		ThreatMemoryPressureDurationSeconds,
		ThreatMemoryPressureStartDelaySeconds,
		ThreatMemoryPressureMoveDelaySeconds,
		ThreatMemoryPressureMoveRadius,
		ThreatMemoryPressureMinMoveDistance,
		ThreatMemoryPressureAdvanceChance,
		bThreatMemoryStopFire ? 1 : 0,
		bUseControlledSearchSweep ? 1 : 0,
		SearchSweepRadius,
		SearchSweepMinMoveDistance,
		SearchSweepAdvanceChance,
		SearchSweepFlankAngleMinDegrees,
		SearchSweepFlankAngleMaxDegrees,
		SearchSweepCoordinationRadius,
		SearchSweepSectorCrowdingAngleDegrees,
		SearchSweepSectorCrowdingPenalty,
		SearchSweepWaitMinSeconds,
		SearchSweepWaitMaxSeconds,
		bUseSearchSweepContainment ? 1 : 0,
		SearchSweepContainmentChance,
		SearchSweepProbeChance,
		SearchSweepLookAroundRadius,
		SearchSweepLookAroundIntervalMinSeconds,
		SearchSweepLookAroundIntervalMaxSeconds,
		bUseSharedTargetMemory ? 1 : 0,
		SharedTargetMemoryRadius,
		SharedTargetMemoryMaxReceivers,
		SharedTargetMemoryRefreshIntervalSeconds,
		SharedTargetMemoryHoldSeconds,
		SharedTargetMemoryMoveResetDistance,
		SharedTargetMemoryPursuitDistance));
}

void ACombatNPCController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindWantedStateDelegate();
	bCombatStoppedForDeath = false;
	bPoliceCombatExplicitlyActivated = false;
	bReturnToPassivePoliceCleanupOnWantedClear = false;
	bMassReturnFallbackToPassivePoliceCleanup = false;
	MassReturnFallbackPassiveCleanupReason = NAME_None;
	ResetReturnToMassState();
	ResetPassivePoliceCleanupState();
	ResetPoliceSurrenderPromptState();
	InvalidateCombatLineOfSightCache();

	if (ACombatNPCCharacter* CombatCharacter = GetCombatCharacter())
	{
		CombatCharacter->EquipCombatWeapon();
		if (CombatCharacter->IsLawEnforcement())
		{
			bFireAuthorized = false;
			CombatCharacter->StopCombatFire();
			CombatCharacter->ClearCombatTarget();
		}
	}
}

void ACombatNPCController::OnUnPossess()
{
	InvalidateCombatLineOfSightCache();
	StopCombatBehavior(TEXT("UnPossess"));
	UnbindWantedStateDelegate();
	Super::OnUnPossess();
}

void ACombatNPCController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindWantedStateDelegate();
	Super::EndPlay(EndPlayReason);
}

void ACombatNPCController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	const bool bWasMassReturnMove = MassReturnState == ECombatNPCMassReturnState::MovingToMassLane;
	const bool bWasTrailHuntMove = bHasTrailHuntMoveTarget || CurrentTrailHuntMoveSerial != INDEX_NONE;
	Super::OnMoveCompleted(RequestID, Result);

	if (bWasMassReturnMove)
	{
		if (ACombatNPCCharacter* CombatCharacter = GetCombatCharacter())
		{
			HandleReturnToMassMoveCompleted(*CombatCharacter, Result);
		}
		return;
	}

	if (bRoadblockGuardActive)
	{
		bHasRoadblockGuardMoveTarget = false;
		LogRoadblockGuard(
			TEXT("RoadblockGuardMoveCompleted"),
			GetCombatCharacter(),
			FString::Printf(TEXT("result=%s"), *UEnum::GetValueAsString(Result.Code)));
		return;
	}

	if (bPassivePoliceCleanupActive)
	{
		bHasPassivePoliceCleanupMoveTarget = false;
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupMoveCompleted"),
			GetCombatCharacter(),
			FString::Printf(TEXT("result=%s"), *UEnum::GetValueAsString(Result.Code)));
		return;
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("OnMoveCompleted request=%u result=%s hasMoveTarget=%d waiting=%d tacticalState=%s moveStatus=%s currentMoveTarget=%s tacticalMoveTarget=%s"),
		RequestID.GetID(),
		*UEnum::GetValueAsString(Result.Code),
		bHasInvestigationMoveTarget ? 1 : 0,
		bIsWaitingAtInvestigationPoint ? 1 : 0,
		*UEnum::GetValueAsString(TacticalMoveState),
		*UEnum::GetValueAsString(GetMoveStatus()),
		*CurrentInvestigationMoveTarget.ToCompactString(),
		*TacticalMoveTarget.ToCompactString()));

	if (bWasTrailHuntMove)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailMoveCompleted request=%u result=%s hasTrailMove=%d trailMove=%s trailSerial=%d trailMoveSerial=%d consumes=%d staging=%d"),
			RequestID.GetID(),
			*UEnum::GetValueAsString(Result.Code),
			bHasTrailHuntMoveTarget ? 1 : 0,
			*CurrentTrailHuntMoveTarget.ToCompactString(),
			CurrentTrailHuntSerial,
			CurrentTrailHuntMoveSerial,
			bTrailHuntMoveConsumesSerial ? 1 : 0,
			bTrailHuntMoveIsStaging ? 1 : 0));
	}

	if (bWasTrailHuntMove && Result.Code == EPathFollowingResult::Success)
	{
		if (bTrailHuntMoveConsumesSerial && CurrentTrailHuntMoveSerial != INDEX_NONE)
		{
			CurrentTrailHuntSerial = CurrentTrailHuntMoveSerial;
		}

		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailMoveSuccessConsumed request=%u trailSerial=%d moveSerial=%d consumes=%d staging=%d"),
			RequestID.GetID(),
			CurrentTrailHuntSerial,
			CurrentTrailHuntMoveSerial,
			bTrailHuntMoveConsumesSerial ? 1 : 0,
			bTrailHuntMoveIsStaging ? 1 : 0));

		bHasTrailHuntMoveTarget = false;
		bTrailHuntMoveConsumesSerial = false;
		bTrailHuntMoveIsStaging = false;
		CurrentTrailHuntMoveSerial = INDEX_NONE;
		CurrentTrailHuntMoveTarget = FVector::ZeroVector;

		if (UWorld* World = GetWorld())
		{
			NextTrailHuntRequestTime = World->GetTimeSeconds();
		}
	}
}

void ACombatNPCController::RequestForcedLightCoverFromDamage(const FVector& ThreatLocation, AActor* DamageCauser)
{
	if (!bUseLightCover)
	{
		return;
	}

	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	UWorld* World = GetWorld();
	if (!IsValid(CombatCharacter) || !World || CombatCharacter->IsDead())
	{
		return;
	}

	AActor* ResolvedThreatActor = CurrentTargetActor.Get();
	if (!IsValid(ResolvedThreatActor) && IsValid(DamageCauser))
	{
		if (APawn* InstigatorPawn = DamageCauser->GetInstigator())
		{
			ResolvedThreatActor = InstigatorPawn;
		}
		else if (AActor* OwnerActor = DamageCauser->GetOwner())
		{
			if (APawn* OwnerInstigatorPawn = OwnerActor->GetInstigator())
			{
				ResolvedThreatActor = OwnerInstigatorPawn;
			}
			else
			{
				ResolvedThreatActor = OwnerActor;
			}
		}
		else
		{
			ResolvedThreatActor = DamageCauser;
		}
	}

	if (!IsValid(ResolvedThreatActor) && bAutoTargetPlayer)
	{
		ResolvedThreatActor = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (!IsValid(ResolvedThreatActor) || ResolvedThreatActor == CombatCharacter)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverIgnored reason=NoThreatActor damageCauser=%s threat=%s"),
			IsValid(DamageCauser) ? *DamageCauser->GetName() : TEXT("None"),
			*ThreatLocation.ToCompactString()));
		return;
	}

	if (!IsPoliceCombatTargetAllowed(*CombatCharacter, ResolvedThreatActor, TEXT("ForcedLightCover"), false))
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("InvalidTargetRejected event=ForcedLightCover target=%s law=%d wanted=%d explicitActivated=%d"),
			*ResolvedThreatActor->GetName(),
			CombatCharacter->IsLawEnforcement() ? 1 : 0,
			GetWorld() && GetWorld()->GetSubsystem<UCrimeSubsystem>() ? GetWorld()->GetSubsystem<UCrimeSubsystem>()->GetWantedLevel() : 0,
			bPoliceCombatExplicitlyActivated ? 1 : 0));
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	ResetReturnToMassState();
	InvalidateCombatLineOfSightCache();
	CurrentTargetActor = ResolvedThreatActor;
	CombatCharacter->SetCombatTarget(ResolvedThreatActor);
	LastKnownTargetLocation = ThreatLocation.IsNearlyZero() ? CombatCharacter->GetCombatAimLocation() : ThreatLocation;
	bHasLastKnownTargetLocation = true;
	bHasSeenCurrentTarget = true;
	InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);

	const float ThreatDistance = FVector::Dist2D(CombatCharacter->GetActorLocation(), ResolvedThreatActor->GetActorLocation());
	const bool bAlreadyExecutingLightCover = LightCoverState != ECombatNPCLightCoverState::Inactive;
	if (bUseProximityRetreat && ThreatDistance <= ProximityRetreatTriggerDistance)
	{
		ResetLightCoverState();
		bForcedLightCoverActive = false;
		ForcedLightCoverEndTime = -1000.0f;
		NextTacticalMoveAttemptTime = CurrentTimeSeconds;
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverSkipped reason=ThreatTooClose target=%s distance=%.2f retreatTrigger=%.2f"),
			*ResolvedThreatActor->GetName(),
			ThreatDistance,
			ProximityRetreatTriggerDistance));
		return;
	}

	if (!bAlreadyExecutingLightCover && TacticalMoveState == ECombatNPCTacticalMoveState::Retreating)
	{
		NextDamageLightCoverAttemptTime = CurrentTimeSeconds + FMath::Max(0.25f, MoveRequestIntervalSeconds);
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverSkipped reason=TacticalRetreatActive target=%s retryAt=%.2f"),
			*ResolvedThreatActor->GetName(),
			NextDamageLightCoverAttemptTime));
		return;
	}

	if (!bAlreadyExecutingLightCover && CurrentTimeSeconds < NextDamageLightCoverAttemptTime)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverSkipped reason=DamageCoverCooldown target=%s retryAt=%.2f currentTime=%.2f"),
			*ResolvedThreatActor->GetName(),
			NextDamageLightCoverAttemptTime,
			CurrentTimeSeconds));
		return;
	}

	bForcedLightCoverActive = true;
	ForcedLightCoverEndTime = FMath::Max(
		ForcedLightCoverEndTime,
		CurrentTimeSeconds + FMath::Max(0.0f, LightCoverForcedDurationSeconds));
	ResetExposedCombatCoverState();
	ResetInvestigationLoopState();
	ResetThreatMemoryPressure();

	if (bAlreadyExecutingLightCover)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverExtended reason=DamageTaken target=%s threat=%s forcedUntil=%.2f state=%s"),
			*ResolvedThreatActor->GetName(),
			*LastKnownTargetLocation.ToCompactString(),
			ForcedLightCoverEndTime,
			*UEnum::GetValueAsString(LightCoverState)));
		return;
	}

	NextLightCoverAttemptTime = CurrentTimeSeconds;
	LogInvestigationDebug(FString::Printf(
		TEXT("ForcedLightCoverRequested reason=DamageTaken target=%s threat=%s forcedUntil=%.2f"),
		*ResolvedThreatActor->GetName(),
		*LastKnownTargetLocation.ToCompactString(),
		ForcedLightCoverEndTime));

	if (TryBeginLightCover(*CombatCharacter, *ResolvedThreatActor, CurrentTimeSeconds))
	{
		NextDamageLightCoverAttemptTime = CurrentTimeSeconds + FMath::Max(0.35f, MoveRequestIntervalSeconds);
	}
	else
	{
		NextDamageLightCoverAttemptTime = CurrentTimeSeconds + FMath::Max(0.35f, ResolveLightCoverReuseCooldownSeconds());
		LogInvestigationDebug(FString::Printf(
			TEXT("ForcedLightCoverNoPlanNoInterrupt retryAt=%.2f"),
			NextDamageLightCoverAttemptTime));
	}
}

void ACombatNPCController::BeginWeaponDrawnWarning(
	AActor* WarningTarget,
	const float StandDownSeconds,
	const bool bReturnToMassOnStandDown)
{
	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	UWorld* World = GetWorld();
	if (!IsValid(CombatCharacter) || !World || CombatCharacter->IsDead() || !IsValid(WarningTarget) || WarningTarget == CombatCharacter)
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	ResetReturnToMassState();
	InvalidateCombatLineOfSightCache();
	CurrentTargetActor = WarningTarget;
	LastKnownTargetLocation = WarningTarget->GetActorLocation();
	AttackWindowStartTime = -1000.0f;
	NextAttackAllowedTime = CurrentTimeSeconds;
	AutomaticBurstEndTime = -1000.0f;
	InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);
	bAutomaticBurstActive = false;
	bAttackWindowActive = false;
	bHasLastKnownTargetLocation = true;
	bHasSeenCurrentTarget = true;
	bWasInvestigatingLastTick = false;
	bFireAuthorized = false;
	bWarningAimOnly = true;
	bReturnToMassOnWarningStandDown = bReturnToMassOnStandDown;
	WarningStandDownEndTime = CurrentTimeSeconds + FMath::Max(0.0f, StandDownSeconds);
	ResetInvestigationLoopState();
	ResetLightCoverState();
	ResetTacticalMoveState();
	ResetThreatMemoryPressure();
	ResetPoliceSurrenderPromptState();
	SuppressionSupportEndTime = -1000.0f;
	NextFriendlyFireAdjustmentAttemptTime = WarningStandDownEndTime;
	LastFriendlyFireBlockLogTime = -1000.0f;
	NextLightCoverAttemptTime = WarningStandDownEndTime;
	NextDamageLightCoverAttemptTime = WarningStandDownEndTime;
	NextTacticalMoveAttemptTime = WarningStandDownEndTime;
	NextProximityRetreatAttemptTime = WarningStandDownEndTime;
	bForcedLightCoverActive = false;
	ForcedLightCoverEndTime = -1000.0f;

	CombatCharacter->SetCombatTarget(WarningTarget);
	CombatCharacter->SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Ready);
	CombatCharacter->StopCombatFire();
	StopMovement();
	SetFocus(WarningTarget, EAIFocusPriority::Gameplay);

	LogInvestigationDebug(FString::Printf(
		TEXT("WeaponDrawnWarningBegin target=%s standDownAt=%.2f returnToMass=%d"),
		*WarningTarget->GetName(),
		WarningStandDownEndTime,
		bReturnToMassOnWarningStandDown ? 1 : 0));
}

bool ACombatNPCController::AuthorizeCombatFire(AActor* NewTarget, const FVector& ThreatLocation, const FName Reason)
{
	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	UWorld* World = GetWorld();
	if (!IsValid(CombatCharacter) || !World || CombatCharacter->IsDead())
	{
		return false;
	}

	AActor* ResolvedTarget = IsValid(NewTarget) ? NewTarget : CurrentTargetActor.Get();
	if (bAutoTargetPlayer && Cast<ACombatNPCCharacter>(ResolvedTarget))
	{
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			ResolvedTarget = PlayerPawn;
		}
	}

	if (!IsValid(ResolvedTarget) && bAutoTargetPlayer)
	{
		ResolvedTarget = UGameplayStatics::GetPlayerPawn(this, 0);
	}

	if (!IsValid(ResolvedTarget) || ResolvedTarget == CombatCharacter)
	{
		return false;
	}

	if (!IsPoliceCombatTargetAllowed(*CombatCharacter, ResolvedTarget, Reason, true))
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("FireAuthorizationRejected reason=%s target=%s law=%d wanted=%d explicitActivated=%d targetAlive=%d"),
			*Reason.ToString(),
			*ResolvedTarget->GetName(),
			CombatCharacter->IsLawEnforcement() ? 1 : 0,
			GetWorld() && GetWorld()->GetSubsystem<UCrimeSubsystem>() ? GetWorld()->GetSubsystem<UCrimeSubsystem>()->GetWantedLevel() : 0,
			bPoliceCombatExplicitlyActivated ? 1 : 0,
			IsPlayerTargetAlive(ResolvedTarget) ? 1 : 0));
		return false;
	}

	if (CombatCharacter->IsLawEnforcement())
	{
		bPoliceCombatExplicitlyActivated = true;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	const bool bWasPassivePoliceCleanupActive = bPassivePoliceCleanupActive;
	const bool bWasRoadblockGuardActive = bRoadblockGuardActive;
	ResetReturnToMassState();
	ResetRoadblockGuardState();
	bMassReturnFallbackToPassivePoliceCleanup = false;
	MassReturnFallbackPassiveCleanupReason = NAME_None;
	if (bWasPassivePoliceCleanupActive)
	{
		ResetPassivePoliceCleanupState();
		StopMovement();
	}
	InvalidateCombatLineOfSightCache();
	const bool bWasWarningAimOnly = bWarningAimOnly;
	if (!bWasWarningAimOnly && bFireAuthorized && CurrentTargetActor.Get() == ResolvedTarget)
	{
		LastKnownTargetLocation = ThreatLocation.IsNearlyZero() ? ResolvedTarget->GetActorLocation() : ThreatLocation;
		InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);
		bHasLastKnownTargetLocation = true;
		bHasSeenCurrentTarget = true;
		bWasInvestigatingLastTick = false;
		ResetThreatMemoryPressure();
		CombatCharacter->SetCombatTarget(ResolvedTarget);
		CombatCharacter->SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hostile);
		SetFocus(ResolvedTarget, EAIFocusPriority::Gameplay);

		LogInvestigationDebug(FString::Printf(
			TEXT("CombatFireAuthorizationRefreshed reason=%s target=%s threat=%s policeActivated=%d"),
			*Reason.ToString(),
			*ResolvedTarget->GetName(),
			*LastKnownTargetLocation.ToCompactString(),
			bPoliceCombatExplicitlyActivated ? 1 : 0));
		ReportPoliceCombatEngagement(*CombatCharacter, ResolvedTarget, CombatCharacter->GetActorLocation(), Reason);
		if (bWasPassivePoliceCleanupActive)
		{
			LogPoliceInfantryLifecycle(
				TEXT("PassiveCleanupReactivated"),
				CombatCharacter,
				FString::Printf(
					TEXT("reason=%s target=%s mode=refresh"),
					*Reason.ToString(),
					*GetNameSafe(ResolvedTarget)));
		}
		if (bWasRoadblockGuardActive)
		{
			LogRoadblockGuard(
				TEXT("RoadblockGuardCombatActivated"),
				CombatCharacter,
				FString::Printf(TEXT("reason=%s target=%s mode=refresh"), *Reason.ToString(), *GetNameSafe(ResolvedTarget)));
		}

		return true;
	}

	bFireAuthorized = true;
	bWarningAimOnly = false;
	bReturnToMassOnWarningStandDown = false;
	WarningStandDownEndTime = -1000.0f;

	ResetInvestigationLoopState();
	ResetLightCoverState();
	ResetTacticalMoveState();
	ResetThreatMemoryPressure();
	SuppressionSupportEndTime = -1000.0f;
	NextFriendlyFireAdjustmentAttemptTime = CurrentTimeSeconds;
	LastFriendlyFireBlockLogTime = -1000.0f;
	bForcedLightCoverActive = false;
	ForcedLightCoverEndTime = -1000.0f;

	CurrentTargetActor = ResolvedTarget;
	LastKnownTargetLocation = ThreatLocation.IsNearlyZero() ? ResolvedTarget->GetActorLocation() : ThreatLocation;
	AttackWindowStartTime = bWasWarningAimOnly ? (CurrentTimeSeconds - AimDelaySeconds) : CurrentTimeSeconds;
	NextAttackAllowedTime = CurrentTimeSeconds;
	AutomaticBurstEndTime = -1000.0f;
	InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);
	bAutomaticBurstActive = false;
	bAttackWindowActive = bWasWarningAimOnly;
	bHasLastKnownTargetLocation = true;
	bHasSeenCurrentTarget = true;
	bWasInvestigatingLastTick = false;
	NextLightCoverAttemptTime = CurrentTimeSeconds + FMath::FRandRange(0.15f, 0.45f);
	NextDamageLightCoverAttemptTime = 0.0f;
	NextTacticalMoveAttemptTime = CurrentTimeSeconds + FMath::FRandRange(0.25f, 0.65f);
	NextProximityRetreatAttemptTime = 0.0f;

	CombatCharacter->SetCombatTarget(ResolvedTarget);
	CombatCharacter->SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hostile);
	if (bWasWarningAimOnly)
	{
		CombatCharacter->CommitWarningCombatEscalation();
	}
	SetFocus(ResolvedTarget, EAIFocusPriority::Gameplay);

	LogInvestigationDebug(FString::Printf(
		TEXT("CombatFireAuthorized reason=%s target=%s threat=%s wasWarning=%d policeActivated=%d"),
		*Reason.ToString(),
		*ResolvedTarget->GetName(),
		*LastKnownTargetLocation.ToCompactString(),
		bWasWarningAimOnly ? 1 : 0,
		bPoliceCombatExplicitlyActivated ? 1 : 0));
	ReportPoliceCombatEngagement(*CombatCharacter, ResolvedTarget, CombatCharacter->GetActorLocation(), Reason);
	if (bWasPassivePoliceCleanupActive)
	{
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupReactivated"),
			CombatCharacter,
			FString::Printf(
				TEXT("reason=%s target=%s mode=newAuthorization"),
				*Reason.ToString(),
				*GetNameSafe(ResolvedTarget)));
	}
	if (bWasRoadblockGuardActive)
	{
		LogRoadblockGuard(
			TEXT("RoadblockGuardCombatActivated"),
			CombatCharacter,
			FString::Printf(TEXT("reason=%s target=%s mode=newAuthorization"), *Reason.ToString(), *GetNameSafe(ResolvedTarget)));
	}

	return true;
}

bool ACombatNPCController::BeginRoadblockGuard(
	AActor*,
	AActor*,
	FVector,
	FVector,
	const float,
	const FName)
{
	ResetRoadblockGuardState();
	return false;
}

bool ACombatNPCController::RequestWarningStandDown(const FName Reason)
{
	if (!bWarningAimOnly)
	{
		return false;
	}

	CompleteWarningStandDown(Reason);
	return true;
}

bool ACombatNPCController::BeginPassivePoliceCleanup(const FName Reason)
{
	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	UWorld* World = GetWorld();
	if (!IsValid(CombatCharacter) || !CombatCharacter->IsLawEnforcement() || CombatCharacter->IsDead() || !World)
	{
		return false;
	}

	const FString PassiveCleanupStopReason = FString::Printf(TEXT("PassivePoliceCleanup:%s"), *Reason.ToString());
	StopCombatBehavior(PassiveCleanupStopReason);
	if (!IsValid(CombatCharacter) || CombatCharacter->IsActorBeingDestroyed())
	{
		return true;
	}

	if (bPassivePoliceCleanupActive)
	{
		return true;
	}

	if (MassReturnState != ECombatNPCMassReturnState::Inactive)
	{
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupMassReturn"),
			CombatCharacter,
			FString::Printf(TEXT("reason=%s"), *Reason.ToString()));
		return true;
	}

	StartPassivePoliceCleanupState(*CombatCharacter, Reason, TEXT("PassiveCleanupBegin"));
	return true;
}

void ACombatNPCController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	if (!IsValid(CombatCharacter))
	{
		return;
	}

	if (CombatCharacter->IsDead())
	{
		if (!bCombatStoppedForDeath)
		{
			StopCombatBehavior(TEXT("CombatCharacterDead"));
			bCombatStoppedForDeath = true;
		}
		return;
	}
	bCombatStoppedForDeath = false;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	if (MassReturnState != ECombatNPCMassReturnState::Inactive)
	{
		UpdateReturnToMassBehavior(*CombatCharacter, CurrentTimeSeconds);
		return;
	}

	if (bPassivePoliceCleanupActive)
	{
		UpdatePassivePoliceCleanup(*CombatCharacter, CurrentTimeSeconds);
		return;
	}

	if (bRoadblockGuardActive && UpdateRoadblockGuard(*CombatCharacter, CurrentTimeSeconds))
	{
		return;
	}

	AActor* DesiredTarget = ResolveDesiredTarget();
	UpdateTargetSelection(*CombatCharacter, DesiredTarget, CurrentTimeSeconds);
	UpdateCombatBehavior(*CombatCharacter, CurrentTimeSeconds);
}

ACombatNPCCharacter* ACombatNPCController::GetCombatCharacter() const
{
	return Cast<ACombatNPCCharacter>(GetPawn());
}

AActor* ACombatNPCController::ResolveDesiredTarget() const
{
	if (bPassivePoliceCleanupActive)
	{
		return nullptr;
	}

	if (!bAutoTargetPlayer)
	{
		return CurrentTargetActor.Get();
	}

	if (const ACombatNPCCharacter* CombatCharacter = GetCombatCharacter())
	{
		if (CombatCharacter->IsLawEnforcement())
		{
			if (bWarningAimOnly)
			{
				return CurrentTargetActor.Get();
			}

			AActor* ExistingTargetActor = CurrentTargetActor.Get();
			return IsPoliceCombatTargetAllowed(*CombatCharacter, ExistingTargetActor, TEXT("AutoTargetPlayer"), false)
				? UGameplayStatics::GetPlayerPawn(this, 0)
				: ExistingTargetActor;
		}
	}

	return UGameplayStatics::GetPlayerPawn(this, 0);
}

bool ACombatNPCController::IsControlledLawEnforcement() const
{
	const ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	return IsValid(CombatCharacter) && CombatCharacter->IsLawEnforcement();
}

bool ACombatNPCController::IsExplicitPoliceCombatActivationReason(const FName Reason) const
{
	static const FName CrimeEscalationName(TEXT("CrimeEscalation"));
	static const FName GunshotName(TEXT("Gunshot"));
	static const FName PoliceVehicleDismountName(TEXT("PoliceVehicleDismount"));
	static const FName PassiveCleanupWantedReactivatedName(TEXT("PassiveCleanupWantedReactivated"));
	static const FName RoadblockGuardContactName(TEXT("RoadblockGuardContact"));

	return Reason == CrimeEscalationName ||
		Reason == GunshotName ||
		Reason == PoliceVehicleDismountName ||
		Reason == PassiveCleanupWantedReactivatedName ||
		Reason == RoadblockGuardContactName;
}

bool ACombatNPCController::IsPlayerTargetAlive(const AActor* TargetActor) const
{
	if (const AMyGASPCharacter* TargetCharacter = Cast<const AMyGASPCharacter>(TargetActor))
	{
		return !TargetCharacter->IsDead();
	}

	return true;
}

bool ACombatNPCController::IsPlayerControlledCombatTarget(const AActor* TargetActor) const
{
	if (!IsValid(TargetActor))
	{
		return false;
	}

	if (const APawn* TargetPawn = Cast<const APawn>(TargetActor))
	{
		if (TargetPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (const AController* TargetController = Cast<const AController>(TargetActor))
	{
		if (TargetController->IsPlayerController())
		{
			return true;
		}
	}

	if (const APawn* InstigatorPawn = TargetActor->GetInstigator())
	{
		if (InstigatorPawn->IsPlayerControlled())
		{
			return true;
		}
	}

	if (const AActor* OwnerActor = TargetActor->GetOwner())
	{
		if (const APawn* OwnerPawn = Cast<const APawn>(OwnerActor))
		{
			if (OwnerPawn->IsPlayerControlled())
			{
				return true;
			}
		}
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	return IsValid(PlayerPawn) &&
		(TargetActor == PlayerPawn ||
		 TargetActor->GetInstigator() == PlayerPawn ||
		 TargetActor->GetOwner() == PlayerPawn);
}

void ACombatNPCController::ReportPoliceCombatEngagement(
	ACombatNPCCharacter& CombatCharacter,
	AActor* TargetActor,
	const FVector& EngagementLocation,
	const FName Reason) const
{
	if (!CombatCharacter.IsLawEnforcement() ||
		CombatCharacter.IsDead() ||
		!bFireAuthorized ||
		bWarningAimOnly ||
		!IsPlayerControlledCombatTarget(TargetActor))
	{
		return;
	}

	if (UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr)
	{
		CrimeSubsystem->ReportPoliceEngagement(
			&CombatCharacter,
			TargetActor,
			EngagementLocation,
			Reason.IsNone() ? FName(TEXT("CombatFire")) : Reason);
	}
}

bool ACombatNPCController::IsPoliceCombatTargetAllowed(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor* TargetActor,
	const FName Reason,
	const bool bAllowExplicitActivation) const
{
	if (!CombatCharacter.IsLawEnforcement())
	{
		return true;
	}

	if (CombatCharacter.IsDead() || !IsValid(TargetActor) || TargetActor == &CombatCharacter || !IsPlayerTargetAlive(TargetActor))
	{
		return false;
	}

	const bool bExplicitActivation = bAllowExplicitActivation && IsExplicitPoliceCombatActivationReason(Reason);
	if (bPassivePoliceCleanupActive && !bExplicitActivation)
	{
		return false;
	}

	const UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr;
	const bool bWantedActive = CrimeSubsystem && CrimeSubsystem->GetWantedLevel() > 0;
	if (bAllowExplicitActivation && bWantedActive)
	{
		return true;
	}

	if (bExplicitActivation)
	{
		return true;
	}

	if (bWarningAimOnly)
	{
		return bWantedActive;
	}

	return bPoliceCombatExplicitlyActivated && bWantedActive;
}

void ACombatNPCController::BindWantedStateDelegate()
{
	if (UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr)
	{
		CrimeSubsystem->OnWantedLevelChanged.AddUniqueDynamic(this, &ACombatNPCController::HandleWantedLevelChanged);
	}
}

void ACombatNPCController::UnbindWantedStateDelegate()
{
	if (UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr)
	{
		CrimeSubsystem->OnWantedLevelChanged.RemoveDynamic(this, &ACombatNPCController::HandleWantedLevelChanged);
	}
}

void ACombatNPCController::StandDownPoliceCombat(const FName Reason)
{
	if (!IsControlledLawEnforcement())
	{
		return;
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("PoliceCombatStandDown reason=%s target=%s fireAuthorized=%d explicitActivated=%d warning=%d"),
		*Reason.ToString(),
		CurrentTargetActor.IsValid() ? *CurrentTargetActor->GetName() : TEXT("None"),
		bFireAuthorized ? 1 : 0,
		bPoliceCombatExplicitlyActivated ? 1 : 0,
		bWarningAimOnly ? 1 : 0));

	bPoliceCombatExplicitlyActivated = false;
	StopCombatBehavior(Reason.ToString());
}

void ACombatNPCController::HandleWantedLevelChanged(const int32 NewWantedLevel, const int32 PreviousWantedLevel)
{
	if (!IsControlledLawEnforcement())
	{
		return;
	}

	if (NewWantedLevel > 0)
	{
		if (bPassivePoliceCleanupActive)
		{
			if (ACombatNPCCharacter* CombatCharacter = GetCombatCharacter())
			{
				TryReactivatePassivePoliceCleanup(*CombatCharacter, NewWantedLevel, PreviousWantedLevel);
			}
		}
		return;
	}

	if (bRoadblockGuardActive)
	{
		const FName PassiveCleanupReason = PreviousWantedLevel > 0
			? FName(TEXT("WantedClearStandDown"))
			: FName(TEXT("WantedZeroStandDown"));
		LogRoadblockGuard(
			TEXT("RoadblockGuardStandDown"),
			GetCombatCharacter(),
			FString::Printf(TEXT("reason=WantedCleared previousWanted=%d newWanted=%d"), PreviousWantedLevel, NewWantedLevel));
		BeginPassivePoliceCleanup(PassiveCleanupReason);
		return;
	}

	if (bReturnToPassivePoliceCleanupOnWantedClear)
	{
		bReturnToPassivePoliceCleanupOnWantedClear = false;
		const FName PassiveCleanupReason = PreviousWantedLevel > 0
			? FName(TEXT("WantedClearStandDown"))
			: FName(TEXT("WantedZeroStandDown"));
		if (ACombatNPCCharacter* CombatCharacter = GetCombatCharacter())
		{
			LogPoliceInfantryLifecycle(
				TEXT("PassiveCleanupReentry"),
				CombatCharacter,
				FString::Printf(
					TEXT("reason=%s previousWanted=%d newWanted=%d"),
					*PassiveCleanupReason.ToString(),
					PreviousWantedLevel,
					NewWantedLevel));
		}
		BeginPassivePoliceCleanup(PassiveCleanupReason);
		return;
	}

	if (CurrentTargetActor.IsValid() || bFireAuthorized || bWarningAimOnly || bPoliceCombatExplicitlyActivated)
	{
		const FName StandDownReason = PreviousWantedLevel > 0
			? FName(TEXT("WantedClearStandDown"))
			: FName(TEXT("WantedZeroStandDown"));
		StandDownPoliceCombat(StandDownReason);
	}
}

void ACombatNPCController::StopCombatBehavior(const FString& Reason)
{
	InvalidateCombatLineOfSightCache();
	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	ResetPassivePoliceCleanupState();
	ResetRoadblockGuardState();
	ResetPoliceSurrenderPromptState();
	const bool bPassiveCleanupStop =
		Reason.StartsWith(TEXT("PassivePoliceCleanup"), ESearchCase::IgnoreCase);

	LogInvestigationDebug(FString::Printf(
		TEXT("StopCombatBehavior reason=%s target=%s lastKnown=%s moveTarget=%s tacticalMoveTarget=%s tacticalState=%s waiting=%d hasMoveTarget=%d"),
		*Reason,
		CurrentTargetActor.IsValid() ? *CurrentTargetActor->GetName() : TEXT("None"),
		*LastKnownTargetLocation.ToCompactString(),
		*CurrentInvestigationMoveTarget.ToCompactString(),
		*TacticalMoveTarget.ToCompactString(),
		*UEnum::GetValueAsString(TacticalMoveState),
		bIsWaitingAtInvestigationPoint ? 1 : 0,
		bHasInvestigationMoveTarget ? 1 : 0));
	LogTrailHuntTrace(FString::Printf(
		TEXT("TrailCombatStopped reason=%s lastKnown=%s trailMove=%s trailSerial=%d trailMoveSerial=%d hasTrailMove=%d investigationRemaining=%.2f %s"),
		*Reason,
		*LastKnownTargetLocation.ToCompactString(),
		*CurrentTrailHuntMoveTarget.ToCompactString(),
		CurrentTrailHuntSerial,
		CurrentTrailHuntMoveSerial,
		bHasTrailHuntMoveTarget ? 1 : 0,
		FMath::Max(0.0f, InvestigationEndTime - (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f)),
		CurrentTargetActor.IsValid() ? *BuildTrailDebugSummary(*CurrentTargetActor.Get()) : TEXT("trailTarget=none")));

	if (CombatCharacter)
	{
		CombatCharacter->StopCombatFire();
		CombatCharacter->ClearCombatTarget();
	}

	CurrentTargetActor = nullptr;
	LastKnownTargetLocation = FVector::ZeroVector;
	AttackWindowStartTime = -1000.0f;
	NextAttackAllowedTime = 0.0f;
	NextMoveRequestTime = 0.0f;
	AutomaticBurstEndTime = -1000.0f;
	InvestigationEndTime = -1000.0f;
	bAutomaticBurstActive = false;
	bAttackWindowActive = false;
	bHasLastKnownTargetLocation = false;
	bHasSeenCurrentTarget = false;
	bWasInvestigatingLastTick = false;
	ResetInvestigationLoopState();
	ResetLightCoverState();
	ResetTacticalMoveState();
	ResetThreatMemoryPressure();
	SuppressionSupportEndTime = -1000.0f;
	NextFriendlyFireAdjustmentAttemptTime = 0.0f;
	LastFriendlyFireBlockLogTime = -1000.0f;
	NextSharedTargetMemoryBroadcastTime = 0.0f;
	NextLightCoverAttemptTime = 0.0f;
	NextDamageLightCoverAttemptTime = 0.0f;
	NextTacticalMoveAttemptTime = 0.0f;
	NextProximityRetreatAttemptTime = 0.0f;
	ForcedLightCoverEndTime = -1000.0f;
	bForcedLightCoverActive = false;
	bPoliceCombatExplicitlyActivated = false;
	bFireAuthorized = !IsValid(CombatCharacter) || !CombatCharacter->IsLawEnforcement();
	bWarningAimOnly = false;
	bReturnToMassOnWarningStandDown = false;
	WarningStandDownEndTime = -1000.0f;
	ClearFocus(EAIFocusPriority::Gameplay);
	StopMovement();

	if (IsValid(CombatCharacter) && ShouldReturnToMassAfterStop(Reason, *CombatCharacter))
	{
		bMassReturnFallbackToPassivePoliceCleanup = bPassiveCleanupStop;
		MassReturnFallbackPassiveCleanupReason = bPassiveCleanupStop
			? FName(*Reason.RightChop(FCString::Strlen(TEXT("PassivePoliceCleanup:"))))
			: NAME_None;
		const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		if (!TryStartReturnToMass(*CombatCharacter, Reason, CurrentTimeSeconds))
		{
			if (!bPassiveCleanupStop)
			{
				CombatCharacter->DespawnAfterMassReturnFailure();
			}
		}
	}
	else if (!bPassiveCleanupStop)
	{
		bMassReturnFallbackToPassivePoliceCleanup = false;
		MassReturnFallbackPassiveCleanupReason = NAME_None;
	}
}

bool ACombatNPCController::ShouldReturnToMassAfterStop(
	const FString& Reason,
	const ACombatNPCCharacter& CombatCharacter) const
{
	if (Reason.Equals(TEXT("UnPossess"), ESearchCase::IgnoreCase) ||
		Reason.Equals(TEXT("CombatCharacterDead"), ESearchCase::IgnoreCase))
	{
		return false;
	}

	return CombatCharacter.ShouldEndMassCombatAfterDisengage();
}

bool ACombatNPCController::TryStartReturnToMass(
	ACombatNPCCharacter& CombatCharacter,
	const FString& Reason,
	const float CurrentTimeSeconds)
{
	ResetReturnToMassState();

	if (!CombatCharacter.CanReturnToMassAfterCombat())
	{
		return false;
	}

	MassReturnState = ECombatNPCMassReturnState::MovingToMassLane;
	MassReturnStartedTime = CurrentTimeSeconds;
	NextMassReturnRetryTime = CurrentTimeSeconds;
	MassReturnMoveFailureCount = 0;

	CombatCharacter.StopCombatFire();
	CombatCharacter.SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	CombatCharacter.ClearCombatTarget();
	ClearFocus(EAIFocusPriority::Gameplay);

	LogInvestigationDebug(FString::Printf(
		TEXT("MassReturnBegin reason=%s actorLocation=%s"),
		*Reason,
		*CombatCharacter.GetActorLocation().ToCompactString()));

	return TryRequestReturnToMassMove(CombatCharacter, CurrentTimeSeconds);
}

bool ACombatNPCController::TryRequestReturnToMassMove(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	if (!CombatCharacter.CanReturnToMassAfterCombat())
	{
		ResetReturnToMassState();
		return false;
	}

	FVector ReturnLocation = FVector::ZeroVector;
	if (!CombatCharacter.FindMassReturnLocation(ReturnLocation))
	{
		LogInvestigationDebug(TEXT("MassReturnFailed reason=NoZoneGraphLane"));
		if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("NoZoneGraphLane")))
		{
			return false;
		}
		ResetReturnToMassState();
		CombatCharacter.DespawnAfterMassReturnFailure();
		return false;
	}

	MassReturnMoveTarget = ReturnLocation;
	bHasMassReturnMoveTarget = true;
	const float AcceptanceRadius = FMath::Max(25.0f, CombatCharacter.GetMassReturnAcceptanceRadius());
	if (FVector::Dist2D(CombatCharacter.GetActorLocation(), MassReturnMoveTarget) <= AcceptanceRadius)
	{
		return TryCompleteReturnToMass(CombatCharacter, TEXT("AlreadyAtMassLane"));
	}

	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		MassReturnMoveTarget,
		AcceptanceRadius,
		true,
		true,
		true,
		true,
		nullptr,
		false);

	LogInvestigationDebug(FString::Printf(
		TEXT("MassReturnMoveRequest result=%s current=%s target=%s acceptance=%.2f"),
		*UEnum::GetValueAsString(MoveRequestResult),
		*CombatCharacter.GetActorLocation().ToCompactString(),
		*MassReturnMoveTarget.ToCompactString(),
		AcceptanceRadius));

	if (MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		return TryCompleteReturnToMass(CombatCharacter, TEXT("AlreadyAtMassLane"));
	}

	if (MoveRequestResult == EPathFollowingRequestResult::Failed)
	{
		++MassReturnMoveFailureCount;
		NextMassReturnRetryTime = CurrentTimeSeconds + FMath::Max(0.1f, CombatCharacter.GetMassReturnRetryIntervalSeconds());
		if (MassReturnMoveFailureCount > CombatCharacter.GetMassReturnMaxMoveFailures())
		{
			LogInvestigationDebug(TEXT("MassReturnFailed reason=MoveRequestFailed"));
			if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("MoveRequestFailed")))
			{
				return false;
			}
			ResetReturnToMassState();
			CombatCharacter.DespawnAfterMassReturnFailure();
		}
		return false;
	}

	NextMassReturnRetryTime = CurrentTimeSeconds + FMath::Max(0.1f, CombatCharacter.GetMassReturnRetryIntervalSeconds());
	return true;
}

void ACombatNPCController::UpdateReturnToMassBehavior(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	if (!CombatCharacter.CanReturnToMassAfterCombat())
	{
		if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("CannotReturnToMass")))
		{
			return;
		}
		ResetReturnToMassState();
		CombatCharacter.DespawnAfterMassReturnFailure();
		return;
	}

	const float MaxDurationSeconds = FMath::Max(1.0f, CombatCharacter.GetMassReturnMaxDurationSeconds());
	if (CurrentTimeSeconds - MassReturnStartedTime > MaxDurationSeconds)
	{
		LogInvestigationDebug(TEXT("MassReturnFailed reason=TimedOut"));
		if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("TimedOut")))
		{
			return;
		}
		ResetReturnToMassState();
		CombatCharacter.DespawnAfterMassReturnFailure();
		return;
	}

	CombatCharacter.StopCombatFire();
	CombatCharacter.ClearCombatTarget();
	CombatCharacter.SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
	ClearFocus(EAIFocusPriority::Gameplay);

	const float AcceptanceRadius = FMath::Max(25.0f, CombatCharacter.GetMassReturnAcceptanceRadius());
	if (bHasMassReturnMoveTarget &&
		FVector::Dist2D(CombatCharacter.GetActorLocation(), MassReturnMoveTarget) <= AcceptanceRadius)
	{
		if (CurrentTimeSeconds >= NextMassReturnRetryTime)
		{
			TryCompleteReturnToMass(CombatCharacter, TEXT("ReachedMassLane"));
		}
		return;
	}

	if (GetMoveStatus() == EPathFollowingStatus::Idle && CurrentTimeSeconds >= NextMassReturnRetryTime)
	{
		TryRequestReturnToMassMove(CombatCharacter, CurrentTimeSeconds);
	}
}

void ACombatNPCController::HandleReturnToMassMoveCompleted(
	ACombatNPCCharacter& CombatCharacter,
	const FPathFollowingResult& Result)
{
	if (MassReturnState == ECombatNPCMassReturnState::Inactive)
	{
		return;
	}

	if (Result.Code == EPathFollowingResult::Success)
	{
		TryCompleteReturnToMass(CombatCharacter, TEXT("MoveCompleted"));
		return;
	}

	++MassReturnMoveFailureCount;
	if (UWorld* World = GetWorld())
	{
		NextMassReturnRetryTime = World->GetTimeSeconds() + FMath::Max(0.1f, CombatCharacter.GetMassReturnRetryIntervalSeconds());
	}

	if (MassReturnMoveFailureCount > CombatCharacter.GetMassReturnMaxMoveFailures())
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("MassReturnFailed reason=MoveCompleted code=%s"),
			*UEnum::GetValueAsString(Result.Code)));
		if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("MoveCompletedFailed")))
		{
			return;
		}
		ResetReturnToMassState();
		CombatCharacter.DespawnAfterMassReturnFailure();
	}
}

bool ACombatNPCController::TryCompleteReturnToMass(
	ACombatNPCCharacter& CombatCharacter,
	const TCHAR* Reason)
{
	LogInvestigationDebug(FString::Printf(
		TEXT("MassReturnCompleteAttempt reason=%s actorLocation=%s target=%s"),
		Reason,
		*CombatCharacter.GetActorLocation().ToCompactString(),
		*MassReturnMoveTarget.ToCompactString()));

	if (CombatCharacter.ReturnToMassAfterCombatDisengage())
	{
		ResetReturnToMassState();
		return true;
	}

	++MassReturnMoveFailureCount;
	if (UWorld* World = GetWorld())
	{
		NextMassReturnRetryTime = World->GetTimeSeconds() + FMath::Max(0.1f, CombatCharacter.GetMassReturnRetryIntervalSeconds());
	}
	if (MassReturnMoveFailureCount > CombatCharacter.GetMassReturnMaxMoveFailures())
	{
		LogInvestigationDebug(TEXT("MassReturnFailed reason=ResumeRejected"));
		if (TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(CombatCharacter, TEXT("ResumeRejected")))
		{
			return false;
		}
		ResetReturnToMassState();
		CombatCharacter.DespawnAfterMassReturnFailure();
	}
	return false;
}

void ACombatNPCController::ResetReturnToMassState()
{
	MassReturnState = ECombatNPCMassReturnState::Inactive;
	MassReturnMoveTarget = FVector::ZeroVector;
	bHasMassReturnMoveTarget = false;
	MassReturnStartedTime = -1000.0f;
	NextMassReturnRetryTime = 0.0f;
	MassReturnMoveFailureCount = 0;
}

void ACombatNPCController::StartPassivePoliceCleanupState(
	ACombatNPCCharacter& CombatCharacter,
	const FName Reason,
	const TCHAR* EventName)
{
	UWorld* World = GetWorld();
	bMassReturnFallbackToPassivePoliceCleanup = false;
	MassReturnFallbackPassiveCleanupReason = NAME_None;
	bPassivePoliceCleanupActive = true;
	bHasPassivePoliceCleanupMoveTarget = false;
	PassivePoliceCleanupMoveTarget = FVector::ZeroVector;
	PassivePoliceCleanupStartTime = World ? World->GetTimeSeconds() : 0.0f;
	PassivePoliceCleanupNextMoveTime = PassivePoliceCleanupStartTime;
	PassivePoliceCleanupNextVisibleLogTime = -1000.0f;
	CombatCharacter.EnterPassivePoliceCleanupPresentation(Reason);
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);

	LogPoliceInfantryLifecycle(
		EventName ? EventName : TEXT("PassiveCleanupBegin"),
		&CombatCharacter,
		FString::Printf(TEXT("reason=%s"), *Reason.ToString()));
}

void ACombatNPCController::UpdatePassivePoliceCleanup(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	if (!CombatCharacter.IsLawEnforcement() || CombatCharacter.IsDead())
	{
		ResetPassivePoliceCleanupState();
		return;
	}

	CombatCharacter.EnterPassivePoliceCleanupPresentation(TEXT("PassiveCleanupTick"));

	if (ShouldDespawnPassivePoliceCleanup(CombatCharacter, CurrentTimeSeconds))
	{
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupDespawn"),
			&CombatCharacter,
			FString::Printf(
				TEXT("age=%.2f"),
				CurrentTimeSeconds - PassivePoliceCleanupStartTime));
		ResetPassivePoliceCleanupState();
		CombatCharacter.DetachFromControllerPendingDestroy();
		CombatCharacter.Destroy();
		return;
	}

	const bool bVisible = IsPassivePoliceCleanupVisibleToLocalPlayer(CombatCharacter);
	if (bVisible && CurrentTimeSeconds >= PassivePoliceCleanupNextVisibleLogTime)
	{
		PassivePoliceCleanupNextVisibleLogTime =
			CurrentTimeSeconds + PassivePoliceCleanupVisibleLogIntervalSeconds;
		FVector Velocity2D = CombatCharacter.GetVelocity();
		Velocity2D.Z = 0.0f;
		FVector Acceleration2D = CombatCharacter.GetReplicatedAcceleration();
		Acceleration2D.Z = 0.0f;
		const FVector VelocityDirection = Velocity2D.GetSafeNormal();
		const float FacingDotVelocity = VelocityDirection.IsNearlyZero()
			? 0.0f
			: FVector::DotProduct(CombatCharacter.GetActorForwardVector().GetSafeNormal2D(), VelocityDirection);
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupVisibleDrift"),
			&CombatCharacter,
			FString::Printf(
				TEXT("age=%.2f speed=%.1f accel=%.1f facingDotVelocity=%.2f hasMoveTarget=%d moveTarget=%s"),
				CurrentTimeSeconds - PassivePoliceCleanupStartTime,
				Velocity2D.Size(),
				Acceleration2D.Size(),
				FacingDotVelocity,
				bHasPassivePoliceCleanupMoveTarget ? 1 : 0,
				*PassivePoliceCleanupMoveTarget.ToCompactString()));
	}

	const bool bReachedMoveTarget =
		bHasPassivePoliceCleanupMoveTarget &&
		FVector::DistSquared2D(CombatCharacter.GetActorLocation(), PassivePoliceCleanupMoveTarget) <=
			FMath::Square(PassivePoliceCleanupMoveAcceptanceRadius);
	const bool bMovementIdle = GetMoveStatus() == EPathFollowingStatus::Idle;
	if (bReachedMoveTarget || bMovementIdle)
	{
		bHasPassivePoliceCleanupMoveTarget = false;
	}

	if (!bHasPassivePoliceCleanupMoveTarget && CurrentTimeSeconds >= PassivePoliceCleanupNextMoveTime)
	{
		TryRequestPassivePoliceCleanupDrift(CombatCharacter, CurrentTimeSeconds);
	}
	else if (bHasPassivePoliceCleanupMoveTarget)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
	}

	CombatCharacter.UpdatePassivePoliceCleanupLocomotion(
		PassivePoliceCleanupMoveTarget,
		bHasPassivePoliceCleanupMoveTarget,
		GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f);
}

bool ACombatNPCController::UpdateRoadblockGuard(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	AActor* GuardTarget = RoadblockGuardTargetActor.Get();
	if (!CombatCharacter.IsLawEnforcement() || CombatCharacter.IsDead())
	{
		LogRoadblockGuard(
			TEXT("RoadblockGuardStandDown"),
			&CombatCharacter,
			TEXT("reason=InvalidSelf"));
		StopCombatBehavior(TEXT("RoadblockGuardInvalidSelf"));
		return true;
	}

	if (!IsValid(GuardTarget) || !IsPlayerTargetAlive(GuardTarget))
	{
		LogRoadblockGuard(
			TEXT("RoadblockGuardStandDown"),
			&CombatCharacter,
			FString::Printf(TEXT("reason=InvalidTarget target=%s"), *GetNameSafe(GuardTarget)));
		BeginPassivePoliceCleanup(TEXT("RoadblockGuardInvalidTarget"));
		return true;
	}

	const UCrimeSubsystem* CrimeSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UCrimeSubsystem>() : nullptr;
	const int32 WantedLevel = CrimeSubsystem ? CrimeSubsystem->GetWantedLevel() : 0;
	if (WantedLevel <= 0)
	{
		LogRoadblockGuard(
			TEXT("RoadblockGuardStandDown"),
			&CombatCharacter,
			TEXT("reason=WantedCleared"));
		BeginPassivePoliceCleanup(TEXT("WantedClearStandDown"));
		return true;
	}

	const float ContactDistance = 2800.0f;
	const float LeashRadius = FMath::Max(200.0f, RoadblockGuardLeashRadius);
	const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), GuardTarget->GetActorLocation());
	const float TargetDistanceToAnchor = FVector::Dist2D(GuardTarget->GetActorLocation(), RoadblockGuardAnchorLocation);
	const float GuardDistanceToAnchor = FVector::Dist2D(CombatCharacter.GetActorLocation(), RoadblockGuardAnchorLocation);
	const bool bHasLineOfSight = HasCombatLineOfSightToTarget(CombatCharacter, *GuardTarget);
	const bool bTargetInsideLeash = TargetDistanceToAnchor <= LeashRadius + ContactDistance;
	const bool bCanActivateCombat = bHasLineOfSight && DistanceToTarget <= ContactDistance && bTargetInsideLeash;

	if (bCanActivateCombat)
	{
		LogRoadblockGuard(
			TEXT("RoadblockGuardContact"),
			&CombatCharacter,
			FString::Printf(
				TEXT("target=%s distance=%.0f targetAnchor=%.0f guardAnchor=%.0f wanted=%d"),
				*GetNameSafe(GuardTarget),
				DistanceToTarget,
				TargetDistanceToAnchor,
				GuardDistanceToAnchor,
				WantedLevel));
		ResetRoadblockGuardState();
		AuthorizeCombatFire(GuardTarget, GuardTarget->GetActorLocation(), TEXT("RoadblockGuardContact"));
		bReturnToPassivePoliceCleanupOnWantedClear = true;
		return false;
	}

	CombatCharacter.EnterPassivePoliceCleanupPresentation(TEXT("RoadblockGuardTick"));
	CombatCharacter.EquipCombatWeapon();
	CombatCharacter.SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Ready);

	const float DistanceToGuardLocation = FVector::Dist2D(CombatCharacter.GetActorLocation(), RoadblockGuardLocation);
	const float MoveRetryInterval = 1.0f;
	const bool bReachedGuardLocation =
		bHasRoadblockGuardMoveTarget &&
		DistanceToGuardLocation <= 140.0f;
	if (bReachedGuardLocation || GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		bHasRoadblockGuardMoveTarget = false;
	}

	if (!bHasRoadblockGuardMoveTarget && CurrentTimeSeconds >= RoadblockGuardNextMoveTime)
	{
		if (DistanceToGuardLocation <= 140.0f)
		{
			RoadblockGuardNextMoveTime = CurrentTimeSeconds + MoveRetryInterval;
		}
		else
		{
			const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
				RoadblockGuardLocation,
				140.0f,
				true,
				true,
				true,
				false,
				nullptr,
				false);
			bHasRoadblockGuardMoveTarget = MoveRequestResult != EPathFollowingRequestResult::Failed;
			RoadblockGuardNextMoveTime = CurrentTimeSeconds + MoveRetryInterval;
			LogRoadblockGuard(
				bHasRoadblockGuardMoveTarget ? TEXT("RoadblockGuardMove") : TEXT("RoadblockGuardMoveRejected"),
				&CombatCharacter,
				FString::Printf(
					TEXT("result=%s guardLocation=%s guardDistance=%.0f distance=%.0f targetAnchor=%.0f los=%d"),
					*UEnum::GetValueAsString(MoveRequestResult),
					*RoadblockGuardLocation.ToCompactString(),
					DistanceToGuardLocation,
					DistanceToTarget,
					TargetDistanceToAnchor,
					bHasLineOfSight ? 1 : 0));
		}
	}

	if (bHasLineOfSight && bTargetInsideLeash)
	{
		SetFocalPoint(GuardTarget->GetActorLocation(), EAIFocusPriority::Gameplay);
	}
	else if (bHasRoadblockGuardMoveTarget)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
	}
	else
	{
		SetFocalPoint(RoadblockGuardAnchorLocation + CombatCharacter.GetActorForwardVector() * 450.0f, EAIFocusPriority::Gameplay);
	}

	CombatCharacter.UpdatePassivePoliceCleanupLocomotion(
		RoadblockGuardLocation,
		bHasRoadblockGuardMoveTarget,
		GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f);

	if (CurrentTimeSeconds >= RoadblockGuardNextLogTime)
	{
		RoadblockGuardNextLogTime = CurrentTimeSeconds + 2.0f;
		LogRoadblockGuard(
			TEXT("RoadblockGuardHold"),
			&CombatCharacter,
			FString::Printf(
				TEXT("target=%s distance=%.0f targetAnchor=%.0f guardAnchor=%.0f los=%d wanted=%d hasMove=%d"),
				*GetNameSafe(GuardTarget),
				DistanceToTarget,
				TargetDistanceToAnchor,
				GuardDistanceToAnchor,
				bHasLineOfSight ? 1 : 0,
				WantedLevel,
				bHasRoadblockGuardMoveTarget ? 1 : 0));
	}

	return true;
}

void ACombatNPCController::ResetRoadblockGuardState()
{
	bRoadblockGuardActive = false;
	bHasRoadblockGuardMoveTarget = false;
	RoadblockGuardTargetActor = nullptr;
	RoadblockGuardSourceVehicle = nullptr;
	RoadblockGuardAnchorLocation = FVector::ZeroVector;
	RoadblockGuardLocation = FVector::ZeroVector;
	RoadblockGuardLeashRadius = 0.0f;
	RoadblockGuardNextMoveTime = 0.0f;
	RoadblockGuardNextLogTime = -1000.0f;
}

void ACombatNPCController::LogRoadblockGuard(
	const TCHAR* Event,
	const ACombatNPCCharacter* CombatCharacter,
	const FString& Detail) const
{
	const FString RelativePath(TEXT("AI/WantedPolice_FinalPass/04_RoadblockIntercept.log"));
	const FString RoadblockLogPath = FPaths::Combine(FPaths::ProjectSavedDir(), RelativePath);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(RoadblockLogPath), true);

	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	FString SanitizedDetail = Detail;
	SanitizedDetail.ReplaceInline(TEXT("\t"), TEXT(" "));
	SanitizedDetail.ReplaceInline(TEXT("\r"), TEXT(" "));
	SanitizedDetail.ReplaceInline(TEXT("\n"), TEXT(" "));
	const UCrimeSubsystem* CrimeSubsystem = World ? World->GetSubsystem<UCrimeSubsystem>() : nullptr;
	const int32 WantedLevel = CrimeSubsystem ? CrimeSubsystem->GetWantedLevel() : 0;
	const AActor* SourceVehicle = RoadblockGuardSourceVehicle.Get();
	const FString VehicleLocation = SourceVehicle
		? SourceVehicle->GetActorLocation().ToCompactString()
		: FString(TEXT("None"));
	const FString Line = FString::Printf(
		TEXT("%.2f\t%s\t%s\t%d\tNone\tRoadblockGuard\t0\t0\t%s\t%s\tNone\t0\t%s"),
		CurrentTimeSeconds,
		Event ? Event : TEXT("RoadblockGuard"),
		*GetNameSafe(CombatCharacter),
		WantedLevel,
		*RoadblockGuardAnchorLocation.ToCompactString(),
		*VehicleLocation,
		*FString::Printf(
			TEXT("guardTarget=%s sourceVehicle=%s %s"),
			*GetNameSafe(RoadblockGuardTargetActor.Get()),
			*GetNameSafe(SourceVehicle),
			*SanitizedDetail));
	FFileHelper::SaveStringToFile(
		Line + LINE_TERMINATOR,
		*RoadblockLogPath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

bool ACombatNPCController::TryReactivatePassivePoliceCleanup(
	ACombatNPCCharacter& CombatCharacter,
	const int32 NewWantedLevel,
	const int32 PreviousWantedLevel)
{
	if (!bPassivePoliceCleanupActive || !CombatCharacter.IsLawEnforcement() || CombatCharacter.IsDead())
	{
		return false;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(PlayerPawn) || !IsPlayerTargetAlive(PlayerPawn))
	{
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupReactivationRejected"),
			&CombatCharacter,
			FString::Printf(
				TEXT("reason=InvalidOrDeadPlayer previousWanted=%d newWanted=%d"),
				PreviousWantedLevel,
				NewWantedLevel));
		return false;
	}

	const bool bAuthorized = AuthorizeCombatFire(
		PlayerPawn,
		PlayerPawn->GetActorLocation(),
		TEXT("PassiveCleanupWantedReactivated"));
	if (!bAuthorized)
	{
		LogPoliceInfantryLifecycle(
			TEXT("PassiveCleanupReactivationRejected"),
			&CombatCharacter,
			FString::Printf(
				TEXT("reason=AuthorizationRejected target=%s previousWanted=%d newWanted=%d"),
				*GetNameSafe(PlayerPawn),
				PreviousWantedLevel,
				NewWantedLevel));
		return false;
	}

	bReturnToPassivePoliceCleanupOnWantedClear = true;
	LogPoliceInfantryLifecycle(
		TEXT("PassiveCleanupReactivationAccepted"),
		&CombatCharacter,
		FString::Printf(
			TEXT("target=%s previousWanted=%d newWanted=%d"),
			*GetNameSafe(PlayerPawn),
			PreviousWantedLevel,
			NewWantedLevel));
	return true;
}

bool ACombatNPCController::TryFallbackToPassivePoliceCleanupAfterMassReturnFailure(
	ACombatNPCCharacter& CombatCharacter,
	const TCHAR* FailureReason)
{
	if (!bMassReturnFallbackToPassivePoliceCleanup || !CombatCharacter.IsLawEnforcement() || CombatCharacter.IsDead())
	{
		return false;
	}

	const FName FallbackReason = MassReturnFallbackPassiveCleanupReason.IsNone()
		? FName(TEXT("MassReturnFailed"))
		: MassReturnFallbackPassiveCleanupReason;
	LogPoliceInfantryLifecycle(
		TEXT("PassiveCleanupMassReturnFallback"),
		&CombatCharacter,
		FString::Printf(
			TEXT("failure=%s fallbackReason=%s"),
			FailureReason ? FailureReason : TEXT("Unknown"),
			*FallbackReason.ToString()));

	ResetReturnToMassState();
	StartPassivePoliceCleanupState(CombatCharacter, FallbackReason, TEXT("PassiveCleanupBegin"));
	return true;
}

bool ACombatNPCController::TryRequestPassivePoliceCleanupDrift(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavigationSystem = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavigationSystem)
	{
		PassivePoliceCleanupNextMoveTime = CurrentTimeSeconds + 1.0f;
		LogPoliceInfantryLifecycle(TEXT("PassiveCleanupMoveRejected"), &CombatCharacter, TEXT("reason=NoNavigationSystem"));
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	FNavLocation CandidateLocation;
	bool bFoundMoveTarget = false;
	for (int32 AttemptIndex = 0; AttemptIndex < 8; ++AttemptIndex)
	{
		const float SearchRadius = FMath::FRandRange(PassivePoliceCleanupMoveRadiusMin, PassivePoliceCleanupMoveRadiusMax);
		if (!NavigationSystem->GetRandomReachablePointInRadius(CurrentLocation, SearchRadius, CandidateLocation))
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, CandidateLocation.Location) <
			FMath::Square(PassivePoliceCleanupMoveAcceptanceRadius))
		{
			continue;
		}

		bFoundMoveTarget = true;
		break;
	}

	if (!bFoundMoveTarget)
	{
		PassivePoliceCleanupNextMoveTime = CurrentTimeSeconds + 1.0f;
		LogPoliceInfantryLifecycle(TEXT("PassiveCleanupMoveRejected"), &CombatCharacter, TEXT("reason=NoReachableDriftPoint"));
		return false;
	}

	PassivePoliceCleanupMoveTarget = CandidateLocation.Location;
	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		PassivePoliceCleanupMoveTarget,
		PassivePoliceCleanupMoveAcceptanceRadius,
		true,
		true,
		true,
		false,
		nullptr,
		false);
	bHasPassivePoliceCleanupMoveTarget = MoveRequestResult != EPathFollowingRequestResult::Failed;
	PassivePoliceCleanupNextMoveTime =
		CurrentTimeSeconds + FMath::FRandRange(PassivePoliceCleanupMoveIntervalMin, PassivePoliceCleanupMoveIntervalMax);

	if (bHasPassivePoliceCleanupMoveTarget)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
	}

	LogPoliceInfantryLifecycle(
		bHasPassivePoliceCleanupMoveTarget ? TEXT("PassiveCleanupMove") : TEXT("PassiveCleanupMoveRejected"),
		&CombatCharacter,
		FString::Printf(
			TEXT("result=%s canStrafe=0 moveTarget=%s"),
			*UEnum::GetValueAsString(MoveRequestResult),
			*PassivePoliceCleanupMoveTarget.ToCompactString()));
	return bHasPassivePoliceCleanupMoveTarget;
}

bool ACombatNPCController::IsPassivePoliceCleanupVisibleToLocalPlayer(
	const ACombatNPCCharacter& CombatCharacter) const
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	const APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	if (!CameraManager)
	{
		return true;
	}

	const FVector CameraLocation = CameraManager->GetCameraLocation();
	const FVector ActorLocation = CombatCharacter.GetActorLocation();
	const FVector CameraToActor = ActorLocation - CameraLocation;
	if (CameraToActor.IsNearlyZero())
	{
		return true;
	}

	const float HalfFovDegrees =
		CameraManager->GetFOVAngle() * 0.5f + PassivePoliceCleanupViewConePaddingDegrees;
	const float MinViewDot = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(HalfFovDegrees, 0.0f, 179.0f)));
	if (FVector::DotProduct(CameraManager->GetCameraRotation().Vector(), CameraToActor.GetSafeNormal()) < MinViewDot)
	{
		return false;
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	CombatCharacter.GetComponents(PrimitiveComponents);
	for (const UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (PrimitiveComponent && PrimitiveComponent->WasRecentlyRendered(PassivePoliceCleanupRecentRenderTolerance))
		{
			return true;
		}
	}

	return false;
}

bool ACombatNPCController::ShouldDespawnPassivePoliceCleanup(
	const ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds) const
{
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!PlayerPawn)
	{
		return CurrentTimeSeconds - PassivePoliceCleanupStartTime >= 3.0f &&
			!IsPassivePoliceCleanupVisibleToLocalPlayer(CombatCharacter);
	}

	const bool bFarEnough =
		FVector::DistSquared2D(CombatCharacter.GetActorLocation(), PlayerPawn->GetActorLocation()) >=
		FMath::Square(PassivePoliceCleanupDespawnDistance);
	const bool bLifetimeExpired =
		CurrentTimeSeconds - PassivePoliceCleanupStartTime >= PassivePoliceCleanupMaxLifetimeSeconds;
	return (bFarEnough || bLifetimeExpired) && !IsPassivePoliceCleanupVisibleToLocalPlayer(CombatCharacter);
}

void ACombatNPCController::ResetPassivePoliceCleanupState()
{
	bPassivePoliceCleanupActive = false;
	bHasPassivePoliceCleanupMoveTarget = false;
	PassivePoliceCleanupMoveTarget = FVector::ZeroVector;
	PassivePoliceCleanupStartTime = -1000.0f;
	PassivePoliceCleanupNextMoveTime = 0.0f;
	PassivePoliceCleanupNextVisibleLogTime = -1000.0f;
}

void ACombatNPCController::LogPoliceInfantryLifecycle(
	const TCHAR* Event,
	const ACombatNPCCharacter* CombatCharacter,
	const FString& Detail) const
{
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const float DistanceToPlayer = IsValid(CombatCharacter) && IsValid(PlayerPawn)
		? FVector::Dist2D(CombatCharacter->GetActorLocation(), PlayerPawn->GetActorLocation())
		: -1.0f;
	const bool bVisible = IsValid(CombatCharacter) && IsPassivePoliceCleanupVisibleToLocalPlayer(*CombatCharacter);
	AppendPoliceInfantryLifecycleStage5LogLine(FString::Printf(
		TEXT("%.2f\t%s\t%s\t%s\t%.2f\t%d\t%d\t%d\t%s\t%s\t%s"),
		CurrentTimeSeconds,
		Event,
		*SanitizePoliceInfantryLifecycleField(GetNameSafe(CombatCharacter)),
		*SanitizePoliceInfantryLifecycleField(GetNameSafe(CurrentTargetActor.Get())),
		DistanceToPlayer,
		bVisible ? 1 : 0,
		MassReturnState != ECombatNPCMassReturnState::Inactive ? 1 : 0,
		bPassivePoliceCleanupActive ? 1 : 0,
		*SanitizePoliceInfantryLifecycleField(UEnum::GetValueAsString(GetMoveStatus())),
		*SanitizePoliceInfantryLifecycleField(PassivePoliceCleanupMoveTarget.ToCompactString()),
		*SanitizePoliceInfantryLifecycleField(Detail)));
}

void ACombatNPCController::CompleteWarningStandDown(const FName Reason)
{
	if (!bWarningAimOnly)
	{
		return;
	}

	ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	const bool bShouldReturnToMass = bReturnToMassOnWarningStandDown;

	LogInvestigationDebug(FString::Printf(
		TEXT("WeaponDrawnWarningStandDown reason=%s target=%s returnToMass=%d"),
		*Reason.ToString(),
		CurrentTargetActor.IsValid() ? *CurrentTargetActor->GetName() : TEXT("None"),
		bShouldReturnToMass ? 1 : 0));

	bPoliceCombatExplicitlyActivated = false;
	bFireAuthorized = !IsValid(CombatCharacter) || !CombatCharacter->IsLawEnforcement();
	bWarningAimOnly = false;
	bReturnToMassOnWarningStandDown = false;
	WarningStandDownEndTime = -1000.0f;
	StopMovement();
	ClearFocus(EAIFocusPriority::Gameplay);

	if (IsValid(CombatCharacter))
	{
		CombatCharacter->StopCombatFire();
		CombatCharacter->SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hidden);
		if (bShouldReturnToMass && CombatCharacter->ReturnToMassAfterWarningStandDown())
		{
			return;
		}
	}

	StopCombatBehavior(Reason.ToString());
}

void ACombatNPCController::UpdateTargetSelection(
	ACombatNPCCharacter& CombatCharacter,
	AActor* DesiredTarget,
	const float CurrentTimeSeconds)
{
	if (!IsValid(DesiredTarget) || DesiredTarget == &CombatCharacter)
	{
		if (bWarningAimOnly)
		{
			CompleteWarningStandDown(TEXT("InvalidWarningTarget"));
			return;
		}

		if (CurrentTargetActor.IsValid())
		{
			StopCombatBehavior(TEXT("InvalidTarget"));
		}

		return;
	}

	if (const AMyGASPCharacter* TargetCharacter = Cast<AMyGASPCharacter>(DesiredTarget))
	{
		if (TargetCharacter->IsDead())
		{
			if (bWarningAimOnly)
			{
				CompleteWarningStandDown(TEXT("WarningTargetDead"));
				return;
			}

			if (CurrentTargetActor.IsValid())
			{
				if (CombatCharacter.IsLawEnforcement())
				{
					StandDownPoliceCombat(TEXT("PlayerDeathStandDown"));
				}
				else
				{
					StopCombatBehavior(TEXT("TargetDead"));
				}
			}

			return;
		}
	}

	if (!IsPoliceCombatTargetAllowed(CombatCharacter, DesiredTarget, TEXT("TargetSelection"), false))
	{
		if (CombatCharacter.IsLawEnforcement() &&
			(CurrentTargetActor.IsValid() || bFireAuthorized || bWarningAimOnly || bPoliceCombatExplicitlyActivated))
		{
			StandDownPoliceCombat(TEXT("PoliceCombatGateLost"));
		}
		return;
	}

	const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), DesiredTarget->GetActorLocation());
	const bool bHasActiveSharedTargetMemory =
		bUseSharedTargetMemory &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		bHasSeenCurrentTarget &&
		bHasLastKnownTargetLocation &&
		CurrentTimeSeconds <= InvestigationEndTime;
	const bool bHasActiveTargetTrailMemory =
		bUseTargetTrailHunt &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		bHasSeenCurrentTarget &&
		bHasLastKnownTargetLocation &&
		CurrentTimeSeconds <= InvestigationEndTime &&
		TargetTrailHuntMaxAgeSeconds > 0.0f &&
		HasFreshTargetTrail(*DesiredTarget);
	float EffectiveLoseTargetDistance = LoseTargetDistance;
	if (bHasActiveSharedTargetMemory)
	{
		EffectiveLoseTargetDistance = FMath::Max(EffectiveLoseTargetDistance, SharedTargetMemoryPursuitDistance);
	}
	if (bHasActiveTargetTrailMemory)
	{
		EffectiveLoseTargetDistance = FMath::Max(EffectiveLoseTargetDistance, TargetTrailHuntPursuitDistance);
	}
	if (DistanceToTarget > EffectiveLoseTargetDistance)
	{
		if (bWarningAimOnly)
		{
			CompleteWarningStandDown(TEXT("WarningTargetOutOfRange"));
			return;
		}

		if (CurrentTargetActor.IsValid())
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("TargetOutOfRange target=%s distance=%.2f loseDistance=%.2f effectiveLoseDistance=%.2f sharedMemory=%d trailMemory=%d investigationRemaining=%.2f"),
				*DesiredTarget->GetName(),
				DistanceToTarget,
				LoseTargetDistance,
				EffectiveLoseTargetDistance,
				bHasActiveSharedTargetMemory ? 1 : 0,
				bHasActiveTargetTrailMemory ? 1 : 0,
				FMath::Max(0.0f, InvestigationEndTime - CurrentTimeSeconds)));
			LogTrailHuntTrace(FString::Printf(
				TEXT("TrailTargetSelectionOutOfRange distance=%.2f loseDistance=%.2f effectiveLoseDistance=%.2f sharedMemory=%d trailMemory=%d pursuitDistance=%.2f %s"),
				DistanceToTarget,
				LoseTargetDistance,
				EffectiveLoseTargetDistance,
				bHasActiveSharedTargetMemory ? 1 : 0,
				bHasActiveTargetTrailMemory ? 1 : 0,
				TargetTrailHuntPursuitDistance,
				*BuildTrailDebugSummary(*DesiredTarget)));
			StopCombatBehavior(TEXT("OutOfRange"));
		}

		return;
	}

	if (CurrentTargetActor.Get() != DesiredTarget)
	{
		if (!HasCombatLineOfSightToTarget(CombatCharacter, *DesiredTarget))
		{
			return;
		}

		CurrentTargetActor = DesiredTarget;
		LastKnownTargetLocation = DesiredTarget->GetActorLocation();
		AttackWindowStartTime = CurrentTimeSeconds;
		NextAttackAllowedTime = CurrentTimeSeconds;
		AutomaticBurstEndTime = -1000.0f;
		InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);
		bAutomaticBurstActive = false;
		bAttackWindowActive = false;
		bHasLastKnownTargetLocation = true;
		bHasSeenCurrentTarget = true;
		bWasInvestigatingLastTick = false;
		ResetInvestigationLoopState();
		ResetLightCoverState();
		ResetTacticalMoveState();
		ResetThreatMemoryPressure();
		SuppressionSupportEndTime = -1000.0f;
		NextFriendlyFireAdjustmentAttemptTime = CurrentTimeSeconds + AimDelaySeconds;
		LastFriendlyFireBlockLogTime = -1000.0f;
		NextLightCoverAttemptTime = CurrentTimeSeconds + AimDelaySeconds + FMath::FRandRange(0.35f, 0.9f);
		NextDamageLightCoverAttemptTime = 0.0f;
		NextTacticalMoveAttemptTime = CurrentTimeSeconds + AimDelaySeconds + FMath::FRandRange(0.8f, 1.4f);
		NextProximityRetreatAttemptTime = 0.0f;
		ForcedLightCoverEndTime = -1000.0f;
		bForcedLightCoverActive = false;

		LogInvestigationDebug(FString::Printf(
			TEXT("TargetAcquired target=%s location=%s investigationUntil=%.2f"),
			*DesiredTarget->GetName(),
			*LastKnownTargetLocation.ToCompactString(),
			InvestigationEndTime));
	}

	CombatCharacter.SetCombatTarget(DesiredTarget);
}

void ACombatNPCController::UpdateCombatBehavior(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	AActor* TargetActor = CurrentTargetActor.Get();
	if (!IsValid(TargetActor))
	{
		return;
	}

	if (!IsPoliceCombatTargetAllowed(CombatCharacter, TargetActor, TEXT("CombatTick"), false))
	{
		if (CombatCharacter.IsLawEnforcement())
		{
			StandDownPoliceCombat(TEXT("PoliceCombatGateLost"));
		}
		return;
	}

	const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), TargetActor->GetActorLocation());
	const bool bWithinAttackRange = DistanceToTarget <= AttackRange;
	const bool bHasLineOfSight = HasCombatLineOfSightToTarget(CombatCharacter, *TargetActor);
	const bool bCanInvestigateLostTarget =
		bInvestigateLostTarget &&
		bHasSeenCurrentTarget &&
		bHasLastKnownTargetLocation &&
		CurrentTimeSeconds <= InvestigationEndTime;
	if (CombatCharacter.IsLawEnforcement() &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		(bHasLineOfSight || bCanInvestigateLostTarget))
	{
		ReportPoliceCombatEngagement(
			CombatCharacter,
			TargetActor,
			CombatCharacter.GetActorLocation(),
			bHasLineOfSight ? FName(TEXT("PoliceCombatLineOfSight")) : FName(TEXT("PoliceCombatSearch")));
	}

	if (bHasLineOfSight)
	{
		const bool bHadLostTargetMoveOnSightRecovery =
			bHasTrailHuntMoveTarget ||
			bHasInvestigationMoveTarget ||
			bIsWaitingAtInvestigationPoint;
		const FVector RecoveredTrailMoveTarget = CurrentTrailHuntMoveTarget;
		const FVector RecoveredInvestigationMoveTarget = CurrentInvestigationMoveTarget;

		if (bThreatMemoryPressureActive)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("ThreatMemoryPressureEnd reason=LineOfSightRecovered target=%s currentTime=%.2f"),
				*TargetActor->GetName(),
				CurrentTimeSeconds));
			ResetThreatMemoryPressure();
		}
		LastKnownTargetLocation = CombatCharacter.GetCombatAimLocation();
		InvestigationEndTime = CurrentTimeSeconds + FMath::Max(0.0f, InvestigationDurationSeconds);
		bHasLastKnownTargetLocation = true;
		bHasSeenCurrentTarget = true;
		bWasInvestigatingLastTick = false;
		ResetInvestigationLoopState();
		if (bHadLostTargetMoveOnSightRecovery)
		{
			StopMovement();
			NextMoveRequestTime = CurrentTimeSeconds;
			NextTrailHuntRequestTime = CurrentTimeSeconds;
			LogTrailHuntTrace(FString::Printf(
				TEXT("TrailMoveCancelled reason=LineOfSightRecovered trailMove=%s investigationMove=%s distance=%.1f attackRange=%.1f"),
				*RecoveredTrailMoveTarget.ToCompactString(),
				*RecoveredInvestigationMoveTarget.ToCompactString(),
				DistanceToTarget,
				AttackRange));
		}
		SetFocus(TargetActor, EAIFocusPriority::Gameplay);
		if (bFireAuthorized && !bWarningAimOnly)
		{
			BroadcastSharedTargetMemory(CombatCharacter, *TargetActor, CurrentTimeSeconds);
		}
	}

	if (!bHasLineOfSight)
	{
		if (bAttackWindowActive || bAutomaticBurstActive)
		{
			LogTrailHuntTrace(TEXT("TrailFireStopped reason=LostLineOfSight"));
		}
		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;

		LogTrailHuntStateSnapshot(
			CombatCharacter,
			*TargetActor,
			CurrentTimeSeconds,
			bHasLineOfSight,
			bCanInvestigateLostTarget,
			TEXT("LostLOSPreDecision"));
	}

	if (bWarningAimOnly)
	{
		if (CurrentTimeSeconds >= WarningStandDownEndTime)
		{
			CompleteWarningStandDown(TEXT("WarningStandDownExpired"));
			return;
		}

		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
		bForcedLightCoverActive = false;
		ForcedLightCoverEndTime = -1000.0f;
		ResetLightCoverState();
		ResetTacticalMoveState();
		StopMovement();
		if (bHasLineOfSight)
		{
			SetFocus(TargetActor, EAIFocusPriority::Gameplay);
		}
		else if (bHasLastKnownTargetLocation)
		{
			SetFocalPoint(LastKnownTargetLocation, EAIFocusPriority::Gameplay);
		}
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailBlocked reason=WarningAimOnly standDownRemaining=%.2f los=%d"),
			FMath::Max(0.0f, WarningStandDownEndTime - CurrentTimeSeconds),
			bHasLineOfSight ? 1 : 0));
		return;
	}

	const bool bShouldAttack = bFireAuthorized && bWithinAttackRange && bHasLineOfSight;
	const bool bShouldChaseVisibleTarget =
		bChaseVisibleTargetOutsideAttackRange &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		bHasLineOfSight &&
		!bWithinAttackRange;
	if (bShouldAttack && UpdatePoliceSurrenderPromptHold(
		CombatCharacter,
		*TargetActor,
		bHasLineOfSight,
		bWithinAttackRange,
		CurrentTimeSeconds))
	{
		return;
	}

	if (bShouldChaseVisibleTarget)
	{
		const bool bInterruptedCover = LightCoverState != ECombatNPCLightCoverState::Inactive;
		const bool bInterruptedTacticalMove = TacticalMoveState != ECombatNPCTacticalMoveState::None;
		if (bInterruptedCover)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("VisibleOutOfRangeChaseInterrupt reason=LightCover state=%s distance=%.2f attackRange=%.2f"),
				*UEnum::GetValueAsString(LightCoverState),
				DistanceToTarget,
				AttackRange));
			ResetLightCoverState();
			bForcedLightCoverActive = false;
			ForcedLightCoverEndTime = -1000.0f;
			NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
		}
		if (bInterruptedTacticalMove)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("VisibleOutOfRangeChaseInterrupt reason=TacticalMove state=%s distance=%.2f attackRange=%.2f"),
				*UEnum::GetValueAsString(TacticalMoveState),
				DistanceToTarget,
				AttackRange));
			ResetTacticalMoveState();
		}
		if (bInterruptedCover || bInterruptedTacticalMove)
		{
			StopMovement();
			NextMoveRequestTime = CurrentTimeSeconds;
		}

		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
		SetFocus(TargetActor, EAIFocusPriority::Gameplay);

		if (CurrentTimeSeconds >= NextMoveRequestTime || GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			const float VisibleChaseAcceptanceRadius = FMath::Min(
				ChaseAcceptanceRadius,
				FMath::Max(100.0f, AttackRange * 0.75f));
			const EPathFollowingRequestResult::Type MoveRequestResult = MoveToActor(
				TargetActor,
				VisibleChaseAcceptanceRadius,
				true,
				true,
				true,
				nullptr,
				true);

			LogInvestigationDebug(FString::Printf(
				TEXT("VisibleOutOfRangeChase result=%s target=%s distance=%.2f attackRange=%.2f acceptance=%.2f interruptedCover=%d interruptedTactical=%d"),
				*UEnum::GetValueAsString(MoveRequestResult),
				*TargetActor->GetName(),
				DistanceToTarget,
				AttackRange,
				VisibleChaseAcceptanceRadius,
				bInterruptedCover ? 1 : 0,
				bInterruptedTacticalMove ? 1 : 0));

			NextMoveRequestTime = CurrentTimeSeconds + (
				MoveRequestResult == EPathFollowingRequestResult::Failed
					? 0.2f
					: MoveRequestIntervalSeconds);
		}

		return;
	}
	const bool bNeedsEmergencyProximityRetreat =
		bUseProximityRetreat &&
		bHasLineOfSight &&
		DistanceToTarget <= ProximityRetreatTriggerDistance;
	if (bNeedsEmergencyProximityRetreat && LightCoverState != ECombatNPCLightCoverState::Inactive)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("LightCoverPreemptedByProximityRetreat distance=%.2f trigger=%.2f state=%s"),
			DistanceToTarget,
			ProximityRetreatTriggerDistance,
			*UEnum::GetValueAsString(LightCoverState)));
		ResetLightCoverState();
		bForcedLightCoverActive = false;
		ForcedLightCoverEndTime = -1000.0f;
		NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
	}

	if (bNeedsEmergencyProximityRetreat &&
		UpdateTacticalMoveBehavior(CombatCharacter, *TargetActor, bWithinAttackRange, bHasLineOfSight, DistanceToTarget, CurrentTimeSeconds))
	{
		return;
	}

	if (!bNeedsEmergencyProximityRetreat &&
		UpdateLightCoverBehavior(CombatCharacter, *TargetActor, bWithinAttackRange, bHasLineOfSight, CurrentTimeSeconds))
	{
		return;
	}

	const bool bSuppressionSupportActive = UpdateSuppressionSupportState(
		CombatCharacter,
		*TargetActor,
		bShouldAttack && !bNeedsEmergencyProximityRetreat,
		CurrentTimeSeconds);

	if (!bNeedsEmergencyProximityRetreat && bSuppressionSupportActive)
	{
		ResetExposedCombatCoverState();
		StopMovement();
		SetFocus(TargetActor, EAIFocusPriority::Gameplay);
		UpdateAttackFireBehavior(CombatCharacter, CurrentTimeSeconds);
		return;
	}

	if (!bNeedsEmergencyProximityRetreat &&
		bHasLineOfSight &&
		UpdateTacticalMoveBehavior(CombatCharacter, *TargetActor, bWithinAttackRange, bHasLineOfSight, DistanceToTarget, CurrentTimeSeconds))
	{
		return;
	}

	if (bShouldAttack)
	{
		StopMovement();
		UpdateAttackFireBehavior(CombatCharacter, CurrentTimeSeconds);
		return;
	}

	const bool bCanTryTargetTrailHunt =
		!bHasLineOfSight &&
		bCanInvestigateLostTarget;
	if (bCanTryTargetTrailHunt &&
		UpdateTrailHuntBehavior(CombatCharacter, *TargetActor, CurrentTimeSeconds))
	{
		return;
	}

	if (bCanTryTargetTrailHunt)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntReturnedFalse fallback=InvestigationOrStop canInvestigate=%d investigationRemaining=%.2f nextTrailRequestIn=%.2f %s"),
			bCanInvestigateLostTarget ? 1 : 0,
			FMath::Max(0.0f, InvestigationEndTime - CurrentTimeSeconds),
			FMath::Max(0.0f, NextTrailHuntRequestTime - CurrentTimeSeconds),
			*BuildTrailDebugSummary(*TargetActor)));
	}

	if (!bHasLineOfSight &&
		bCanInvestigateLostTarget &&
		UpdateThreatMemoryPressure(CombatCharacter, *TargetActor, bHasLineOfSight, DistanceToTarget, CurrentTimeSeconds))
	{
		return;
	}

	CombatCharacter.StopCombatFire();
	bAutomaticBurstActive = false;
	bAttackWindowActive = false;
	AutomaticBurstEndTime = -1000.0f;

	if (!bHasLineOfSight && bCanInvestigateLostTarget)
	{
		if (!bWasInvestigatingLastTick)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("InvestigationBegin target=%s lastKnown=%s durationRemaining=%.2f"),
				*TargetActor->GetName(),
				*LastKnownTargetLocation.ToCompactString(),
				FMath::Max(0.0f, InvestigationEndTime - CurrentTimeSeconds)));
			bWasInvestigatingLastTick = true;
		}

		SetFocalPoint(LastKnownTargetLocation, EAIFocusPriority::Gameplay);

		const bool bReachedInvestigationMoveTarget =
			bHasInvestigationMoveTarget &&
			FVector::Dist2D(CombatCharacter.GetActorLocation(), CurrentInvestigationMoveTarget) <= InvestigationAcceptanceRadius;
		if (bHasInvestigationMoveTarget && (bReachedInvestigationMoveTarget || GetMoveStatus() == EPathFollowingStatus::Idle))
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("InvestigationPointArrived reached=%d moveStatus=%s actorLocation=%s moveTarget=%s"),
				bReachedInvestigationMoveTarget ? 1 : 0,
				*UEnum::GetValueAsString(GetMoveStatus()),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*CurrentInvestigationMoveTarget.ToCompactString()));

			ResetInvestigationLoopState();
			const float RemainingInvestigationTime = FMath::Max(0.0f, InvestigationEndTime - CurrentTimeSeconds);
			const float WaitMinSeconds = FMath::Max(0.0f, bUseControlledSearchSweep ? SearchSweepWaitMinSeconds : InvestigationWaitMinSeconds);
			const float WaitMaxSeconds = FMath::Max(WaitMinSeconds, bUseControlledSearchSweep ? SearchSweepWaitMaxSeconds : InvestigationWaitMaxSeconds);
			const float InvestigationRetrySlackSeconds = MoveRequestIntervalSeconds + 0.35f;
			const float WaitBudgetSeconds = FMath::Max(0.0f, RemainingInvestigationTime - InvestigationRetrySlackSeconds);

			if (WaitBudgetSeconds > 0.0f)
			{
				const float ClampedWaitMaxSeconds = FMath::Min(WaitMaxSeconds, WaitBudgetSeconds);
				const float WaitDurationSeconds =
					ClampedWaitMaxSeconds > WaitMinSeconds
						? FMath::FRandRange(WaitMinSeconds, ClampedWaitMaxSeconds)
						: ClampedWaitMaxSeconds;

				bIsWaitingAtInvestigationPoint = true;
				InvestigationWaitEndTime = CurrentTimeSeconds + WaitDurationSeconds;
				CurrentInvestigationLookTarget = FVector::ZeroVector;
				NextInvestigationLookSweepTime = CurrentTimeSeconds;
				StopMovement();

				LogInvestigationDebug(FString::Printf(
					TEXT("InvestigationWaitBegin waitUntil=%.2f currentTime=%.2f remaining=%.2f waitBudget=%.2f"),
					InvestigationWaitEndTime,
					CurrentTimeSeconds,
					RemainingInvestigationTime,
					WaitBudgetSeconds));
			}
			else
			{
				bIsWaitingAtInvestigationPoint = false;
				InvestigationWaitEndTime = -1000.0f;
				NextMoveRequestTime = CurrentTimeSeconds;
				LogInvestigationDebug(FString::Printf(
					TEXT("InvestigationWaitSkipped currentTime=%.2f remaining=%.2f slack=%.2f"),
					CurrentTimeSeconds,
					RemainingInvestigationTime,
					InvestigationRetrySlackSeconds));
			}
		}

		if (bIsWaitingAtInvestigationPoint)
		{
			if (CurrentTimeSeconds < InvestigationWaitEndTime)
			{
				UpdateInvestigationLookSweep(CombatCharacter, CurrentTimeSeconds);
				return;
			}

			bIsWaitingAtInvestigationPoint = false;
			InvestigationWaitEndTime = -1000.0f;
			LogInvestigationDebug(FString::Printf(TEXT("InvestigationWaitEnd currentTime=%.2f"), CurrentTimeSeconds));
		}

		if (!bHasInvestigationMoveTarget && CurrentTimeSeconds >= NextMoveRequestTime)
		{
			if (TryBeginInvestigationMove(CombatCharacter, CurrentTimeSeconds))
			{
				NextMoveRequestTime = CurrentTimeSeconds + MoveRequestIntervalSeconds;
			}
			else
			{
				NextMoveRequestTime = CurrentTimeSeconds + 0.2f;
			}
		}

		return;
	}

	bWasInvestigatingLastTick = false;

	if (!bHasLineOfSight && bInvestigateLostTarget && bHasSeenCurrentTarget && bHasLastKnownTargetLocation && !bCanInvestigateLostTarget)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("InvestigationExpired target=%s currentTime=%.2f investigationEnd=%.2f"),
			*TargetActor->GetName(),
			CurrentTimeSeconds,
			InvestigationEndTime));
		StopCombatBehavior(TEXT("InvestigationExpired"));
		return;
	}

	if (!bHasLineOfSight && !bHasSeenCurrentTarget)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
		StopMovement();
		return;
	}

	SetFocus(TargetActor, EAIFocusPriority::Gameplay);

	if (CurrentTimeSeconds >= NextMoveRequestTime)
	{
		MoveToActor(TargetActor, ChaseAcceptanceRadius, true, true, true, nullptr, true);
		NextMoveRequestTime = CurrentTimeSeconds + MoveRequestIntervalSeconds;
	}
}

bool ACombatNPCController::UpdatePoliceSurrenderPromptHold(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const bool bHasLineOfSight,
	const bool bWithinAttackRange,
	const float CurrentTimeSeconds)
{
	if (!bEnablePoliceSurrenderPrompt ||
		!CombatCharacter.IsLawEnforcement() ||
		CombatCharacter.IsDead() ||
		!IsPlayerControlledCombatTarget(&TargetActor))
	{
		return false;
	}

	AMyGamePlayerController* PlayerController = Cast<AMyGamePlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!PlayerController)
	{
		return false;
	}

	if (PoliceSurrenderPromptTargetActor.Get() != &TargetActor)
	{
		ResetPoliceSurrenderPromptState();
		PoliceSurrenderPromptTargetActor = &TargetActor;
	}

	const double CurrentRealSeconds = FPlatformTime::Seconds();
	ECodexPoliceSurrenderChoice LastChoice = ECodexPoliceSurrenderChoice::Resist;
	bool bLastChoiceTimedOut = false;
	double LastResolvedRealSeconds = -1000000.0;
	const bool bHasControllerResolution = PlayerController->GetLastPoliceSurrenderChoiceResolution(
		LastChoice,
		bLastChoiceTimedOut,
		LastResolvedRealSeconds);
	const bool bResolutionBelongsToThisPrompt =
		bPoliceSurrenderPromptStartedForTarget &&
		LastResolvedRealSeconds >= PoliceSurrenderPromptStartedRealSeconds;
	const bool bHasRecentResolution =
		bHasControllerResolution &&
		(bResolutionBelongsToThisPrompt || PlayerController->IsPoliceSurrenderSequenceActive());

	if (bHasRecentResolution && LastChoice == ECodexPoliceSurrenderChoice::Surrender && !bLastChoiceTimedOut)
	{
		if (!bPoliceSurrenderAcceptedHoldStarted)
		{
			bPoliceSurrenderAcceptedHoldStarted = true;
			PoliceSurrenderPromptHoldUntilRealSeconds =
				CurrentRealSeconds + FMath::Max(0.0f, PoliceSurrenderAcceptedHoldRealSeconds);
		}

		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;

		const float ApproachAcceptanceRadius = FMath::Max(50.0f, PoliceSurrenderApproachAcceptanceRadius);
		const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), TargetActor.GetActorLocation());
		if (DistanceToTarget > ApproachAcceptanceRadius)
		{
			if (CurrentRealSeconds >= NextPoliceSurrenderApproachMoveRealSeconds)
			{
				MoveToActor(&TargetActor, ApproachAcceptanceRadius, true, true, true, nullptr, true);
				NextPoliceSurrenderApproachMoveRealSeconds =
					CurrentRealSeconds + FMath::Max(0.05f, PoliceSurrenderApproachMoveRequestIntervalSeconds);
			}
		}
		else
		{
			StopMovement();
		}

		SetFocus(&TargetActor, EAIFocusPriority::Gameplay);
		return CurrentRealSeconds < PoliceSurrenderPromptHoldUntilRealSeconds;
	}

	if (PlayerController->IsPoliceSurrenderChoiceActive())
	{
		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
		StopMovement();
		SetFocus(&TargetActor, EAIFocusPriority::Gameplay);
		return true;
	}

	if (bHasRecentResolution)
	{
		PoliceSurrenderPromptHoldUntilRealSeconds = CurrentRealSeconds;
		return false;
	}

	if (!bFireAuthorized ||
		bWarningAimOnly ||
		!bHasLineOfSight ||
		!bWithinAttackRange)
	{
		return false;
	}

	if (bPoliceSurrenderPromptStartedForTarget)
	{
		const bool bHoldStillActive = CurrentRealSeconds < PoliceSurrenderPromptHoldUntilRealSeconds;
		if (bHoldStillActive)
		{
			CombatCharacter.StopCombatFire();
			bAttackWindowActive = false;
			bAutomaticBurstActive = false;
			AutomaticBurstEndTime = -1000.0f;
			StopMovement();
			SetFocus(&TargetActor, EAIFocusPriority::Gameplay);
		}
		return bHoldStillActive;
	}

	if (CurrentRealSeconds < NextPoliceSurrenderPromptRetryRealSeconds)
	{
		return false;
	}

	if (!PlayerController->TryStartPoliceSurrenderChoiceEncounter(
		FMath::Max(0.25f, PoliceSurrenderPromptDurationRealSeconds),
		&CombatCharacter))
	{
		NextPoliceSurrenderPromptRetryRealSeconds =
			CurrentRealSeconds + FMath::Max(0.0f, PoliceSurrenderPromptRetryRealSeconds);
		return false;
	}

	bPoliceSurrenderPromptStartedForTarget = true;
	PoliceSurrenderPromptStartedRealSeconds = CurrentRealSeconds;
	PoliceSurrenderPromptHoldUntilRealSeconds =
		CurrentRealSeconds + FMath::Max(0.25f, PoliceSurrenderPromptDurationRealSeconds);
	NextPoliceSurrenderPromptRetryRealSeconds =
		CurrentRealSeconds + FMath::Max(0.0f, PoliceSurrenderPromptRetryRealSeconds);

	CombatCharacter.StopCombatFire();
	bAttackWindowActive = false;
	bAutomaticBurstActive = false;
	AutomaticBurstEndTime = -1000.0f;
	StopMovement();
	SetFocus(&TargetActor, EAIFocusPriority::Gameplay);

	LogInvestigationDebug(FString::Printf(
		TEXT("PoliceSurrenderPromptBegin target=%s durationReal=%.2f worldTime=%.2f"),
		*TargetActor.GetName(),
		PoliceSurrenderPromptDurationRealSeconds,
		CurrentTimeSeconds));
	return true;
}

void ACombatNPCController::ResetPoliceSurrenderPromptState()
{
	PoliceSurrenderPromptTargetActor = nullptr;
	PoliceSurrenderPromptStartedRealSeconds = -1000000.0;
	PoliceSurrenderPromptHoldUntilRealSeconds = -1000000.0;
	NextPoliceSurrenderPromptRetryRealSeconds = -1000000.0;
	NextPoliceSurrenderApproachMoveRealSeconds = -1000000.0;
	bPoliceSurrenderPromptStartedForTarget = false;
	bPoliceSurrenderAcceptedHoldStarted = false;
}

bool ACombatNPCController::UpdateAttackFireBehavior(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	if (AActor* TargetActor = CurrentTargetActor.Get(); IsValid(TargetActor))
	{
		const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), TargetActor->GetActorLocation());
		const bool bWithinAttackRange = DistanceToTarget <= AttackRange;
		const bool bHasLineOfSight = HasCombatLineOfSightToTarget(CombatCharacter, *TargetActor);
		if (UpdatePoliceSurrenderPromptHold(
			CombatCharacter,
			*TargetActor,
			bHasLineOfSight,
			bWithinAttackRange,
			CurrentTimeSeconds))
		{
			return true;
		}
	}

	if (!bFireAuthorized)
	{
		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
		return true;
	}

	if (!bAttackWindowActive)
	{
		bAttackWindowActive = true;
		AttackWindowStartTime = CurrentTimeSeconds;
	}

	if (CurrentTimeSeconds < AttackWindowStartTime + AimDelaySeconds)
	{
		CombatCharacter.StopCombatFire();
		return true;
	}

	if (UpdateFriendlyFireDiscipline(CombatCharacter, CurrentTimeSeconds))
	{
		return true;
	}

	if (CombatCharacter.IsCombatWeaponAutomatic())
	{
		if (!bAutomaticBurstActive && CurrentTimeSeconds >= NextAttackAllowedTime)
		{
			if (CombatCharacter.StartCombatFire())
			{
				bAutomaticBurstActive = true;
				AutomaticBurstEndTime = CurrentTimeSeconds + ResolveAutomaticBurstDurationSeconds();
			}
			else if (CombatCharacter.TryReloadCombatWeapon())
			{
				NextAttackAllowedTime = CurrentTimeSeconds + AimDelaySeconds;
			}
		}
		else if (bAutomaticBurstActive && CurrentTimeSeconds >= AutomaticBurstEndTime)
		{
			CombatCharacter.StopCombatFire();
			bAutomaticBurstActive = false;
			NextAttackAllowedTime = CurrentTimeSeconds + ResolveAutomaticCooldownSeconds();
		}
	}
	else if (CurrentTimeSeconds >= NextAttackAllowedTime)
	{
		if (CombatCharacter.StartCombatFire())
		{
			NextAttackAllowedTime = CurrentTimeSeconds + ResolveNextSemiAutoIntervalSeconds();
		}
		else if (CombatCharacter.TryReloadCombatWeapon())
		{
			NextAttackAllowedTime = CurrentTimeSeconds + AimDelaySeconds;
		}
	}

	return true;
}

bool ACombatNPCController::UpdateFriendlyFireDiscipline(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	AActor* TargetActor = CurrentTargetActor.Get();
	if (!bUseFriendlyFireDiscipline || !IsValid(TargetActor))
	{
		return false;
	}

	AActor* BlockerActor = nullptr;
	FVector BlockLocation = FVector::ZeroVector;
	if (!IsLineOfFireBlockedByFriendly(CombatCharacter, *TargetActor, CombatCharacter.GetPawnViewLocation(), BlockerActor, BlockLocation))
	{
		return false;
	}

	const bool bCloseRangePressureActive = IsFriendlyFireCloseRangePressureActive(CombatCharacter, *TargetActor);
	const float ActiveTraceRadius = ResolveFriendlyFireTraceRadius(CombatCharacter, *TargetActor);
	const float ActiveRiskToleranceChance = bCloseRangePressureActive
		? FMath::Max(FriendlyFireRiskToleranceChance, FriendlyFireCloseRangeRiskToleranceChance)
		: FriendlyFireRiskToleranceChance;
	if (ActiveRiskToleranceChance > 0.0f && FMath::FRand() < ActiveRiskToleranceChance)
	{
		if (CurrentTimeSeconds - LastFriendlyFireBlockLogTime > 0.45f)
		{
			LastFriendlyFireBlockLogTime = CurrentTimeSeconds;
			LogInvestigationDebug(FString::Printf(
				TEXT("FriendlyFireRiskAccepted target=%s blocker=%s risk=%.2f traceRadius=%.2f closePressure=%d"),
				*TargetActor->GetName(),
				IsValid(BlockerActor) ? *BlockerActor->GetName() : TEXT("None"),
				ActiveRiskToleranceChance,
				ActiveTraceRadius,
				bCloseRangePressureActive ? 1 : 0));
		}
		return false;
	}

	CombatCharacter.StopCombatFire();
	bAutomaticBurstActive = false;
	AutomaticBurstEndTime = -1000.0f;
	NextAttackAllowedTime = FMath::Max(NextAttackAllowedTime, CurrentTimeSeconds + FriendlyFireBlockedHoldSeconds);

	if (CurrentTimeSeconds - LastFriendlyFireBlockLogTime > 0.45f)
	{
		LastFriendlyFireBlockLogTime = CurrentTimeSeconds;
		LogInvestigationDebug(FString::Printf(
			TEXT("FriendlyFireHold target=%s blocker=%s block=%s holdUntil=%.2f traceRadius=%.2f closePressure=%d risk=%.2f"),
			*TargetActor->GetName(),
			IsValid(BlockerActor) ? *BlockerActor->GetName() : TEXT("None"),
			*BlockLocation.ToCompactString(),
			NextAttackAllowedTime,
			ActiveTraceRadius,
			bCloseRangePressureActive ? 1 : 0,
			ActiveRiskToleranceChance));
	}

	if (LightCoverState == ECombatNPCLightCoverState::Inactive &&
		TacticalMoveState == ECombatNPCTacticalMoveState::None &&
		CurrentTimeSeconds >= NextFriendlyFireAdjustmentAttemptTime)
	{
		NextFriendlyFireAdjustmentAttemptTime = CurrentTimeSeconds + FriendlyFireAdjustmentCooldownSeconds;
		TryBeginFriendlyFireAdjustment(CombatCharacter, *TargetActor, CurrentTimeSeconds);
	}

	return true;
}

bool ACombatNPCController::IsFriendlyFireCloseRangePressureActive(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor) const
{
	return bUseFriendlyFireCloseRangePressure &&
		FriendlyFireCloseRangePressureDistance > 0.0f &&
		FVector::DistSquared2D(CombatCharacter.GetActorLocation(), TargetActor.GetActorLocation()) <=
		FMath::Square(FriendlyFireCloseRangePressureDistance);
}

float ACombatNPCController::ResolveFriendlyFireTraceRadius(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor) const
{
	const float BaseTraceRadius = FMath::Max(0.0f, FriendlyFireTraceRadius);
	if (!IsFriendlyFireCloseRangePressureActive(CombatCharacter, TargetActor))
	{
		return BaseTraceRadius;
	}

	return FMath::Min(BaseTraceRadius, FMath::Max(0.0f, FriendlyFireCloseRangeTraceRadius));
}

bool ACombatNPCController::IsLineOfFireBlockedByFriendly(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const FVector& TraceSourceLocation,
	AActor*& OutBlocker,
	FVector& OutBlockLocation) const
{
	OutBlocker = nullptr;
	OutBlockLocation = FVector::ZeroVector;

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FVector TraceEnd = TargetActor.GetActorLocation();
	if (const APawn* TargetPawn = Cast<APawn>(&TargetActor))
	{
		TraceEnd = TargetPawn->GetPawnViewLocation();
	}

	const FVector TraceStart = TraceSourceLocation;
	if (FVector::DistSquared(TraceStart, TraceEnd) <= FMath::Square(25.0f))
	{
		return false;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatNPCFriendlyFireTrace), true);
	QueryParams.AddIgnoredActor(&CombatCharacter);

	TArray<FHitResult> HitResults;
	const float TraceRadius = ResolveFriendlyFireTraceRadius(CombatCharacter, TargetActor);
	if (TraceRadius > 0.0f)
	{
		World->SweepMultiByChannel(
			HitResults,
			TraceStart,
			TraceEnd,
			FQuat::Identity,
			ECC_Visibility,
			FCollisionShape::MakeSphere(TraceRadius),
			QueryParams);
	}
	else
	{
		World->LineTraceMultiByChannel(HitResults, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
	}

	HitResults.Sort([](const FHitResult& Left, const FHitResult& Right)
	{
		return Left.Distance < Right.Distance;
	});

	for (const FHitResult& HitResult : HitResults)
	{
		AActor* HitActor = HitResult.GetActor();
		if (!IsValid(HitActor) || HitActor == &CombatCharacter || HitActor->IsOwnedBy(&CombatCharacter))
		{
			continue;
		}

		if (HitActor == &TargetActor || HitActor->IsOwnedBy(&TargetActor) || TargetActor.IsOwnedBy(HitActor))
		{
			return false;
		}

		if (ShouldTreatAsLineOfFireBlocker(*HitActor, TargetActor, CombatCharacter))
		{
			OutBlocker = HitActor;
			OutBlockLocation = HitResult.ImpactPoint;
			return true;
		}

		if (HitResult.bBlockingHit)
		{
			return false;
		}
	}

	return false;
}

bool ACombatNPCController::ShouldTreatAsLineOfFireBlocker(
	const AActor& HitActor,
	const AActor& TargetActor,
	const ACombatNPCCharacter& CombatCharacter) const
{
	if (&HitActor == &TargetActor ||
		&HitActor == &CombatCharacter ||
		HitActor.IsOwnedBy(&TargetActor) ||
		TargetActor.IsOwnedBy(&HitActor) ||
		HitActor.IsOwnedBy(&CombatCharacter))
	{
		return false;
	}

	if (Cast<ACombatNPCCharacter>(&HitActor) || Cast<AMassGASPNPCCharacter>(&HitActor))
	{
		return true;
	}

	if (Cast<APawn>(&HitActor))
	{
		return true;
	}

	return false;
}

bool ACombatNPCController::TryBeginFriendlyFireAdjustment(
	ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	if (FriendlyFireAdjustmentDistance <= 0.0f)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UNavigationSystemV1* NavigationSystem = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavigationSystem)
	{
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	FVector TargetLocation = TargetActor.GetActorLocation();
	if (const APawn* TargetPawn = Cast<APawn>(&TargetActor))
	{
		TargetLocation = TargetPawn->GetPawnViewLocation();
	}

	FVector ToTarget = TargetLocation - CurrentLocation;
	ToTarget.Z = 0.0f;
	if (ToTarget.IsNearlyZero())
	{
		return false;
	}

	ToTarget = ToTarget.GetSafeNormal();
	const FVector RightVector = FVector::CrossProduct(FVector::UpVector, ToTarget).GetSafeNormal();
	const float EyeHeightOffset = FMath::Clamp(CombatCharacter.GetPawnViewLocation().Z - CurrentLocation.Z, 45.0f, 95.0f);

	for (int32 AttemptIndex = 0; AttemptIndex < 6; ++AttemptIndex)
	{
		const float SideSign = (AttemptIndex % 2) == 0 ? 1.0f : -1.0f;
		const float DistanceScale = 1.0f + static_cast<float>(AttemptIndex / 2) * 0.35f;
		const FVector RawCandidate = CurrentLocation + (RightVector * SideSign * FriendlyFireAdjustmentDistance * DistanceScale);

		FNavLocation ProjectedLocation;
		if (!NavigationSystem->ProjectPointToNavigation(RawCandidate, ProjectedLocation))
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location) < FMath::Square(85.0f))
		{
			continue;
		}

		if (!HasLineOfSightToTargetFromPoint(ProjectedLocation.Location, TargetActor))
		{
			continue;
		}

		AActor* CandidateBlocker = nullptr;
		FVector CandidateBlockLocation = FVector::ZeroVector;
		const FVector CandidateTraceStart = ProjectedLocation.Location + FVector(0.0f, 0.0f, EyeHeightOffset);
		if (IsLineOfFireBlockedByFriendly(CombatCharacter, TargetActor, CandidateTraceStart, CandidateBlocker, CandidateBlockLocation))
		{
			continue;
		}

		LogInvestigationDebug(FString::Printf(
			TEXT("FriendlyFireAdjustmentSelected target=%s moveTarget=%s distance=%.2f"),
			*TargetActor.GetName(),
			*ProjectedLocation.Location.ToCompactString(),
			FVector::Dist2D(CurrentLocation, ProjectedLocation.Location)));

		return RequestTacticalMove(
			CombatCharacter,
			ProjectedLocation.Location,
			ECombatNPCTacticalMoveState::Repositioning,
			CurrentTimeSeconds,
			TEXT("FriendlyFireClearLine"));
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("FriendlyFireAdjustmentNoUsableTarget target=%s current=%s distance=%.2f"),
		*TargetActor.GetName(),
		*CurrentLocation.ToCompactString(),
		FriendlyFireAdjustmentDistance));

	return false;
}

bool ACombatNPCController::UpdateThreatMemoryPressure(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const bool bHasLineOfSight,
	const float DistanceToTarget,
	const float CurrentTimeSeconds)
{
	if (!bUseThreatMemoryPressure ||
		bHasLineOfSight ||
		!bFireAuthorized ||
		bWarningAimOnly ||
		!bHasSeenCurrentTarget ||
		!bHasLastKnownTargetLocation ||
		ThreatMemoryPressureDurationSeconds <= 0.0f)
	{
		return false;
	}

	if (!bThreatMemoryPressureActive)
	{
		ThreatMemoryPressureLocation = LastKnownTargetLocation;
		ThreatMemoryPressureStartTime = CurrentTimeSeconds + ThreatMemoryPressureStartDelaySeconds;
		ThreatMemoryPressureEndTime = ThreatMemoryPressureStartTime + ThreatMemoryPressureDurationSeconds;
		ThreatMemoryPressureMoveReadyTime = ThreatMemoryPressureStartTime + ThreatMemoryPressureMoveDelaySeconds;
		bThreatMemoryPressureActive = true;
		ResetInvestigationLoopState();
		if (TacticalMoveState == ECombatNPCTacticalMoveState::None)
		{
			StopMovement();
		}

		LogInvestigationDebug(FString::Printf(
			TEXT("ThreatMemoryPressureBegin target=%s lastKnown=%s startAt=%.2f endAt=%.2f moveReadyAt=%.2f distance=%.2f"),
			*TargetActor.GetName(),
			*ThreatMemoryPressureLocation.ToCompactString(),
			ThreatMemoryPressureStartTime,
			ThreatMemoryPressureEndTime,
			ThreatMemoryPressureMoveReadyTime,
			DistanceToTarget));
	}

	if (CurrentTimeSeconds >= ThreatMemoryPressureEndTime)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("ThreatMemoryPressureEnd reason=Expired target=%s lastKnown=%s currentTime=%.2f"),
			*TargetActor.GetName(),
			*ThreatMemoryPressureLocation.ToCompactString(),
			CurrentTimeSeconds));
		ResetThreatMemoryPressure();
		return false;
	}

	SetFocalPoint(ThreatMemoryPressureLocation, EAIFocusPriority::Gameplay);

	if (bThreatMemoryStopFire)
	{
		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
	}

	if (CurrentTimeSeconds < ThreatMemoryPressureStartTime)
	{
		if (TacticalMoveState == ECombatNPCTacticalMoveState::None)
		{
			StopMovement();
		}
		return true;
	}

	if (TacticalMoveState != ECombatNPCTacticalMoveState::None)
	{
		UpdateTacticalMoveBehavior(CombatCharacter, TargetActor, false, false, DistanceToTarget, CurrentTimeSeconds);
		SetFocalPoint(ThreatMemoryPressureLocation, EAIFocusPriority::Gameplay);
		return true;
	}

	if (CurrentTimeSeconds < ThreatMemoryPressureMoveReadyTime || CurrentTimeSeconds < NextTacticalMoveAttemptTime)
	{
		if (TacticalMoveState == ECombatNPCTacticalMoveState::None)
		{
			StopMovement();
		}
		return true;
	}

	if (TryBeginThreatMemoryPressureMove(CombatCharacter, TargetActor, CurrentTimeSeconds))
	{
		ThreatMemoryPressureMoveReadyTime =
			CurrentTimeSeconds + FMath::Max(ThreatMemoryPressureMoveDelaySeconds, MoveRequestIntervalSeconds);
	}
	else
	{
		ThreatMemoryPressureMoveReadyTime = CurrentTimeSeconds + FMath::Max(0.25f, MoveRequestIntervalSeconds);
	}

	return true;
}

bool ACombatNPCController::TryBeginThreatMemoryPressureMove(
	ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	if (ThreatMemoryPressureMoveRadius <= 0.0f)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UNavigationSystemV1* NavigationSystem = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavigationSystem)
	{
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const FVector PressureLocation = ThreatMemoryPressureLocation.IsNearlyZero()
		? LastKnownTargetLocation
		: ThreatMemoryPressureLocation;

	FVector ToPressure = PressureLocation - CurrentLocation;
	ToPressure.Z = 0.0f;
	if (ToPressure.IsNearlyZero())
	{
		ToPressure = CombatCharacter.GetActorForwardVector();
		ToPressure.Z = 0.0f;
	}

	if (ToPressure.IsNearlyZero())
	{
		return false;
	}

	ToPressure = ToPressure.GetSafeNormal();
	const FVector RightVector = FVector::CrossProduct(FVector::UpVector, ToPressure).GetSafeNormal();
	const float SearchRadius = FMath::Max(ThreatMemoryPressureMoveRadius, ThreatMemoryPressureMinMoveDistance);
	const float MinMoveDistance = FMath::Max(ThreatMemoryPressureMinMoveDistance, InvestigationAcceptanceRadius * 1.25f);
	const float MinMoveDistanceSquared = FMath::Square(MinMoveDistance);
	const float MaxMoveDistanceSquared = FMath::Square(FMath::Max(SearchRadius * 1.75f, MinMoveDistance + 150.0f));
	const float CurrentDistanceToPressure = FVector::Dist2D(CurrentLocation, PressureLocation);

	for (int32 AttemptIndex = 0; AttemptIndex < 14; ++AttemptIndex)
	{
		const bool bUseAdvanceCandidate = AttemptIndex == 0 || FMath::FRand() < ThreatMemoryPressureAdvanceChance;
		const float SideSign = (AttemptIndex % 2) == 0 ? 1.0f : -1.0f;
		const float DistanceScale = 0.75f + static_cast<float>(AttemptIndex / 2) * 0.12f;
		const float ForwardDistance = bUseAdvanceCandidate
			? FMath::FRandRange(MinMoveDistance, SearchRadius) * DistanceScale
			: FMath::FRandRange(MinMoveDistance * 0.25f, SearchRadius * 0.65f);
		const float LateralDistance = bUseAdvanceCandidate
			? FMath::FRandRange(-SearchRadius * 0.25f, SearchRadius * 0.25f)
			: SideSign * FMath::FRandRange(MinMoveDistance, SearchRadius);
		const FVector RawCandidate = CurrentLocation + (ToPressure * ForwardDistance) + (RightVector * LateralDistance);

		FNavLocation ProjectedLocation;
		if (!NavigationSystem->ProjectPointToNavigation(RawCandidate, ProjectedLocation))
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location) < MinMoveDistanceSquared)
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location) > MaxMoveDistanceSquared)
		{
			continue;
		}

		const float CandidateDistanceToPressure = FVector::Dist2D(ProjectedLocation.Location, PressureLocation);
		if (bUseAdvanceCandidate && CandidateDistanceToPressure > CurrentDistanceToPressure + 120.0f)
		{
			continue;
		}

		LogInvestigationDebug(FString::Printf(
			TEXT("ThreatMemoryPressureMoveSelected target=%s moveTarget=%s lastKnown=%s advance=%d distanceToLastKnown=%.2f"),
			*TargetActor.GetName(),
			*ProjectedLocation.Location.ToCompactString(),
			*PressureLocation.ToCompactString(),
			bUseAdvanceCandidate ? 1 : 0,
			CandidateDistanceToPressure));

		const bool bMoveRequested = RequestTacticalMove(
			CombatCharacter,
			ProjectedLocation.Location,
			ECombatNPCTacticalMoveState::Repositioning,
			CurrentTimeSeconds,
			TEXT("ThreatMemoryPressure"));
		SetFocalPoint(PressureLocation, EAIFocusPriority::Gameplay);
		return bMoveRequested;
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("ThreatMemoryPressureMoveNoUsableTarget target=%s current=%s lastKnown=%s radius=%.2f minMove=%.2f"),
		*TargetActor.GetName(),
		*CurrentLocation.ToCompactString(),
		*PressureLocation.ToCompactString(),
		SearchRadius,
		MinMoveDistance));

	NextTacticalMoveAttemptTime = CurrentTimeSeconds + FMath::Max(0.25f, MoveRequestIntervalSeconds);
	return false;
}

void ACombatNPCController::ResetThreatMemoryPressure()
{
	ThreatMemoryPressureLocation = FVector::ZeroVector;
	ThreatMemoryPressureStartTime = -1000.0f;
	ThreatMemoryPressureEndTime = -1000.0f;
	ThreatMemoryPressureMoveReadyTime = -1000.0f;
	bThreatMemoryPressureActive = false;
}

bool ACombatNPCController::UpdateTrailHuntBehavior(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	if (!bUseTargetTrailHunt)
	{
		LogTrailHuntTrace(TEXT("TrailHuntSkipped reason=Disabled"));
		return false;
	}

	if (!bFireAuthorized)
	{
		LogTrailHuntTrace(TEXT("TrailHuntSkipped reason=FireNotAuthorized"));
		return false;
	}

	if (bWarningAimOnly)
	{
		LogTrailHuntTrace(TEXT("TrailHuntSkipped reason=WarningAimOnly"));
		return false;
	}

	if (!bHasSeenCurrentTarget || !bHasLastKnownTargetLocation)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntSkipped reason=NoMemory seen=%d hasLastKnown=%d"),
			bHasSeenCurrentTarget ? 1 : 0,
			bHasLastKnownTargetLocation ? 1 : 0));
		return false;
	}

	if (TargetTrailHuntMaxAgeSeconds <= 0.0f)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntSkipped reason=MaxAgeDisabled maxAge=%.2f"),
			TargetTrailHuntMaxAgeSeconds));
		return false;
	}

	const float AcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, TargetTrailHuntAcceptanceRadius);
	if (bHasTrailHuntMoveTarget)
	{
		const bool bReachedTrailPoint =
			FVector::Dist2D(CombatCharacter.GetActorLocation(), CurrentTrailHuntMoveTarget) <= AcceptanceRadius;
		const bool bMoveStopped = GetMoveStatus() == EPathFollowingStatus::Idle;
		if (bReachedTrailPoint)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("TrailHuntPointArrived target=%s current=%s trailTarget=%s serial=%d staging=%d"),
				*TargetActor.GetName(),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*CurrentTrailHuntMoveTarget.ToCompactString(),
				CurrentTrailHuntMoveSerial,
				bTrailHuntMoveIsStaging ? 1 : 0));
			LogTrailHuntTrace(FString::Printf(
				TEXT("TrailHuntPointArrived current=%s trailTarget=%s serial=%d consumes=%d staging=%d"),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*CurrentTrailHuntMoveTarget.ToCompactString(),
				CurrentTrailHuntMoveSerial,
				bTrailHuntMoveConsumesSerial ? 1 : 0,
				bTrailHuntMoveIsStaging ? 1 : 0));

			if (bTrailHuntMoveConsumesSerial)
			{
				CurrentTrailHuntSerial = CurrentTrailHuntMoveSerial;
			}
			bHasTrailHuntMoveTarget = false;
			bTrailHuntMoveConsumesSerial = false;
			bTrailHuntMoveIsStaging = false;
			CurrentTrailHuntMoveSerial = INDEX_NONE;
			CurrentTrailHuntMoveTarget = FVector::ZeroVector;
			NextTrailHuntRequestTime = CurrentTimeSeconds;
		}
		else if (bMoveStopped)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("TrailHuntMoveAborted target=%s current=%s trailTarget=%s serial=%d staging=%d"),
				*TargetActor.GetName(),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*CurrentTrailHuntMoveTarget.ToCompactString(),
				CurrentTrailHuntMoveSerial,
				bTrailHuntMoveIsStaging ? 1 : 0));
			LogTrailHuntTrace(FString::Printf(
				TEXT("TrailHuntMoveAborted current=%s trailTarget=%s serial=%d consumes=%d staging=%d"),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*CurrentTrailHuntMoveTarget.ToCompactString(),
				CurrentTrailHuntMoveSerial,
				bTrailHuntMoveConsumesSerial ? 1 : 0,
				bTrailHuntMoveIsStaging ? 1 : 0));

			bHasTrailHuntMoveTarget = false;
			bTrailHuntMoveConsumesSerial = false;
			bTrailHuntMoveIsStaging = false;
			CurrentTrailHuntMoveSerial = INDEX_NONE;
			CurrentTrailHuntMoveTarget = FVector::ZeroVector;
			NextTrailHuntRequestTime = CurrentTimeSeconds + FMath::Max(0.12f, TargetTrailHuntRequestIntervalSeconds);
			return true;
		}
		else
		{
			SetFocalPoint(CurrentTrailHuntMoveTarget, EAIFocusPriority::Gameplay);
			if (UWorld* World = GetWorld())
			{
				if (UCombatTargetTrailSubsystem* TrailSubsystem = World->GetSubsystem<UCombatTargetTrailSubsystem>())
				{
					TrailSubsystem->ReportTrailHuntTarget(
						&CombatCharacter,
						&TargetActor,
						CurrentTrailHuntMoveTarget,
						CurrentTrailHuntMoveSerial);
				}
			}
			return true;
		}
	}

	if (CurrentTimeSeconds < NextTrailHuntRequestTime)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntSkipped reason=RequestCooldown remaining=%.2f"),
			NextTrailHuntRequestTime - CurrentTimeSeconds));
		SetFocalPoint(LastKnownTargetLocation, EAIFocusPriority::Gameplay);
		return true;
	}

	if (TryBeginTrailHuntMove(CombatCharacter, TargetActor, CurrentTimeSeconds))
	{
		NextTrailHuntRequestTime =
			CurrentTimeSeconds + FMath::Max(TargetTrailHuntRequestIntervalSeconds, MoveRequestIntervalSeconds * 0.5f);
		return true;
	}

	NextTrailHuntRequestTime = CurrentTimeSeconds + FMath::Max(0.12f, TargetTrailHuntRequestIntervalSeconds);
	return false;
}

bool ACombatNPCController::TryBeginTrailHuntMove(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	UWorld* World = GetWorld();
	UCombatTargetTrailSubsystem* TrailSubsystem = World ? World->GetSubsystem<UCombatTargetTrailSubsystem>() : nullptr;
	if (!TrailSubsystem)
	{
		LogTrailHuntTrace(TEXT("TrailHuntMoveSkipped reason=NoTrailSubsystem"));
		return false;
	}

	const FVector SearchAnchor = CombatCharacter.GetActorLocation();
	FCombatTargetTrailHuntResult TrailResult;
	TArray<FVector> AcceptedPathPoints;
	float AcceptedPathLength = 0.0f;
	FVector AcceptedMoveTarget = FVector::ZeroVector;
	int32 AcceptedMoveSerial = INDEX_NONE;
	bool bAcceptedMoveConsumesSerial = false;
	bool bAcceptedMoveIsStaging = false;
	const float AcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, TargetTrailHuntAcceptanceRadius);
	const FVector PathStartLocation = CombatCharacter.GetNavAgentLocation();
	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavigationSystem)
	{
		LogTrailHuntTrace(TEXT("TrailHuntMoveSkipped reason=NoNavigationSystem"));
		return false;
	}

	bool bFoundReachableTrailPoint = false;
	bool bFoundStagingTrailPoint = false;
	FCombatTargetTrailHuntResult StagingTrailResult;
	FVector StagingMoveTarget = FVector::ZeroVector;
	TArray<FVector> StagingPathPoints;
	float StagingPathLength = 0.0f;
	int32 CandidateAfterSerial = CurrentTrailHuntSerial;
	constexpr int32 MaxTrailCandidateAttempts = 12;
	for (int32 CandidateAttempt = 0; CandidateAttempt < MaxTrailCandidateAttempts; ++CandidateAttempt)
	{
		FCombatTargetTrailHuntResult CandidateTrailResult;
		if (!TrailSubsystem->FindTrailHuntPoint(
			&TargetActor,
			SearchAnchor,
			CandidateAfterSerial,
			TargetTrailHuntLookAheadPoints,
			TargetTrailHuntMaxAgeSeconds,
			TargetTrailHuntMinMoveDistance,
			CandidateTrailResult))
		{
			LogTrailHuntTrace(FString::Printf(
				TEXT("TrailHuntCandidateSearchEnd reason=NoTrailPoint attempt=%d afterSerial=%d anchor=%s lookAhead=%d minMove=%.1f maxAge=%.1f %s"),
				CandidateAttempt,
				CandidateAfterSerial,
				*SearchAnchor.ToCompactString(),
				TargetTrailHuntLookAheadPoints,
				TargetTrailHuntMinMoveDistance,
				TargetTrailHuntMaxAgeSeconds,
				*BuildTrailDebugSummary(TargetActor)));
			break;
		}

		UNavigationPath* NavigationPath = UNavigationSystemV1::FindPathToLocationSynchronously(
			World,
			PathStartLocation,
			CandidateTrailResult.Location,
			&CombatCharacter);
		const bool bHasPath = NavigationPath && NavigationPath->IsValid() && NavigationPath->PathPoints.Num() > 0;
		const bool bEndsNearTarget = bHasPath &&
			FVector::Dist2D(NavigationPath->PathPoints.Last(), CandidateTrailResult.Location) <= AcceptanceRadius + 65.0f;
		const bool bHasCompletePath = bHasPath && !NavigationPath->IsPartial() && bEndsNearTarget;
		const FVector PartialPathEndLocation = bHasPath ? NavigationPath->PathPoints.Last() : FVector::ZeroVector;
		const bool bHasMeaningfulPartialAdvance =
			bHasPath &&
			!bHasCompletePath &&
			NavigationPath->PathPoints.Num() > 1 &&
			FVector::Dist2D(PathStartLocation, PartialPathEndLocation) >= FMath::Max(120.0f, AcceptanceRadius * 0.8f) &&
			FVector::Dist2D(PartialPathEndLocation, CandidateTrailResult.Location) <
				FVector::Dist2D(PathStartLocation, CandidateTrailResult.Location);

		if (CVarCombatTrailDebugPath.GetValueOnGameThread() != 0)
		{
			const FColor PathColor = bHasCompletePath ? FColor(110, 80, 255) : (bHasMeaningfulPartialAdvance ? FColor::Orange : FColor::Red);
			const float DebugLifetimeSeconds = 1.0f;
			if (bHasPath && NavigationPath->PathPoints.Num() > 1)
			{
				for (int32 PathPointIndex = 1; PathPointIndex < NavigationPath->PathPoints.Num(); ++PathPointIndex)
				{
					DrawDebugLine(
						World,
						NavigationPath->PathPoints[PathPointIndex - 1] + FVector(0.0f, 0.0f, 36.0f),
						NavigationPath->PathPoints[PathPointIndex] + FVector(0.0f, 0.0f, 36.0f),
						PathColor,
						false,
						DebugLifetimeSeconds,
						0,
						bHasCompletePath ? 3.0f : 2.0f);
				}
			}
			else
			{
				DrawDebugLine(
					World,
					PathStartLocation + FVector(0.0f, 0.0f, 36.0f),
					CandidateTrailResult.Location + FVector(0.0f, 0.0f, 36.0f),
					PathColor,
					false,
					DebugLifetimeSeconds,
					0,
					2.0f);
			}

			DrawDebugString(
				World,
				CandidateTrailResult.Location + FVector(0.0f, 0.0f, 96.0f),
				FString::Printf(
					TEXT("trail path %s #%d"),
					bHasCompletePath ? TEXT("ok") : (bHasMeaningfulPartialAdvance ? TEXT("stage") : (bHasPath && NavigationPath->IsPartial() ? TEXT("partial") : TEXT("invalid"))),
					CandidateTrailResult.Serial),
				nullptr,
				PathColor,
				DebugLifetimeSeconds,
				true);
		}

		if (bHasCompletePath)
		{
			TrailResult = CandidateTrailResult;
			AcceptedPathPoints = NavigationPath->PathPoints;
			AcceptedPathLength = NavigationPath->GetPathLength();
			AcceptedMoveTarget = CandidateTrailResult.Location;
			AcceptedMoveSerial = CandidateTrailResult.Serial;
			bAcceptedMoveConsumesSerial = true;
			bAcceptedMoveIsStaging = false;
			bFoundReachableTrailPoint = true;
			break;
		}

		if (!bFoundStagingTrailPoint && bHasMeaningfulPartialAdvance)
		{
			StagingTrailResult = CandidateTrailResult;
			StagingMoveTarget = PartialPathEndLocation;
			StagingPathPoints = NavigationPath->PathPoints;
			StagingPathLength = NavigationPath->GetPathLength();
			bFoundStagingTrailPoint = true;
		}

		LogInvestigationDebug(FString::Printf(
			TEXT("TrailHuntCandidateRejected reason=NoCompletePath target=%s current=%s anchor=%s trailTarget=%s serial=%d partial=%d hasPath=%d endsNear=%d stagingAdvance=%d"),
			*TargetActor.GetName(),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			*CandidateTrailResult.Location.ToCompactString(),
			CandidateTrailResult.Serial,
			bHasPath && NavigationPath->IsPartial() ? 1 : 0,
			bHasPath ? 1 : 0,
			bEndsNearTarget ? 1 : 0,
			bHasMeaningfulPartialAdvance ? 1 : 0));
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntCandidateRejected reason=NoCompletePath attempt=%d current=%s anchor=%s trailTarget=%s serial=%d partial=%d hasPath=%d endsNear=%d stagingAdvance=%d pathPoints=%d pathEnd=%s"),
			CandidateAttempt,
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			*CandidateTrailResult.Location.ToCompactString(),
			CandidateTrailResult.Serial,
			bHasPath && NavigationPath->IsPartial() ? 1 : 0,
			bHasPath ? 1 : 0,
			bEndsNearTarget ? 1 : 0,
			bHasMeaningfulPartialAdvance ? 1 : 0,
			bHasPath ? NavigationPath->PathPoints.Num() : 0,
			bHasPath ? *PartialPathEndLocation.ToCompactString() : TEXT("None")));

		CandidateAfterSerial = CandidateTrailResult.Serial;
	}

	if (!bFoundReachableTrailPoint && bFoundStagingTrailPoint)
	{
		TrailResult = StagingTrailResult;
		AcceptedPathPoints = StagingPathPoints;
		AcceptedPathLength = StagingPathLength;
		AcceptedMoveTarget = StagingMoveTarget;
		AcceptedMoveSerial = StagingTrailResult.Serial;
		bAcceptedMoveConsumesSerial = false;
		bAcceptedMoveIsStaging = true;

		LogInvestigationDebug(FString::Printf(
			TEXT("TrailHuntStagingSelected target=%s current=%s anchor=%s staging=%s trailTarget=%s serial=%d pathPoints=%d pathLength=%.1f"),
			*TargetActor.GetName(),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			*AcceptedMoveTarget.ToCompactString(),
			*TrailResult.Location.ToCompactString(),
			AcceptedMoveSerial,
			AcceptedPathPoints.Num(),
			AcceptedPathLength));
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntStagingSelected current=%s anchor=%s staging=%s trailTarget=%s serial=%d pathPoints=%d pathLength=%.1f"),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			*AcceptedMoveTarget.ToCompactString(),
			*TrailResult.Location.ToCompactString(),
			AcceptedMoveSerial,
			AcceptedPathPoints.Num(),
			AcceptedPathLength));
	}

	if (!bFoundReachableTrailPoint && !bFoundStagingTrailPoint)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("TrailHuntNoCompletePath target=%s current=%s anchor=%s afterSerial=%d attempts=%d"),
			*TargetActor.GetName(),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			CurrentTrailHuntSerial,
			MaxTrailCandidateAttempts));
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailHuntNoUsableMove reason=NoCompleteOrStagingPath current=%s anchor=%s afterSerial=%d attempts=%d %s"),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*SearchAnchor.ToCompactString(),
			CurrentTrailHuntSerial,
			MaxTrailCandidateAttempts,
			*BuildTrailDebugSummary(TargetActor)));
		return false;
	}

	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		AcceptedMoveTarget,
		AcceptanceRadius,
		true,
		true,
		true,
		true,
		nullptr,
		false);

	LogInvestigationDebug(FString::Printf(
		TEXT("TrailHuntMoveRequest result=%s target=%s current=%s anchor=%s moveTarget=%s trailTarget=%s serial=%d age=%.2f lookAhead=%d pathPoints=%d pathLength=%.1f staging=%d"),
		*UEnum::GetValueAsString(MoveRequestResult),
		*TargetActor.GetName(),
		*CombatCharacter.GetActorLocation().ToCompactString(),
		*SearchAnchor.ToCompactString(),
		*AcceptedMoveTarget.ToCompactString(),
		*TrailResult.Location.ToCompactString(),
		AcceptedMoveSerial,
		TrailResult.AgeSeconds,
		TargetTrailHuntLookAheadPoints,
		AcceptedPathPoints.Num(),
		AcceptedPathLength,
		bAcceptedMoveIsStaging ? 1 : 0));
	LogTrailHuntTrace(FString::Printf(
		TEXT("TrailHuntMoveRequest result=%s current=%s anchor=%s moveTarget=%s trailTarget=%s serial=%d age=%.2f lookAhead=%d pathPoints=%d pathLength=%.1f staging=%d consumes=%d"),
		*UEnum::GetValueAsString(MoveRequestResult),
		*CombatCharacter.GetActorLocation().ToCompactString(),
		*SearchAnchor.ToCompactString(),
		*AcceptedMoveTarget.ToCompactString(),
		*TrailResult.Location.ToCompactString(),
		AcceptedMoveSerial,
		TrailResult.AgeSeconds,
		TargetTrailHuntLookAheadPoints,
		AcceptedPathPoints.Num(),
		AcceptedPathLength,
		bAcceptedMoveIsStaging ? 1 : 0,
		bAcceptedMoveConsumesSerial ? 1 : 0));

	if (MoveRequestResult == EPathFollowingRequestResult::Failed)
	{
		LogTrailHuntTrace(TEXT("TrailHuntMoveFailed reason=MoveToLocationFailed"));
		return false;
	}

	ResetThreatMemoryPressure();
	CurrentTrailHuntMoveTarget = AcceptedMoveTarget;
	CurrentTrailHuntMoveSerial = AcceptedMoveSerial;
	bTrailHuntMoveConsumesSerial = bAcceptedMoveConsumesSerial;
	bTrailHuntMoveIsStaging = bAcceptedMoveIsStaging;
	bHasTrailHuntMoveTarget = MoveRequestResult != EPathFollowingRequestResult::AlreadyAtGoal;
	SetFocalPoint(CurrentTrailHuntMoveTarget, EAIFocusPriority::Gameplay);
	TrailSubsystem->ReportTrailHuntTarget(&CombatCharacter, &TargetActor, CurrentTrailHuntMoveTarget, CurrentTrailHuntMoveSerial);

	if (!bHasTrailHuntMoveTarget)
	{
		if (bTrailHuntMoveConsumesSerial)
		{
			CurrentTrailHuntSerial = CurrentTrailHuntMoveSerial;
		}
		bTrailHuntMoveConsumesSerial = false;
		bTrailHuntMoveIsStaging = false;
		CurrentTrailHuntMoveSerial = INDEX_NONE;
		NextTrailHuntRequestTime = CurrentTimeSeconds;
	}

	return true;
}

void ACombatNPCController::BroadcastSharedTargetMemory(
	ACombatNPCCharacter& SourceCharacter,
	AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	if (!bUseSharedTargetMemory ||
		SharedTargetMemoryRadius <= 0.0f ||
		SharedTargetMemoryHoldSeconds <= 0.0f ||
		CurrentTimeSeconds < NextSharedTargetMemoryBroadcastTime)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	NextSharedTargetMemoryBroadcastTime = CurrentTimeSeconds + SharedTargetMemoryRefreshIntervalSeconds;

	const FVector SharedTargetLocation = LastKnownTargetLocation;
	const float SharedRadiusSquared = FMath::Square(SharedTargetMemoryRadius);
	int32 ReceiverCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		ACombatNPCCharacter* OtherCharacter = *It;
		if (!IsValid(OtherCharacter) || OtherCharacter == &SourceCharacter || OtherCharacter->IsDead())
		{
			continue;
		}

		if (FVector::DistSquared2D(SourceCharacter.GetActorLocation(), OtherCharacter->GetActorLocation()) > SharedRadiusSquared)
		{
			continue;
		}

		ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
		if (!IsValid(OtherController) || OtherController == this)
		{
			continue;
		}

		if (OtherController->ReceiveSharedTargetMemory(
			*OtherCharacter,
			TargetActor,
			SharedTargetLocation,
			SourceCharacter,
			CurrentTimeSeconds))
		{
			++ReceiverCount;
			if (ReceiverCount >= SharedTargetMemoryMaxReceivers)
			{
				break;
			}
		}
	}

	if (ReceiverCount > 0)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("SharedTargetMemoryBroadcast target=%s location=%s receivers=%d radius=%.2f hold=%.2f"),
			*TargetActor.GetName(),
			*SharedTargetLocation.ToCompactString(),
			ReceiverCount,
			SharedTargetMemoryRadius,
			SharedTargetMemoryHoldSeconds));
	}
}

bool ACombatNPCController::ReceiveSharedTargetMemory(
	ACombatNPCCharacter& ReceiverCharacter,
	AActor& TargetActor,
	const FVector& SharedTargetLocation,
	const ACombatNPCCharacter& SourceCharacter,
	const float CurrentTimeSeconds)
{
	if (!bUseSharedTargetMemory ||
		SharedTargetMemoryHoldSeconds <= 0.0f ||
		bWarningAimOnly ||
		!bFireAuthorized)
	{
		return false;
	}

	AActor* ExistingTargetActor = CurrentTargetActor.Get();
	if (IsValid(ExistingTargetActor) && ExistingTargetActor != &TargetActor)
	{
		return false;
	}

	if (!IsValid(ExistingTargetActor) && !bHasSeenCurrentTarget)
	{
		return false;
	}

	if (!IsPoliceCombatTargetAllowed(ReceiverCharacter, &TargetActor, TEXT("SharedTargetMemory"), false))
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("InvalidTargetRejected event=SharedTargetMemory source=%s target=%s law=%d wanted=%d explicitActivated=%d"),
			*SourceCharacter.GetName(),
			*TargetActor.GetName(),
			ReceiverCharacter.IsLawEnforcement() ? 1 : 0,
			GetWorld() && GetWorld()->GetSubsystem<UCrimeSubsystem>() ? GetWorld()->GetSubsystem<UCrimeSubsystem>()->GetWantedLevel() : 0,
			bPoliceCombatExplicitlyActivated ? 1 : 0));
		return false;
	}

	const FVector PreviousLastKnownLocation = LastKnownTargetLocation;
	const bool bHadLastKnownLocation = bHasLastKnownTargetLocation;
	const bool bShouldResetSearchMove =
		!bHadLastKnownLocation ||
		FVector::DistSquared2D(PreviousLastKnownLocation, SharedTargetLocation) >= FMath::Square(SharedTargetMemoryMoveResetDistance);
	const float PreviousInvestigationEndTime = InvestigationEndTime;
	const float SharedInvestigationEndTime =
		CurrentTimeSeconds + FMath::Max(SharedTargetMemoryHoldSeconds, InvestigationDurationSeconds);

	CurrentTargetActor = &TargetActor;
	LastKnownTargetLocation = SharedTargetLocation;
	InvestigationEndTime = FMath::Max(InvestigationEndTime, SharedInvestigationEndTime);
	bHasLastKnownTargetLocation = true;
	bHasSeenCurrentTarget = true;
	ReceiverCharacter.SetCombatTarget(&TargetActor);
	ReceiverCharacter.SetCombatStatusIndicatorState(ECombatNPCStatusIndicatorState::Hostile);

	if (bShouldResetSearchMove)
	{
		ResetInvestigationLoopState();
		ResetThreatMemoryPressure();
		if (TacticalMoveState == ECombatNPCTacticalMoveState::None && LightCoverState == ECombatNPCLightCoverState::Inactive)
		{
			StopMovement();
			NextMoveRequestTime = CurrentTimeSeconds + FMath::FRandRange(0.05f, 0.25f);
		}
		bWasInvestigatingLastTick = false;
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("SharedTargetMemoryReceived source=%s target=%s previous=%s shared=%s resetMove=%d previousEnd=%.2f newEnd=%.2f"),
		*SourceCharacter.GetName(),
		*TargetActor.GetName(),
		*PreviousLastKnownLocation.ToCompactString(),
		*SharedTargetLocation.ToCompactString(),
		bShouldResetSearchMove ? 1 : 0,
		PreviousInvestigationEndTime,
		InvestigationEndTime));

	return true;
}

bool ACombatNPCController::UpdateSuppressionSupportState(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const bool bCanSuppress,
	const float CurrentTimeSeconds)
{
	const bool bWasActive = IsSuppressionSupportActive(CurrentTimeSeconds);
	if (!bUseSuppressionSupport || SuppressionSupportRadius <= 0.0f || SuppressionDurationSeconds <= 0.0f || !bCanSuppress)
	{
		if (bWasActive)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("SuppressionSupportEnd target=%s reason=CannotSuppress"),
				*TargetActor.GetName()));
		}
		SuppressionSupportEndTime = -1000.0f;
		return false;
	}

	if (LightCoverState != ECombatNPCLightCoverState::Inactive || TacticalMoveState != ECombatNPCTacticalMoveState::None)
	{
		if (bWasActive)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("SuppressionSupportEnd target=%s reason=AlreadyMoving"),
				*TargetActor.GetName()));
		}
		SuppressionSupportEndTime = -1000.0f;
		return false;
	}

	const int32 ActiveRepositioners = CountNearbyActiveSuppressionRepositioners(CombatCharacter, TargetActor);
	if (ActiveRepositioners <= 0)
	{
		return bWasActive;
	}

	const int32 ActiveSupporters = CountNearbyActiveSuppressionSupporters(CombatCharacter, TargetActor, CurrentTimeSeconds);
	if (!bWasActive && ActiveSupporters >= SuppressionMaxSupporters)
	{
		return false;
	}

	SuppressionSupportEndTime = FMath::Max(SuppressionSupportEndTime, CurrentTimeSeconds + SuppressionDurationSeconds);
	if (!bWasActive)
	{
		NextAttackAllowedTime = FMath::Min(NextAttackAllowedTime, CurrentTimeSeconds + 0.05f);
		LogInvestigationDebug(FString::Printf(
			TEXT("SuppressionSupportBegin target=%s repositioners=%d supporters=%d maxSupporters=%d radius=%.2f until=%.2f"),
			*TargetActor.GetName(),
			ActiveRepositioners,
			ActiveSupporters,
			SuppressionMaxSupporters,
			SuppressionSupportRadius,
			SuppressionSupportEndTime));
	}

	return true;
}

bool ACombatNPCController::IsSuppressionSupportActive(const float CurrentTimeSeconds) const
{
	return bUseSuppressionSupport && SuppressionSupportEndTime >= 0.0f && CurrentTimeSeconds <= SuppressionSupportEndTime;
}

void ACombatNPCController::ResetLightCoverState()
{
	LightCoverHideLocation = FVector::ZeroVector;
	LightCoverExposeLocation = FVector::ZeroVector;
	LightCoverStateEndTime = -1000.0f;
	LightCoverState = ECombatNPCLightCoverState::Inactive;
	ResetExposedCombatCoverState();
	bAttackWindowActive = false;
	bAutomaticBurstActive = false;
	AutomaticBurstEndTime = -1000.0f;
}

void ACombatNPCController::ResetExposedCombatCoverState()
{
	ExposedCombatCoverReadyTime = -1000.0f;
	ExposedLightCoverEndTime = -1000.0f;
	bExposedLightCoverActive = false;
}

void ACombatNPCController::ScheduleExposedCombatCover(const float CurrentTimeSeconds)
{
	ExposedCombatCoverReadyTime = CurrentTimeSeconds + ResolveExposedCombatCoverDelaySeconds();
}

void ACombatNPCController::ResetTacticalMoveState()
{
	TacticalMoveTarget = FVector::ZeroVector;
	TacticalMoveState = ECombatNPCTacticalMoveState::None;
	CombatRepositionReadyTime = -1000.0f;
	bAttackWindowActive = false;
	bAutomaticBurstActive = false;
	AutomaticBurstEndTime = -1000.0f;
}

bool ACombatNPCController::UpdateTacticalMoveBehavior(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const bool bWithinAttackRange,
	const bool bHasLineOfSight,
	const float DistanceToTarget,
	const float CurrentTimeSeconds)
{
	const float TacticalAcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, 115.0f);
	const bool bShouldProximityRetreat =
		bUseProximityRetreat &&
		bHasLineOfSight &&
		DistanceToTarget <= ProximityRetreatTriggerDistance;
	const bool bShouldTrackCombatReposition =
		bUseCombatReposition &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		bWithinAttackRange &&
		bHasLineOfSight;
	const bool bHasActiveTacticalMove = TacticalMoveState != ECombatNPCTacticalMoveState::None;
	if (bHasActiveTacticalMove)
	{
		if (bShouldProximityRetreat && TacticalMoveState != ECombatNPCTacticalMoveState::Retreating)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("TacticalMovePreemptedByProximityRetreat previousState=%s distance=%.2f trigger=%.2f"),
				*UEnum::GetValueAsString(TacticalMoveState),
				DistanceToTarget,
				ProximityRetreatTriggerDistance));
			StopMovement();
			ResetTacticalMoveState();
			return TryBeginProximityRetreat(CombatCharacter, TargetActor, DistanceToTarget, CurrentTimeSeconds);
		}

		SetFocus(&TargetActor, EAIFocusPriority::Gameplay);

		const bool bReachedTacticalTarget =
			FVector::Dist2D(CombatCharacter.GetActorLocation(), TacticalMoveTarget) <= TacticalAcceptanceRadius * 1.35f;
		if (bReachedTacticalTarget || GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			const ECombatNPCTacticalMoveState CompletedMoveState = TacticalMoveState;
			LogInvestigationDebug(FString::Printf(
				TEXT("TacticalMoveEnd state=%s reached=%d moveStatus=%s current=%s target=%s"),
				*UEnum::GetValueAsString(TacticalMoveState),
				bReachedTacticalTarget ? 1 : 0,
				*UEnum::GetValueAsString(GetMoveStatus()),
				*CombatCharacter.GetActorLocation().ToCompactString(),
				*TacticalMoveTarget.ToCompactString()));

			ResetTacticalMoveState();

			const float MoveCooldownSeconds = CompletedMoveState == ECombatNPCTacticalMoveState::Retreating
				? FMath::Max(0.0f, ProximityRetreatCooldownSeconds)
				: ResolveCombatRepositionCooldownSeconds();
			NextTacticalMoveAttemptTime = CurrentTimeSeconds + MoveCooldownSeconds;
			if (CompletedMoveState == ECombatNPCTacticalMoveState::Retreating)
			{
				NextProximityRetreatAttemptTime = NextTacticalMoveAttemptTime;
			}
			return true;
		}

		const bool bCanFireDuringReposition =
			TacticalMoveState == ECombatNPCTacticalMoveState::Repositioning &&
			bCombatRepositionFireWhileMoving &&
			bShouldTrackCombatReposition;
		const bool bCanFireDuringRetreat =
			TacticalMoveState == ECombatNPCTacticalMoveState::Retreating &&
			bProximityRetreatFireWhileMoving &&
			bFireAuthorized &&
			!bWarningAimOnly &&
			bWithinAttackRange &&
			bHasLineOfSight;
		if (bCanFireDuringReposition || bCanFireDuringRetreat)
		{
			UpdateAttackFireBehavior(CombatCharacter, CurrentTimeSeconds);
		}
		else
		{
			CombatCharacter.StopCombatFire();
			bAttackWindowActive = false;
			bAutomaticBurstActive = false;
			AutomaticBurstEndTime = -1000.0f;
		}

		return true;
	}

	if (!bHasLineOfSight)
	{
		CombatRepositionReadyTime = -1000.0f;
		return false;
	}

	if (bShouldProximityRetreat)
	{
		if (CurrentTimeSeconds < NextProximityRetreatAttemptTime)
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("TacticalMoveSkipped reason=ProximityRetreatCooldown retryAt=%.2f currentTime=%.2f distance=%.2f trigger=%.2f"),
				NextProximityRetreatAttemptTime,
				CurrentTimeSeconds,
				DistanceToTarget,
				ProximityRetreatTriggerDistance));
			return false;
		}

		return TryBeginProximityRetreat(CombatCharacter, TargetActor, DistanceToTarget, CurrentTimeSeconds);
	}

	if (!bShouldTrackCombatReposition)
	{
		CombatRepositionReadyTime = -1000.0f;
		return false;
	}

	if (CombatRepositionReadyTime < 0.0f)
	{
		CombatRepositionReadyTime = CurrentTimeSeconds + ResolveCombatRepositionDelaySeconds();
		LogInvestigationDebug(FString::Printf(
			TEXT("CombatRepositionScheduled readyAt=%.2f currentTime=%.2f delay=%.2f distance=%.2f preferred=%.2f-%.2f"),
			CombatRepositionReadyTime,
			CurrentTimeSeconds,
			FMath::Max(0.0f, CombatRepositionReadyTime - CurrentTimeSeconds),
			DistanceToTarget,
			CombatRepositionPreferredDistanceMin,
			CombatRepositionPreferredDistanceMax));
	}

	if (CurrentTimeSeconds < CombatRepositionReadyTime || CurrentTimeSeconds < NextTacticalMoveAttemptTime)
	{
		return false;
	}

	const int32 NearbyActiveRepositioners = CountNearbyActiveCombatRepositioners(CombatCharacter, TargetActor);
	if (bUseCombatRepositionGroupSpacing &&
		NearbyActiveRepositioners >= CombatRepositionMaxSimultaneousGroupMovers)
	{
		const float RetrySeconds = ResolveCombatRepositionGroupRetrySeconds();
		NextTacticalMoveAttemptTime = CurrentTimeSeconds + RetrySeconds;
		LogInvestigationDebug(FString::Printf(
			TEXT("CombatRepositionDeferred reason=GroupSpacing active=%d max=%d radius=%.2f retryAt=%.2f currentTime=%.2f"),
			NearbyActiveRepositioners,
			CombatRepositionMaxSimultaneousGroupMovers,
			CombatRepositionGroupRadius,
			NextTacticalMoveAttemptTime,
			CurrentTimeSeconds));
		return false;
	}

	return TryBeginCombatReposition(CombatCharacter, TargetActor, DistanceToTarget, CurrentTimeSeconds);
}

bool ACombatNPCController::TryBeginProximityRetreat(
	ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float DistanceToTarget,
	const float CurrentTimeSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavigationSystem)
	{
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const FVector TargetLocation = TargetActor.GetActorLocation();
	FVector AwayFromTarget = CurrentLocation - TargetLocation;
	AwayFromTarget.Z = 0.0f;
	if (AwayFromTarget.IsNearlyZero())
	{
		AwayFromTarget = -CombatCharacter.GetActorForwardVector();
		AwayFromTarget.Z = 0.0f;
	}
	AwayFromTarget = AwayFromTarget.GetSafeNormal();

	const FVector RightVector = FVector::CrossProduct(FVector::UpVector, AwayFromTarget).GetSafeNormal();
	const float DesiredDistanceAfterRetreat = ProximityRetreatTriggerDistance + FMath::Max(150.0f, ProximityRetreatMoveDistance * 0.35f);
	const float RequiredDistanceGain = FMath::Max(0.0f, DesiredDistanceAfterRetreat - DistanceToTarget);
	const float MoveDistance = FMath::Max(FMath::Max(100.0f, ProximityRetreatMoveDistance), RequiredDistanceGain);
	const float MinimumDistanceGain = FMath::Max(120.0f, ProximityRetreatTriggerDistance * 0.25f);

	for (int32 AttemptIndex = 0; AttemptIndex < 12; ++AttemptIndex)
	{
		const bool bUseStraightCandidate = AttemptIndex == 0;
		const float DistanceScale = bUseStraightCandidate ? 1.0f : FMath::FRandRange(0.9f, 1.2f);
		const float LateralOffset = bUseStraightCandidate ? 0.0f : FMath::FRandRange(-0.25f, 0.25f) * MoveDistance;
		const FVector RawCandidate = CurrentLocation + (AwayFromTarget * MoveDistance * DistanceScale) + (RightVector * LateralOffset);

		FNavLocation ProjectedLocation;
		if (!NavigationSystem->ProjectPointToNavigation(RawCandidate, ProjectedLocation))
		{
			continue;
		}

		if (FVector::Dist2D(ProjectedLocation.Location, TargetLocation) < FMath::Max(DistanceToTarget + MinimumDistanceGain, DesiredDistanceAfterRetreat))
		{
			continue;
		}

		if (FVector::Dist2D(ProjectedLocation.Location, TargetLocation) > AttackRange * 1.15f)
		{
			continue;
		}

		return RequestTacticalMove(
			CombatCharacter,
			ProjectedLocation.Location,
			ECombatNPCTacticalMoveState::Retreating,
			CurrentTimeSeconds,
			TEXT("ProximityRetreat"));
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("TacticalMoveNoUsableTarget reason=ProximityRetreat current=%s target=%s distance=%.2f trigger=%.2f moveDistance=%.2f"),
		*CurrentLocation.ToCompactString(),
		*TargetLocation.ToCompactString(),
		DistanceToTarget,
		ProximityRetreatTriggerDistance,
		MoveDistance));

	NextTacticalMoveAttemptTime = CurrentTimeSeconds + FMath::Max(0.2f, ProximityRetreatCooldownSeconds * 0.5f);
	NextProximityRetreatAttemptTime = NextTacticalMoveAttemptTime;
	return false;
}

bool ACombatNPCController::TryBeginCombatReposition(
	ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float DistanceToTarget,
	const float CurrentTimeSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavigationSystem)
	{
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const FVector TargetLocation = TargetActor.GetActorLocation();
	FVector ToTarget = TargetLocation - CurrentLocation;
	ToTarget.Z = 0.0f;
	if (ToTarget.IsNearlyZero())
	{
		return false;
	}

	ToTarget = ToTarget.GetSafeNormal();
	const FVector RightVector = FVector::CrossProduct(FVector::UpVector, ToTarget).GetSafeNormal();
	FVector CurrentFromTarget = CurrentLocation - TargetLocation;
	CurrentFromTarget.Z = 0.0f;
	if (CurrentFromTarget.IsNearlyZero())
	{
		CurrentFromTarget = -TargetActor.GetActorForwardVector();
		CurrentFromTarget.Z = 0.0f;
	}
	CurrentFromTarget = CurrentFromTarget.GetSafeNormal();

	const float SearchRadius = FMath::Max(CombatRepositionMinMoveDistance, CombatRepositionRadius);
	const float MinMoveDistance = FMath::Max(CombatRepositionMinMoveDistance, InvestigationAcceptanceRadius * 1.25f);
	const float MinMoveDistanceSquared = FMath::Square(MinMoveDistance);
	const float MaxMoveDistanceSquared = FMath::Square(FMath::Max(SearchRadius * 3.0f, MinMoveDistance + 250.0f));
	const float MinimumDesiredDistanceToTarget = bUseProximityRetreat ? ProximityRetreatTriggerDistance * 0.9f : 0.0f;
	const float MaxAllowedDistanceToTarget = FMath::Max(AttackRange, MinimumDesiredDistanceToTarget + 100.0f);
	const float PreferredDistanceMin = FMath::Min(
		FMath::Max(CombatRepositionPreferredDistanceMin, MinimumDesiredDistanceToTarget),
		MaxAllowedDistanceToTarget);
	const float PreferredDistanceMax = FMath::Min(
		FMath::Max(CombatRepositionPreferredDistanceMax, PreferredDistanceMin + 100.0f),
		MaxAllowedDistanceToTarget);
	const float PreferredDistanceCenter = (PreferredDistanceMin + PreferredDistanceMax) * 0.5f;
	const float CurrentDistanceToTarget = DistanceToTarget > 0.0f
		? DistanceToTarget
		: FVector::Dist2D(CurrentLocation, TargetLocation);
	const bool bNeedsBackAway = CurrentDistanceToTarget < PreferredDistanceMin;
	const bool bNeedsAdvance = bCombatRepositionCanAdvance && CurrentDistanceToTarget > PreferredDistanceMax;
	const float DesiredMoveDistance = FMath::Clamp(SearchRadius * 0.7f, MinMoveDistance, SearchRadius);

	FVector BestCandidate = FVector::ZeroVector;
	float BestCandidateScore = TNumericLimits<float>::Max();
	int32 BestCandidateSectorCrowding = 0;
	bool bHasUsableCandidate = false;

	const auto CountCandidateSectorCrowding = [this, &CombatCharacter, &TargetActor, &TargetLocation](const FVector& CandidateLocation)
	{
		if (!bUseCombatRepositionSectorBias || CombatRepositionSectorCrowdingAngleDegrees <= 0.0f)
		{
			return 0;
		}

		UWorld* CandidateWorld = GetWorld();
		if (!CandidateWorld)
		{
			return 0;
		}

		FVector CandidateDirection = CandidateLocation - TargetLocation;
		CandidateDirection.Z = 0.0f;
		if (CandidateDirection.IsNearlyZero())
		{
			return 0;
		}

		CandidateDirection = CandidateDirection.GetSafeNormal();
		const float CrowdingCosThreshold = FMath::Cos(FMath::DegreesToRadians(CombatRepositionSectorCrowdingAngleDegrees));
		int32 SectorCrowdingCount = 0;

		for (TActorIterator<ACombatNPCCharacter> It(CandidateWorld); It; ++It)
		{
			const ACombatNPCCharacter* OtherCharacter = *It;
			if (!IsValid(OtherCharacter) || OtherCharacter == &CombatCharacter || OtherCharacter->IsDead())
			{
				continue;
			}

			const ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
			if (!IsValid(OtherController) || OtherController->CurrentTargetActor.Get() != &TargetActor)
			{
				continue;
			}

			FVector OtherDirection = OtherCharacter->GetActorLocation() - TargetLocation;
			OtherDirection.Z = 0.0f;
			if (OtherDirection.IsNearlyZero())
			{
				continue;
			}

			OtherDirection = OtherDirection.GetSafeNormal();
			if (FVector::DotProduct(CandidateDirection, OtherDirection) >= CrowdingCosThreshold)
			{
				++SectorCrowdingCount;
			}
		}

		return SectorCrowdingCount;
	};

	for (int32 AttemptIndex = 0; AttemptIndex < 24; ++AttemptIndex)
	{
		FVector RawCandidate = FVector::ZeroVector;
		const bool bTrySectorCandidate = bUseCombatRepositionSectorBias && AttemptIndex < 14;
		if (bTrySectorCandidate)
		{
			const bool bUseForwardPressure =
				!bNeedsBackAway &&
				bCombatRepositionCanAdvance &&
				FMath::FRand() < CombatRepositionForwardPressureChance;
			const float SideSign = (AttemptIndex % 2) == 0 ? 1.0f : -1.0f;
			const float AngleMagnitude = bUseForwardPressure
				? FMath::FRandRange(0.0f, CombatRepositionFlankAngleMinDegrees * 0.55f)
				: FMath::FRandRange(CombatRepositionFlankAngleMinDegrees, CombatRepositionFlankAngleMaxDegrees);
			const float BackAwayDesiredMin = FMath::Min(
				FMath::Max(CurrentDistanceToTarget + 120.0f, PreferredDistanceMin),
				PreferredDistanceMax);
			const float DesiredDistance = bNeedsBackAway
				? FMath::FRandRange(BackAwayDesiredMin, PreferredDistanceMax)
				: FMath::FRandRange(PreferredDistanceMin, PreferredDistanceMax);
			const FVector CandidateDirection = CurrentFromTarget.RotateAngleAxis(SideSign * AngleMagnitude, FVector::UpVector).GetSafeNormal();
			RawCandidate = TargetLocation + (CandidateDirection * DesiredDistance);
		}
		else
		{
			const float BaseSideSign = (AttemptIndex % 2) == 0 ? 1.0f : -1.0f;
			const float SideSign = FMath::FRand() < 0.35f ? -BaseSideSign : BaseSideSign;
			const float LateralDistance = FMath::FRandRange(MinMoveDistance, SearchRadius);
			float ForwardDistance = FMath::FRandRange(-SearchRadius * 0.25f, SearchRadius * 0.25f);
			if (bNeedsBackAway)
			{
				ForwardDistance = -FMath::FRandRange(FMath::Max(100.0f, MinMoveDistance * 0.45f), SearchRadius * 0.85f);
			}
			else if (bNeedsAdvance)
			{
				ForwardDistance = FMath::FRandRange(FMath::Max(100.0f, MinMoveDistance * 0.45f), SearchRadius * 0.85f);
			}

			RawCandidate = CurrentLocation + (RightVector * SideSign * LateralDistance) + (ToTarget * ForwardDistance);
		}

		FNavLocation ProjectedLocation;
		if (!NavigationSystem->ProjectPointToNavigation(RawCandidate, ProjectedLocation))
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location) < MinMoveDistanceSquared)
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location) > MaxMoveDistanceSquared)
		{
			continue;
		}

		const float CandidateDistanceToTarget = FVector::Dist2D(ProjectedLocation.Location, TargetLocation);
		if (CandidateDistanceToTarget > AttackRange || CandidateDistanceToTarget < MinimumDesiredDistanceToTarget)
		{
			continue;
		}

		if (bNeedsBackAway && CandidateDistanceToTarget < CurrentDistanceToTarget + 80.0f)
		{
			continue;
		}

		if (bNeedsAdvance && CandidateDistanceToTarget > CurrentDistanceToTarget - 80.0f)
		{
			continue;
		}

		if (!HasLineOfSightToTargetFromPoint(ProjectedLocation.Location, TargetActor))
		{
			continue;
		}

		const float MoveDistance = FVector::Dist2D(CurrentLocation, ProjectedLocation.Location);
		const FVector MoveOffset = ProjectedLocation.Location - CurrentLocation;
		const float LateralComponent = FMath::Abs(FVector::DotProduct(MoveOffset, RightVector));
		const float DistanceBandPenalty = CandidateDistanceToTarget < PreferredDistanceMin
			? PreferredDistanceMin - CandidateDistanceToTarget
			: FMath::Max(0.0f, CandidateDistanceToTarget - PreferredDistanceMax);
		const float DistanceCenterPenalty = FMath::Abs(CandidateDistanceToTarget - PreferredDistanceCenter) * 0.12f;
		const float MoveDistancePenalty = FMath::Abs(MoveDistance - DesiredMoveDistance) * 0.15f;
		const float LateralBonus = FMath::Min(LateralComponent, SearchRadius) * 0.08f;
		const int32 SectorCrowdingCount = CountCandidateSectorCrowding(ProjectedLocation.Location);
		const float SectorCrowdingPenalty = static_cast<float>(SectorCrowdingCount) * CombatRepositionSectorCrowdingPenalty;
		const float CandidateScore = DistanceBandPenalty + DistanceCenterPenalty + MoveDistancePenalty + SectorCrowdingPenalty - LateralBonus;

		if (!bHasUsableCandidate || CandidateScore < BestCandidateScore)
		{
			bHasUsableCandidate = true;
			BestCandidate = ProjectedLocation.Location;
			BestCandidateScore = CandidateScore;
			BestCandidateSectorCrowding = SectorCrowdingCount;
		}
	}

	if (bHasUsableCandidate)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("CombatRepositionSelected target=%s moveTarget=%s score=%.2f sectorCrowding=%d sectorBias=%d"),
			*TargetActor.GetName(),
			*BestCandidate.ToCompactString(),
			BestCandidateScore,
			BestCandidateSectorCrowding,
			bUseCombatRepositionSectorBias ? 1 : 0));

		CombatRepositionReadyTime = -1000.0f;
		return RequestTacticalMove(
			CombatCharacter,
			BestCandidate,
			ECombatNPCTacticalMoveState::Repositioning,
			CurrentTimeSeconds,
			TEXT("CombatReposition"));
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("TacticalMoveNoUsableTarget reason=CombatReposition current=%s target=%s distance=%.2f radius=%.2f minMove=%.2f preferred=%.2f-%.2f needsBack=%d needsAdvance=%d"),
		*CurrentLocation.ToCompactString(),
		*TargetLocation.ToCompactString(),
		DistanceToTarget,
		SearchRadius,
		MinMoveDistance,
		PreferredDistanceMin,
		PreferredDistanceMax,
		bNeedsBackAway ? 1 : 0,
		bNeedsAdvance ? 1 : 0));

	CombatRepositionReadyTime = -1000.0f;
	NextTacticalMoveAttemptTime = CurrentTimeSeconds + ResolveCombatRepositionCooldownSeconds();
	return false;
}

bool ACombatNPCController::RequestTacticalMove(
	ACombatNPCCharacter& CombatCharacter,
	const FVector& MoveTarget,
	const ECombatNPCTacticalMoveState NewMoveState,
	const float CurrentTimeSeconds,
	const TCHAR* Reason)
{
	const float TacticalAcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, 115.0f);
	const bool bCanFireDuringMove =
		(NewMoveState == ECombatNPCTacticalMoveState::Repositioning && bCombatRepositionFireWhileMoving) ||
		(NewMoveState == ECombatNPCTacticalMoveState::Retreating && bProximityRetreatFireWhileMoving);
	if (NewMoveState == ECombatNPCTacticalMoveState::Retreating)
	{
		CombatCharacter.SnapCombatFacingToTarget();
	}

	if (!bCanFireDuringMove)
	{
		CombatCharacter.StopCombatFire();
		bAttackWindowActive = false;
		bAutomaticBurstActive = false;
		AutomaticBurstEndTime = -1000.0f;
	}
	SetFocalPoint(CombatCharacter.GetCombatAimLocation(), EAIFocusPriority::Gameplay);

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const FVector ToMoveTarget = MoveTarget - CurrentLocation;
	const FVector ToAimTarget = CombatCharacter.GetCombatAimLocation() - CurrentLocation;
	const UCharacterMovementComponent* CharacterMovementComponent = CombatCharacter.GetCharacterMovement();

	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		MoveTarget,
		TacticalAcceptanceRadius,
		true,
		true,
		true,
		true,
		nullptr,
		true);

	if (NewMoveState == ECombatNPCTacticalMoveState::Retreating)
	{
		CombatCharacter.SnapCombatFacingToTarget();
	}

	LogInvestigationDebug(FString::Printf(
		TEXT("TacticalMoveRequest reason=%s state=%s result=%s fireWhileMoving=%d orientToMove=%d useControllerDesired=%d actorYaw=%.2f controlYaw=%.2f moveYaw=%.2f aimYaw=%.2f current=%s moveTarget=%s"),
		Reason,
		*UEnum::GetValueAsString(NewMoveState),
		*UEnum::GetValueAsString(MoveRequestResult),
		bCanFireDuringMove ? 1 : 0,
		CharacterMovementComponent && CharacterMovementComponent->bOrientRotationToMovement ? 1 : 0,
		CharacterMovementComponent && CharacterMovementComponent->bUseControllerDesiredRotation ? 1 : 0,
		CombatCharacter.GetActorRotation().Yaw,
		GetControlRotation().Yaw,
		ToMoveTarget.IsNearlyZero() ? CombatCharacter.GetActorRotation().Yaw : ToMoveTarget.Rotation().Yaw,
		ToAimTarget.IsNearlyZero() ? CombatCharacter.GetActorRotation().Yaw : ToAimTarget.Rotation().Yaw,
		*CurrentLocation.ToCompactString(),
		*MoveTarget.ToCompactString()));

	if (MoveRequestResult == EPathFollowingRequestResult::Failed)
	{
		ResetTacticalMoveState();
		NextTacticalMoveAttemptTime = CurrentTimeSeconds + FMath::Max(0.2f, MoveRequestIntervalSeconds);
		if (NewMoveState == ECombatNPCTacticalMoveState::Retreating)
		{
			NextProximityRetreatAttemptTime = NextTacticalMoveAttemptTime;
		}
		return false;
	}

	if (MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		ResetTacticalMoveState();
		NextTacticalMoveAttemptTime = CurrentTimeSeconds + ResolveCombatRepositionCooldownSeconds();
		if (NewMoveState == ECombatNPCTacticalMoveState::Retreating)
		{
			NextProximityRetreatAttemptTime = NextTacticalMoveAttemptTime;
		}
		return false;
	}

	TacticalMoveTarget = MoveTarget;
	TacticalMoveState = NewMoveState;
	CombatRepositionReadyTime = -1000.0f;
	return true;
}

int32 ACombatNPCController::CountNearbyActiveCombatRepositioners(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor) const
{
	if (!bUseCombatRepositionGroupSpacing || CombatRepositionGroupRadius <= 0.0f)
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const float GroupRadiusSquared = FMath::Square(CombatRepositionGroupRadius);
	int32 ActiveRepositionerCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		const ACombatNPCCharacter* OtherCharacter = *It;
		if (!IsValid(OtherCharacter) || OtherCharacter == &CombatCharacter || OtherCharacter->IsDead())
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, OtherCharacter->GetActorLocation()) > GroupRadiusSquared)
		{
			continue;
		}

		const ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
		if (!IsValid(OtherController) ||
			OtherController->CurrentTargetActor.Get() != &TargetActor ||
			OtherController->TacticalMoveState != ECombatNPCTacticalMoveState::Repositioning)
		{
			continue;
		}

		++ActiveRepositionerCount;
	}

	return ActiveRepositionerCount;
}

int32 ACombatNPCController::CountNearbyActiveSuppressionRepositioners(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor) const
{
	if (!bUseSuppressionSupport || SuppressionSupportRadius <= 0.0f)
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const float SupportRadiusSquared = FMath::Square(SuppressionSupportRadius);
	int32 ActiveRepositionerCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		const ACombatNPCCharacter* OtherCharacter = *It;
		if (!IsValid(OtherCharacter) || OtherCharacter == &CombatCharacter || OtherCharacter->IsDead())
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, OtherCharacter->GetActorLocation()) > SupportRadiusSquared)
		{
			continue;
		}

		const ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
		if (!IsValid(OtherController) ||
			OtherController->CurrentTargetActor.Get() != &TargetActor ||
			OtherController->TacticalMoveState != ECombatNPCTacticalMoveState::Repositioning)
		{
			continue;
		}

		++ActiveRepositionerCount;
	}

	return ActiveRepositionerCount;
}

int32 ACombatNPCController::CountNearbyActiveSuppressionSupporters(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float CurrentTimeSeconds) const
{
	if (!bUseSuppressionSupport || SuppressionSupportRadius <= 0.0f)
	{
		return 0;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const float SupportRadiusSquared = FMath::Square(SuppressionSupportRadius);
	int32 ActiveSupporterCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		const ACombatNPCCharacter* OtherCharacter = *It;
		if (!IsValid(OtherCharacter) || OtherCharacter == &CombatCharacter || OtherCharacter->IsDead())
		{
			continue;
		}

		if (FVector::DistSquared2D(CurrentLocation, OtherCharacter->GetActorLocation()) > SupportRadiusSquared)
		{
			continue;
		}

		const ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
		if (!IsValid(OtherController) ||
			OtherController->CurrentTargetActor.Get() != &TargetActor ||
			!OtherController->IsSuppressionSupportActive(CurrentTimeSeconds))
		{
			continue;
		}

		++ActiveSupporterCount;
	}

	return ActiveSupporterCount;
}

bool ACombatNPCController::UpdateLightCoverBehavior(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const bool bWithinAttackRange,
	const bool bHasLineOfSight,
	const float CurrentTimeSeconds)
{
	const bool bCanUseLightCover =
		bUseLightCover &&
		bHasSeenCurrentTarget &&
		bHasLastKnownTargetLocation;
	const bool bShouldContinueForcedLightCover =
		bForcedLightCoverActive &&
		CurrentTimeSeconds <= ForcedLightCoverEndTime;
	const bool bShouldTrackExposedCombatCover =
		bCanUseLightCover &&
		bUseExposedCombatCover &&
		bFireAuthorized &&
		!bWarningAimOnly &&
		bWithinAttackRange &&
		bHasLineOfSight;

	if (LightCoverState == ECombatNPCLightCoverState::Inactive)
	{
		if (bShouldTrackExposedCombatCover)
		{
			if (ExposedCombatCoverReadyTime < 0.0f)
			{
				ScheduleExposedCombatCover(CurrentTimeSeconds);
				LogInvestigationDebug(FString::Printf(
					TEXT("ExposedCoverTimerBegin readyAt=%.2f currentTime=%.2f"),
					ExposedCombatCoverReadyTime,
					CurrentTimeSeconds));
			}
		}
		else
		{
			ExposedCombatCoverReadyTime = -1000.0f;
		}
	}

	const bool bShouldBeginExposedLightCover =
		bShouldTrackExposedCombatCover &&
		ExposedCombatCoverReadyTime >= 0.0f &&
		CurrentTimeSeconds >= ExposedCombatCoverReadyTime;
	const bool bShouldContinueExposedLightCover =
		bExposedLightCoverActive &&
		CurrentTimeSeconds <= ExposedLightCoverEndTime &&
		bWithinAttackRange;

	if (LightCoverState == ECombatNPCLightCoverState::Inactive)
	{
		if (!bCanUseLightCover ||
			CurrentTimeSeconds < NextLightCoverAttemptTime ||
			TacticalMoveState == ECombatNPCTacticalMoveState::Retreating)
		{
			return false;
		}

		if (bShouldContinueForcedLightCover)
		{
			ResetExposedCombatCoverState();
			return TryBeginLightCover(CombatCharacter, TargetActor, CurrentTimeSeconds);
		}

		if (!bShouldBeginExposedLightCover)
		{
			return false;
		}

		bExposedLightCoverActive = true;
		ExposedLightCoverEndTime = CurrentTimeSeconds + FMath::Max(0.0f, ExposedCombatCoverDurationSeconds);
		if (TryBeginLightCover(CombatCharacter, TargetActor, CurrentTimeSeconds))
		{
			LogInvestigationDebug(FString::Printf(
				TEXT("ExposedCoverBegin coverUntil=%.2f currentTime=%.2f"),
				ExposedLightCoverEndTime,
				CurrentTimeSeconds));
			return true;
		}

		ResetExposedCombatCoverState();
		ScheduleExposedCombatCover(CurrentTimeSeconds);
		return false;
	}

	if (!bCanUseLightCover || (!bShouldContinueForcedLightCover && !bShouldContinueExposedLightCover))
	{
		CombatCharacter.StopCombatFire();
		ResetLightCoverState();
		NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
		if (!bShouldContinueForcedLightCover)
		{
			bForcedLightCoverActive = false;
			ForcedLightCoverEndTime = -1000.0f;
		}
		return false;
	}

	SetFocalPoint(CombatCharacter.GetCombatAimLocation(), EAIFocusPriority::Gameplay);

	const float LightCoverAcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, 85.0f);
	const float ArriveDistanceTolerance = LightCoverAcceptanceRadius * 1.5f;
	const bool bReachedHideLocation =
		FVector::Dist2D(CombatCharacter.GetActorLocation(), LightCoverHideLocation) <= ArriveDistanceTolerance;
	const bool bReachedExposeLocation =
		FVector::Dist2D(CombatCharacter.GetActorLocation(), LightCoverExposeLocation) <= ArriveDistanceTolerance;

	switch (LightCoverState)
	{
	case ECombatNPCLightCoverState::MovingToHide:
		CombatCharacter.StopCombatFire();
		if (bReachedHideLocation)
		{
			StopMovement();
			LightCoverState = ECombatNPCLightCoverState::Hiding;
			LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverHideDurationSeconds();
			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverHideBegin hide=%s waitUntil=%.2f"),
				*LightCoverHideLocation.ToCompactString(),
				LightCoverStateEndTime));
		}
		else if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			LogInvestigationDebug(TEXT("LightCoverMoveToHideAborted"));
			ResetLightCoverState();
			NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
			return false;
		}
		return true;

	case ECombatNPCLightCoverState::Hiding:
		CombatCharacter.StopCombatFire();
		if (CurrentTimeSeconds < LightCoverStateEndTime)
		{
			return true;
		}

		{
			const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
				LightCoverExposeLocation,
				LightCoverAcceptanceRadius,
				true,
				true,
				true,
				true,
				nullptr,
				true);

			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverExposeMove result=%s hide=%s expose=%s"),
				*UEnum::GetValueAsString(MoveRequestResult),
				*LightCoverHideLocation.ToCompactString(),
				*LightCoverExposeLocation.ToCompactString()));

			if (MoveRequestResult == EPathFollowingRequestResult::Failed)
			{
				ResetLightCoverState();
				NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
				return false;
			}

			if (MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
			{
				StopMovement();
				LightCoverState = ECombatNPCLightCoverState::Exposing;
				LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverExposeDurationSeconds();
				bAttackWindowActive = false;
				bAutomaticBurstActive = false;
				NextAttackAllowedTime = CurrentTimeSeconds;
				AttackWindowStartTime = CurrentTimeSeconds;
				LogInvestigationDebug(FString::Printf(
					TEXT("LightCoverExposeBegin expose=%s fireUntil=%.2f"),
					*LightCoverExposeLocation.ToCompactString(),
					LightCoverStateEndTime));
			}
			else
			{
				LightCoverState = ECombatNPCLightCoverState::MovingToExpose;
			}
		}

		return true;

	case ECombatNPCLightCoverState::MovingToExpose:
		CombatCharacter.StopCombatFire();
		if (bReachedExposeLocation)
		{
			StopMovement();
			LightCoverState = ECombatNPCLightCoverState::Exposing;
			LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverExposeDurationSeconds();
			bAttackWindowActive = false;
			bAutomaticBurstActive = false;
			NextAttackAllowedTime = CurrentTimeSeconds;
			AttackWindowStartTime = CurrentTimeSeconds;
			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverExposeBegin expose=%s fireUntil=%.2f"),
				*LightCoverExposeLocation.ToCompactString(),
				LightCoverStateEndTime));
		}
		else if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			LogInvestigationDebug(TEXT("LightCoverMoveToExposeAborted"));
			ResetLightCoverState();
			NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
			return false;
		}
		return true;

	case ECombatNPCLightCoverState::Exposing:
		StopMovement();
		if (!bHasLineOfSight)
		{
			CombatCharacter.StopCombatFire();
			const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
				LightCoverHideLocation,
				LightCoverAcceptanceRadius,
				true,
				true,
				true,
				true,
				nullptr,
				true);

			if (MoveRequestResult == EPathFollowingRequestResult::Failed)
			{
				ResetLightCoverState();
				NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
				return false;
			}

			LightCoverState =
				MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal
					? ECombatNPCLightCoverState::Hiding
					: ECombatNPCLightCoverState::ReturningToHide;

			if (LightCoverState == ECombatNPCLightCoverState::Hiding)
			{
				StopMovement();
				LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverHideDurationSeconds();
			}

			return true;
		}

		if (bWithinAttackRange)
		{
			UpdateAttackFireBehavior(CombatCharacter, CurrentTimeSeconds);
		}
		else
		{
			CombatCharacter.StopCombatFire();
		}

		if (CurrentTimeSeconds >= LightCoverStateEndTime)
		{
			CombatCharacter.StopCombatFire();
			const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
				LightCoverHideLocation,
				LightCoverAcceptanceRadius,
				true,
				true,
				true,
				true,
				nullptr,
				true);

			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverReturnMove result=%s hide=%s"),
				*UEnum::GetValueAsString(MoveRequestResult),
				*LightCoverHideLocation.ToCompactString()));

			if (MoveRequestResult == EPathFollowingRequestResult::Failed)
			{
				ResetLightCoverState();
				NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
				return false;
			}

			if (MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
			{
				StopMovement();
				LightCoverState = ECombatNPCLightCoverState::Hiding;
				LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverHideDurationSeconds();
			}
			else
			{
				LightCoverState = ECombatNPCLightCoverState::ReturningToHide;
			}
		}
		return true;

	case ECombatNPCLightCoverState::ReturningToHide:
		CombatCharacter.StopCombatFire();
		if (bReachedHideLocation)
		{
			StopMovement();
			LightCoverState = ECombatNPCLightCoverState::Hiding;
			LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverHideDurationSeconds();
			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverHideBegin hide=%s waitUntil=%.2f"),
				*LightCoverHideLocation.ToCompactString(),
				LightCoverStateEndTime));
		}
		else if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			LogInvestigationDebug(TEXT("LightCoverReturnToHideAborted"));
			ResetLightCoverState();
			NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
			return false;
		}
		return true;

	case ECombatNPCLightCoverState::Inactive:
	default:
		break;
	}

	return false;
}

bool ACombatNPCController::TryBeginLightCover(
	ACombatNPCCharacter& CombatCharacter,
	AActor& TargetActor,
	const float CurrentTimeSeconds)
{
	FVector CandidateHideLocation = FVector::ZeroVector;
	FVector CandidateExposeLocation = FVector::ZeroVector;
	if (!FindLightCoverPlan(CombatCharacter, TargetActor, CandidateHideLocation, CandidateExposeLocation))
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("LightCoverNoPlan current=%s target=%s"),
			*CombatCharacter.GetActorLocation().ToCompactString(),
			*TargetActor.GetActorLocation().ToCompactString()));
		NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
		return false;
	}

	LightCoverHideLocation = CandidateHideLocation;
	LightCoverExposeLocation = CandidateExposeLocation;
	LightCoverStateEndTime = -1000.0f;
	LightCoverState = ECombatNPCLightCoverState::MovingToHide;
	ResetTacticalMoveState();
	bAttackWindowActive = false;
	bAutomaticBurstActive = false;
	CombatCharacter.StopCombatFire();

	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		LightCoverHideLocation,
		FMath::Max(InvestigationAcceptanceRadius, 85.0f),
		true,
		true,
		true,
		true,
		nullptr,
		true);

	LogInvestigationDebug(FString::Printf(
		TEXT("LightCoverBegin result=%s hide=%s expose=%s"),
		*UEnum::GetValueAsString(MoveRequestResult),
		*LightCoverHideLocation.ToCompactString(),
		*LightCoverExposeLocation.ToCompactString()));

	if (MoveRequestResult == EPathFollowingRequestResult::Failed)
	{
		ResetLightCoverState();
		NextLightCoverAttemptTime = CurrentTimeSeconds + ResolveLightCoverReuseCooldownSeconds();
		return false;
	}

	if (MoveRequestResult == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		StopMovement();
		LightCoverState = ECombatNPCLightCoverState::Hiding;
		LightCoverStateEndTime = CurrentTimeSeconds + ResolveLightCoverHideDurationSeconds();
	}

	return true;
}

bool ACombatNPCController::FindLightCoverPlan(
	ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	FVector& OutHideLocation,
	FVector& OutExposeLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavigationSystem)
	{
		return false;
	}

	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	const FVector TargetLocation = CombatCharacter.GetCombatAimLocation();
	const float MaxExposeDistanceToTarget = FMath::Max(AttackRange * 1.08f, FVector::Dist2D(CurrentLocation, TargetLocation) + 150.0f);
	const float ConfiguredSearchRadius = FMath::Max(0.0f, LightCoverSearchRadius);
	if (ConfiguredSearchRadius <= 0.0f)
	{
		return false;
	}

	const float MinMoveDistance = FMath::Max(85.0f, LightCoverMinMoveDistance);
	const float SearchRadius = FMath::Max(ConfiguredSearchRadius, MinMoveDistance);
	const float MinMoveDistanceSquared = FMath::Square(MinMoveDistance);
	const float MaxMoveDistanceSquared = FMath::Square(FMath::Max(SearchRadius * 1.35f, MinMoveDistance + 180.0f));
	const float ExposeDistanceMinSquared = FMath::Square(FMath::Max(0.0f, LightCoverExposeDistanceMinCm));
	const float LightCoverAcceptanceRadius = FMath::Max(InvestigationAcceptanceRadius, 85.0f);
	const FVector PathStartLocation = CombatCharacter.GetNavAgentLocation();
	const float CurrentDistanceToTarget = FVector::Dist2D(CurrentLocation, TargetLocation);

	FVector ToTarget = TargetLocation - CurrentLocation;
	ToTarget.Z = 0.0f;
	if (ToTarget.IsNearlyZero())
	{
		ToTarget = CombatCharacter.GetActorForwardVector();
		ToTarget.Z = 0.0f;
	}
	ToTarget = ToTarget.GetSafeNormal();
	const FVector AwayFromTarget = -ToTarget;

	FVector BestHideLocation = FVector::ZeroVector;
	FVector BestExposeLocation = FVector::ZeroVector;
	float BestScore = TNumericLimits<float>::Max();
	bool bHasBestPlan = false;

	const auto HasCompletePath = [World, &CombatCharacter, LightCoverAcceptanceRadius](const FVector& FromLocation, const FVector& ToLocation)
	{
		UNavigationPath* NavigationPath = UNavigationSystemV1::FindPathToLocationSynchronously(
			World,
			FromLocation,
			ToLocation,
			&CombatCharacter);
		const bool bHasPath = NavigationPath && NavigationPath->IsValid() && NavigationPath->PathPoints.Num() > 0;
		const bool bEndsNearTarget = bHasPath &&
			FVector::Dist2D(NavigationPath->PathPoints.Last(), ToLocation) <= LightCoverAcceptanceRadius + 65.0f;
		return bHasPath && !NavigationPath->IsPartial() && bEndsNearTarget;
	};

	const auto TryResolveExposeLocation =
		[&](const FVector& HideLocation, FVector& OutCandidateExposeLocation, float& OutExposeScore)
	{
		FVector HideToTarget = TargetLocation - HideLocation;
		HideToTarget.Z = 0.0f;
		if (HideToTarget.IsNearlyZero())
		{
			return false;
		}
		HideToTarget = HideToTarget.GetSafeNormal();

		const float ExposeDistanceMin = FMath::Max(0.0f, LightCoverExposeDistanceMinCm);
		const float ExposeDistanceMax = FMath::Max(ExposeDistanceMin + 25.0f, LightCoverExposeDistanceMaxCm);
		const float ExposeDistances[] =
		{
			ExposeDistanceMin,
			(ExposeDistanceMin + ExposeDistanceMax) * 0.5f,
			ExposeDistanceMax
		};
		const float ExposeAnglesDegrees[] = { 0.0f, -32.0f, 32.0f, -64.0f, 64.0f, -96.0f, 96.0f, -128.0f, 128.0f };

		FVector BestLocalExposeLocation = FVector::ZeroVector;
		float BestLocalScore = TNumericLimits<float>::Max();
		bool bHasLocalExpose = false;

		for (const float ExposeDistance : ExposeDistances)
		{
			if (ExposeDistance <= 0.0f)
			{
				continue;
			}

			for (const float ExposeAngleDegrees : ExposeAnglesDegrees)
			{
				const FVector ExposeDirection = HideToTarget.RotateAngleAxis(ExposeAngleDegrees, FVector::UpVector).GetSafeNormal();
				const FVector RawExposeLocation = HideLocation + (ExposeDirection * ExposeDistance);

				FNavLocation ProjectedExposeLocation;
				if (!NavigationSystem->ProjectPointToNavigation(RawExposeLocation, ProjectedExposeLocation))
				{
					continue;
				}

				if (FVector::DistSquared2D(HideLocation, ProjectedExposeLocation.Location) < ExposeDistanceMinSquared)
				{
					continue;
				}

				if (!HasLineOfSightToTargetFromPoint(ProjectedExposeLocation.Location, TargetActor))
				{
					continue;
				}

				if (FVector::Dist2D(ProjectedExposeLocation.Location, TargetLocation) > MaxExposeDistanceToTarget)
				{
					continue;
				}

				if (!HasCompletePath(HideLocation, ProjectedExposeLocation.Location))
				{
					continue;
				}

				const float ExposeMoveDistance = FVector::Dist2D(HideLocation, ProjectedExposeLocation.Location);
				const float ExposeDistanceToTarget = FVector::Dist2D(ProjectedExposeLocation.Location, TargetLocation);
				const float ExposeScore =
					FMath::Abs(ExposeMoveDistance - ExposeDistanceMax) * 0.35f +
					FMath::Abs(ExposeDistanceToTarget - CurrentDistanceToTarget) * 0.08f;

				if (!bHasLocalExpose || ExposeScore < BestLocalScore)
				{
					bHasLocalExpose = true;
					BestLocalExposeLocation = ProjectedExposeLocation.Location;
					BestLocalScore = ExposeScore;
				}
			}
		}

		if (!bHasLocalExpose)
		{
			return false;
		}

		OutCandidateExposeLocation = BestLocalExposeLocation;
		OutExposeScore = BestLocalScore;
		return true;
	};

	const auto TryEvaluateHideLocation = [&](const FVector& RawHideLocation, const TCHAR* SourceName)
	{
		FNavLocation ProjectedHideLocation;
		if (!NavigationSystem->ProjectPointToNavigation(RawHideLocation, ProjectedHideLocation))
		{
			return;
		}

		const float HideMoveDistanceSquared = FVector::DistSquared2D(CurrentLocation, ProjectedHideLocation.Location);
		if (HideMoveDistanceSquared < MinMoveDistanceSquared || HideMoveDistanceSquared > MaxMoveDistanceSquared)
		{
			return;
		}

		if (HasLineOfSightToTargetFromPoint(ProjectedHideLocation.Location, TargetActor))
		{
			return;
		}

		if (!HasCompletePath(PathStartLocation, ProjectedHideLocation.Location))
		{
			return;
		}

		FVector CandidateExposeLocation = FVector::ZeroVector;
		float ExposeScore = 0.0f;
		if (!TryResolveExposeLocation(ProjectedHideLocation.Location, CandidateExposeLocation, ExposeScore))
		{
			return;
		}

		const float HideMoveDistance = FMath::Sqrt(HideMoveDistanceSquared);
		const float HideDistanceToTarget = FVector::Dist2D(ProjectedHideLocation.Location, TargetLocation);
		const float DistanceBandPenalty = FMath::Abs(HideDistanceToTarget - CurrentDistanceToTarget) * 0.18f;
		const float OverRangePenalty = FMath::Max(0.0f, HideDistanceToTarget - AttackRange) * 0.35f;
		const float Score = HideMoveDistance + DistanceBandPenalty + OverRangePenalty + ExposeScore;

		if (!bHasBestPlan || Score < BestScore)
		{
			bHasBestPlan = true;
			BestScore = Score;
			BestHideLocation = ProjectedHideLocation.Location;
			BestExposeLocation = CandidateExposeLocation;
			LogInvestigationDebug(FString::Printf(
				TEXT("LightCoverCandidateAccepted source=%s score=%.2f hide=%s expose=%s"),
				SourceName,
				Score,
				*BestHideLocation.ToCompactString(),
				*BestExposeLocation.ToCompactString()));
		}
	};

	const float HideDistances[] =
	{
		FMath::Clamp(MinMoveDistance, 85.0f, SearchRadius),
		FMath::Clamp(FMath::Max(MinMoveDistance + 80.0f, SearchRadius * 0.35f), 85.0f, SearchRadius),
		FMath::Clamp(FMath::Max(MinMoveDistance + 160.0f, SearchRadius * 0.6f), 85.0f, SearchRadius),
		FMath::Clamp(SearchRadius, 85.0f, SearchRadius)
	};
	const float HideAnglesDegrees[] = { 0.0f, -35.0f, 35.0f, -70.0f, 70.0f, -110.0f, 110.0f, -145.0f, 145.0f, 180.0f };

	for (const float HideDistance : HideDistances)
	{
		if (HideDistance <= 0.0f)
		{
			continue;
		}

		for (const float HideAngleDegrees : HideAnglesDegrees)
		{
			const FVector HideDirection = AwayFromTarget.RotateAngleAxis(HideAngleDegrees, FVector::UpVector).GetSafeNormal();
			TryEvaluateHideLocation(CurrentLocation + (HideDirection * HideDistance), TEXT("Deterministic"));
		}
	}

	for (int32 HideAttemptIndex = 0; HideAttemptIndex < 12; ++HideAttemptIndex)
	{
		FNavLocation RandomHideLocation;
		if (NavigationSystem->GetRandomReachablePointInRadius(CurrentLocation, SearchRadius, RandomHideLocation))
		{
			TryEvaluateHideLocation(RandomHideLocation.Location, TEXT("RandomReachable"));
		}
	}

	if (bHasBestPlan)
	{
		OutHideLocation = BestHideLocation;
		OutExposeLocation = BestExposeLocation;
		LogInvestigationDebug(FString::Printf(
			TEXT("LightCoverPlanSelected score=%.2f hide=%s expose=%s minMove=%.2f searchRadius=%.2f"),
			BestScore,
			*OutHideLocation.ToCompactString(),
			*OutExposeLocation.ToCompactString(),
			MinMoveDistance,
			SearchRadius));
		return true;
	}

	return false;
}

bool ACombatNPCController::HasLineOfSightToTargetFromPoint(const FVector& SourceLocation, const AActor& TargetActor) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	FVector TraceEnd = TargetActor.GetActorLocation();
	if (const APawn* TargetPawn = Cast<APawn>(&TargetActor))
	{
		TraceEnd = TargetPawn->GetPawnViewLocation();
	}

	const FVector TraceStart = SourceLocation + FVector(0.0f, 0.0f, 64.0f);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatNPCLightCoverLOS), true);
	if (const APawn* ControlledPawn = GetPawn())
	{
		QueryParams.AddIgnoredActor(ControlledPawn);
	}

	FHitResult HitResult;
	if (!World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return true;
	}

	const AActor* HitActor = HitResult.GetActor();
	return IsValid(HitActor) &&
		(HitActor == &TargetActor || HitActor->IsOwnedBy(&TargetActor) || TargetActor.IsOwnedBy(HitActor));
}

float ACombatNPCController::ResolveLightCoverHideDurationSeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, LightCoverHideDurationMinSeconds),
		FMath::Max(FMath::Max(0.0f, LightCoverHideDurationMinSeconds), LightCoverHideDurationMaxSeconds));
}

float ACombatNPCController::ResolveLightCoverExposeDurationSeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, LightCoverExposeDurationMinSeconds),
		FMath::Max(FMath::Max(0.0f, LightCoverExposeDurationMinSeconds), LightCoverExposeDurationMaxSeconds));
}

float ACombatNPCController::ResolveLightCoverReuseCooldownSeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, LightCoverReuseCooldownMinSeconds),
		FMath::Max(FMath::Max(0.0f, LightCoverReuseCooldownMinSeconds), LightCoverReuseCooldownMaxSeconds));
}

float ACombatNPCController::ResolveExposedCombatCoverDelaySeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, ExposedCombatCoverDelayMinSeconds),
		FMath::Max(FMath::Max(0.0f, ExposedCombatCoverDelayMinSeconds), ExposedCombatCoverDelayMaxSeconds));
}

float ACombatNPCController::ResolveCombatRepositionDelaySeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, CombatRepositionDelayMinSeconds),
		FMath::Max(FMath::Max(0.0f, CombatRepositionDelayMinSeconds), CombatRepositionDelayMaxSeconds));
}

float ACombatNPCController::ResolveCombatRepositionCooldownSeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, CombatRepositionCooldownMinSeconds),
		FMath::Max(FMath::Max(0.0f, CombatRepositionCooldownMinSeconds), CombatRepositionCooldownMaxSeconds));
}

float ACombatNPCController::ResolveCombatRepositionGroupRetrySeconds() const
{
	return FMath::FRandRange(
		FMath::Max(0.0f, CombatRepositionGroupRetryMinSeconds),
		FMath::Max(FMath::Max(0.0f, CombatRepositionGroupRetryMinSeconds), CombatRepositionGroupRetryMaxSeconds));
}

FString ACombatNPCController::BuildCombatTraceFilePath() const
{
	return FPaths::ConvertRelativePathToFull(
		FPaths::Combine(
			FPaths::ProjectSavedDir(),
			TEXT("AI"),
			TEXT("CombatNPC"),
			FString::Printf(TEXT("combat_npc_%s.log"), *WorldTypeToString(GetWorld()))));
}

void ACombatNPCController::AppendCombatTraceLine(const FString& Line) const
{
	(void)Line;
}

FString ACombatNPCController::BuildTrailHuntTraceFilePath() const
{
	return FPaths::ConvertRelativePathToFull(
		FPaths::Combine(
			FPaths::ProjectSavedDir(),
			TEXT("AI"),
			TEXT("CombatTrail"),
			FString::Printf(TEXT("trail_hunt_%s.log"), *WorldTypeToString(GetWorld()))));
}

void ACombatNPCController::AppendTrailHuntTraceLine(const FString& Line) const
{
	(void)Line;
}

void ACombatNPCController::LogTrailHuntTrace(const FString& Message) const
{
	if (CVarCombatTrailFileLog.GetValueOnGameThread() == 0)
	{
		return;
	}

	const ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	const AActor* TargetActor = CurrentTargetActor.Get();
	const UWorld* World = GetWorld();
	const float WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const FString TraceLine = FString::Printf(
		TEXT("[%.2f] npc=%s target=%s npcLoc=%s moveStatus=%s | %s\n"),
		WorldTimeSeconds,
		IsValid(CombatCharacter) ? *CombatCharacter->GetName() : TEXT("None"),
		IsValid(TargetActor) ? *TargetActor->GetName() : TEXT("None"),
		IsValid(CombatCharacter) ? *CombatCharacter->GetActorLocation().ToCompactString() : TEXT("None"),
		*UEnum::GetValueAsString(GetMoveStatus()),
		*Message);

	AppendTrailHuntTraceLine(TraceLine);
}

bool ACombatNPCController::HasFreshTargetTrail(const AActor& TargetActor) const
{
	if (bHasTrailHuntMoveTarget)
	{
		return true;
	}

	const UWorld* World = GetWorld();
	const UCombatTargetTrailSubsystem* TrailSubsystem = World ? World->GetSubsystem<UCombatTargetTrailSubsystem>() : nullptr;
	if (!TrailSubsystem)
	{
		return false;
	}

	FCombatTargetTrailDebugInfo TrailInfo;
	return TrailSubsystem->GetTrailDebugInfo(&TargetActor, TargetTrailHuntMaxAgeSeconds, TrailInfo) &&
		TrailInfo.FreshPointCount > 0;
}

bool ACombatNPCController::HasCombatLineOfSightToTarget(const ACombatNPCCharacter& CombatCharacter, const AActor& TargetActor) const
{
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const FVector ObserverLocation = CombatCharacter.GetPawnViewLocation();
	const FVector TargetLocation = TargetActor.GetActorLocation();
	const float MoveToleranceSq = FMath::Square(CombatLineOfSightCacheMoveToleranceCm);

	if (CachedLineOfSightTargetActor.Get() == &TargetActor &&
		CurrentTimeSeconds < CachedLineOfSightExpireTimeSeconds &&
		FVector::DistSquared(ObserverLocation, CachedLineOfSightObserverLocation) <= MoveToleranceSq &&
		FVector::DistSquared(TargetLocation, CachedLineOfSightTargetLocation) <= MoveToleranceSq)
	{
		return bCachedLineOfSightResult;
	}

	auto StoreLineOfSightResult = [&](const bool bResult)
	{
		CachedLineOfSightTargetActor = &TargetActor;
		CachedLineOfSightObserverLocation = ObserverLocation;
		CachedLineOfSightTargetLocation = TargetLocation;
		CachedLineOfSightExpireTimeSeconds = CurrentTimeSeconds + CombatLineOfSightCacheIntervalSeconds;
		bCachedLineOfSightResult = bResult;
		return bResult;
	};

	if (LineOfSightTo(&TargetActor))
	{
		return StoreLineOfSightResult(true);
	}

	const FVector ActorLocation = TargetLocation;
	const FVector TargetViewLocation = [&TargetActor, &ActorLocation]()
	{
		if (const APawn* TargetPawn = Cast<APawn>(&TargetActor))
		{
			return TargetPawn->GetPawnViewLocation();
		}
		return ActorLocation + FVector(0.0f, 0.0f, 90.0f);
	}();

	const FVector TraceStarts[] =
	{
		CombatCharacter.GetPawnViewLocation(),
		CombatCharacter.GetActorLocation() + FVector(0.0f, 0.0f, 90.0f)
	};
	const FVector TraceEnds[] =
	{
		TargetViewLocation,
		ActorLocation + FVector(0.0f, 0.0f, 95.0f),
		ActorLocation + FVector(0.0f, 0.0f, 145.0f)
	};

	for (const FVector& TraceStart : TraceStarts)
	{
		for (const FVector& TraceEnd : TraceEnds)
		{
			if (DoesCombatSightTraceHitTarget(CombatCharacter, TargetActor, TraceStart, TraceEnd))
			{
				return StoreLineOfSightResult(true);
			}
		}
	}

	return StoreLineOfSightResult(false);
}

void ACombatNPCController::InvalidateCombatLineOfSightCache()
{
	CachedLineOfSightTargetActor = nullptr;
	CachedLineOfSightObserverLocation = FVector::ZeroVector;
	CachedLineOfSightTargetLocation = FVector::ZeroVector;
	CachedLineOfSightExpireTimeSeconds = -1000.0f;
	bCachedLineOfSightResult = false;
}

bool ACombatNPCController::DoesCombatSightTraceHitTarget(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const FVector& TraceStart,
	const FVector& TraceEnd) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (FVector::DistSquared(TraceStart, TraceEnd) <= FMath::Square(25.0f))
	{
		return true;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CombatNPCCombatLineOfSight), true);
	QueryParams.AddIgnoredActor(&CombatCharacter);

	FHitResult HitResult;
	if (!World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return true;
	}

	const AActor* HitActor = HitResult.GetActor();
	return IsValid(HitActor) &&
		(HitActor == &TargetActor || HitActor->IsOwnedBy(&TargetActor) || TargetActor.IsOwnedBy(HitActor));
}

FString ACombatNPCController::BuildTrailDebugSummary(const AActor& TargetActor) const
{
	UWorld* World = GetWorld();
	const UCombatTargetTrailSubsystem* TrailSubsystem = World ? World->GetSubsystem<UCombatTargetTrailSubsystem>() : nullptr;
	if (!TrailSubsystem)
	{
		return TEXT("trailSubsystem=0");
	}

	FCombatTargetTrailDebugInfo TrailInfo;
	if (!TrailSubsystem->GetTrailDebugInfo(&TargetActor, TargetTrailHuntMaxAgeSeconds, TrailInfo))
	{
		return TEXT("trailPoints=0 fresh=0 serial=-1 newestAge=-1");
	}

	return FString::Printf(
		TEXT("trailPoints=%d fresh=%d oldestSerial=%d newestSerial=%d newestAge=%.2f"),
		TrailInfo.PointCount,
		TrailInfo.FreshPointCount,
		TrailInfo.OldestSerial,
		TrailInfo.NewestSerial,
		TrailInfo.NewestAgeSeconds);
}

void ACombatNPCController::LogTrailHuntStateSnapshot(
	const ACombatNPCCharacter& CombatCharacter,
	const AActor& TargetActor,
	const float CurrentTimeSeconds,
	const bool bHasLineOfSight,
	const bool bCanInvestigateLostTarget,
	const TCHAR* Phase)
{
	if (CVarCombatTrailFileLog.GetValueOnGameThread() == 0)
	{
		return;
	}

	const float IntervalSeconds = FMath::Max(0.05f, CVarCombatTrailFileLogInterval.GetValueOnGameThread());
	if (CurrentTimeSeconds - LastTrailHuntStateLogTime < IntervalSeconds)
	{
		return;
	}

	LastTrailHuntStateLogTime = CurrentTimeSeconds;
	const float DistanceToTarget = FVector::Dist2D(CombatCharacter.GetActorLocation(), TargetActor.GetActorLocation());
	LogTrailHuntTrace(FString::Printf(
		TEXT("TrailState phase=%s los=%d canInvestigate=%d investigateEnabled=%d seen=%d hasLastKnown=%d fire=%d warning=%d investigationRemaining=%.2f warningRemaining=%.2f distance=%.1f attackRange=%.1f loseDistance=%.1f hasTrailMove=%d trailMove=%s trailSerial=%d trailMoveSerial=%d consumes=%d staging=%d nextTrailRequestIn=%.2f hasInvestigationMove=%d investigationMove=%s waiting=%d waitRemaining=%.2f tactical=%s lightCover=%s %s"),
		Phase,
		bHasLineOfSight ? 1 : 0,
		bCanInvestigateLostTarget ? 1 : 0,
		bInvestigateLostTarget ? 1 : 0,
		bHasSeenCurrentTarget ? 1 : 0,
		bHasLastKnownTargetLocation ? 1 : 0,
		bFireAuthorized ? 1 : 0,
		bWarningAimOnly ? 1 : 0,
		FMath::Max(0.0f, InvestigationEndTime - CurrentTimeSeconds),
		FMath::Max(0.0f, WarningStandDownEndTime - CurrentTimeSeconds),
		DistanceToTarget,
		AttackRange,
		LoseTargetDistance,
		bHasTrailHuntMoveTarget ? 1 : 0,
		*CurrentTrailHuntMoveTarget.ToCompactString(),
		CurrentTrailHuntSerial,
		CurrentTrailHuntMoveSerial,
		bTrailHuntMoveConsumesSerial ? 1 : 0,
		bTrailHuntMoveIsStaging ? 1 : 0,
		FMath::Max(0.0f, NextTrailHuntRequestTime - CurrentTimeSeconds),
		bHasInvestigationMoveTarget ? 1 : 0,
		*CurrentInvestigationMoveTarget.ToCompactString(),
		bIsWaitingAtInvestigationPoint ? 1 : 0,
		FMath::Max(0.0f, InvestigationWaitEndTime - CurrentTimeSeconds),
		*UEnum::GetValueAsString(TacticalMoveState),
		*UEnum::GetValueAsString(LightCoverState),
		*BuildTrailDebugSummary(TargetActor)));
}

void ACombatNPCController::ResetInvestigationLoopState()
{
	if (bHasTrailHuntMoveTarget || CurrentTrailHuntSerial != INDEX_NONE || CurrentTrailHuntMoveSerial != INDEX_NONE)
	{
		LogTrailHuntTrace(FString::Printf(
			TEXT("TrailStateReset reason=ResetInvestigationLoopState trailMove=%s trailSerial=%d trailMoveSerial=%d hasTrailMove=%d"),
			*CurrentTrailHuntMoveTarget.ToCompactString(),
			CurrentTrailHuntSerial,
			CurrentTrailHuntMoveSerial,
			bHasTrailHuntMoveTarget ? 1 : 0));
	}

	CurrentInvestigationMoveTarget = FVector::ZeroVector;
	CurrentInvestigationLookTarget = FVector::ZeroVector;
	CurrentTrailHuntMoveTarget = FVector::ZeroVector;
	InvestigationWaitEndTime = -1000.0f;
	NextInvestigationLookSweepTime = 0.0f;
	NextTrailHuntRequestTime = 0.0f;
	InvestigationLookSweepStep = 0;
	CurrentTrailHuntSerial = INDEX_NONE;
	CurrentTrailHuntMoveSerial = INDEX_NONE;
	bHasInvestigationMoveTarget = false;
	bHasTrailHuntMoveTarget = false;
	bTrailHuntMoveConsumesSerial = false;
	bTrailHuntMoveIsStaging = false;
	bIsWaitingAtInvestigationPoint = false;
}

bool ACombatNPCController::TryBeginInvestigationMove(ACombatNPCCharacter& CombatCharacter, const float CurrentTimeSeconds)
{
	if (!bHasLastKnownTargetLocation)
	{
		LogInvestigationDebug(TEXT("TryBeginInvestigationMove skipped: no last known target location"));
		return false;
	}

	const float ConfiguredMinMoveDistance = bUseControlledSearchSweep
		? FMath::Max(InvestigationMinMoveDistance, SearchSweepMinMoveDistance)
		: InvestigationMinMoveDistance;
	const float MinMoveDistance = FMath::Max(ConfiguredMinMoveDistance, InvestigationAcceptanceRadius * 1.25f);
	const float MinMoveDistanceSquared = FMath::Square(MinMoveDistance);
	const FVector CurrentLocation = CombatCharacter.GetActorLocation();
	FVector MoveTarget = LastKnownTargetLocation;
	bool bUsedControlledSearchSweep = false;
	FString SelectedSearchSweepMode = TEXT("Fallback");
	int32 SelectedSearchSweepSectorCrowding = 0;
	float SelectedSearchSweepScore = 0.0f;
	bool bFoundUsableMoveTarget = false;

	if (UWorld* World = GetWorld())
	{
		if (UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
		{
			const float SearchRadius = FMath::Max(0.0f, InvestigationSearchRadius);
			if (bUseControlledSearchSweep && SearchSweepRadius > 0.0f)
			{
				AActor* TargetActor = CurrentTargetActor.Get();
				const FVector SearchCenter = LastKnownTargetLocation;
				const float SweepRadius = FMath::Max(SearchSweepRadius, MinMoveDistance);
				const float SweepInnerRadius = FMath::Min(
					SweepRadius,
					FMath::Max(InvestigationAcceptanceRadius * 1.5f, MinMoveDistance * 0.6f));
				const float DesiredPerimeterRadius = FMath::Clamp(SweepRadius * 0.72f, MinMoveDistance, SweepRadius);
				const float DesiredAdvanceRadius = FMath::Clamp(SweepRadius * 0.32f, SweepInnerRadius, SweepRadius);
				const float DesiredMoveDistance = FMath::Clamp(SweepRadius * 0.85f, MinMoveDistance, SweepRadius * 1.35f);
				const float MaxMoveDistanceSquared = FMath::Square(FMath::Max(SweepRadius * 2.4f, MinMoveDistance + 250.0f));

				FVector FromSearchToCurrent = CurrentLocation - SearchCenter;
				FromSearchToCurrent.Z = 0.0f;
				if (FromSearchToCurrent.IsNearlyZero())
				{
					FromSearchToCurrent = -CombatCharacter.GetActorForwardVector();
					FromSearchToCurrent.Z = 0.0f;
				}
				if (!FromSearchToCurrent.IsNearlyZero())
				{
					FromSearchToCurrent = FromSearchToCurrent.GetSafeNormal();
				}
				const FVector ToSearch = (-FromSearchToCurrent).GetSafeNormal();
				const FVector RightVector = FVector::CrossProduct(FVector::UpVector, ToSearch).GetSafeNormal();

				const auto CountCandidateSectorCrowding = [this, &CombatCharacter, TargetActor, &SearchCenter](const FVector& CandidateLocation)
				{
					if (SearchSweepCoordinationRadius <= 0.0f || SearchSweepSectorCrowdingAngleDegrees <= 0.0f)
					{
						return 0;
					}

					UWorld* CandidateWorld = GetWorld();
					if (!CandidateWorld)
					{
						return 0;
					}

					FVector CandidateDirection = CandidateLocation - SearchCenter;
					CandidateDirection.Z = 0.0f;
					if (CandidateDirection.IsNearlyZero())
					{
						return 0;
					}

					CandidateDirection = CandidateDirection.GetSafeNormal();
					const float CrowdingCosThreshold = FMath::Cos(FMath::DegreesToRadians(SearchSweepSectorCrowdingAngleDegrees));
					const float CoordinationRadiusSquared = FMath::Square(SearchSweepCoordinationRadius);
					int32 SectorCrowdingCount = 0;

					for (TActorIterator<ACombatNPCCharacter> It(CandidateWorld); It; ++It)
					{
						const ACombatNPCCharacter* OtherCharacter = *It;
						if (!IsValid(OtherCharacter) || OtherCharacter == &CombatCharacter || OtherCharacter->IsDead())
						{
							continue;
						}

						const ACombatNPCController* OtherController = Cast<ACombatNPCController>(OtherCharacter->GetController());
						if (!IsValid(OtherController) || !OtherController->bHasLastKnownTargetLocation)
						{
							continue;
						}

						if (IsValid(TargetActor) && OtherController->CurrentTargetActor.Get() != TargetActor)
						{
							continue;
						}

						if (FVector::DistSquared2D(OtherController->LastKnownTargetLocation, SearchCenter) > CoordinationRadiusSquared)
						{
							continue;
						}

						FVector OtherReferenceLocation = OtherCharacter->GetActorLocation();
						if (OtherController->bHasInvestigationMoveTarget)
						{
							OtherReferenceLocation = OtherController->CurrentInvestigationMoveTarget;
						}
						else if (OtherController->TacticalMoveState != ECombatNPCTacticalMoveState::None &&
							!OtherController->TacticalMoveTarget.IsNearlyZero())
						{
							OtherReferenceLocation = OtherController->TacticalMoveTarget;
						}

						FVector OtherDirection = OtherReferenceLocation - SearchCenter;
						OtherDirection.Z = 0.0f;
						if (OtherDirection.IsNearlyZero())
						{
							continue;
						}

						OtherDirection = OtherDirection.GetSafeNormal();
						if (FVector::DotProduct(CandidateDirection, OtherDirection) >= CrowdingCosThreshold)
						{
							++SectorCrowdingCount;
						}
					}

					return SectorCrowdingCount;
				};

				FVector BestCandidate = FVector::ZeroVector;
				float BestCandidateScore = TNumericLimits<float>::Max();
				FString BestCandidateMode = TEXT("Fallback");
				int32 BestCandidateSectorCrowding = 0;
				const uint32 CharacterHash = GetTypeHash(CombatCharacter.GetFName());
				const float CharacterContainmentAngleOffset = static_cast<float>(CharacterHash % 360);

				for (int32 AttemptIndex = 0; AttemptIndex < 28; ++AttemptIndex)
				{
					const bool bUseContainmentCandidate =
						bUseSearchSweepContainment &&
						SearchSweepContainmentChance > 0.0f &&
						FMath::FRand() < SearchSweepContainmentChance;
					const bool bUseProbeCandidate =
						!bUseContainmentCandidate &&
						SearchSweepProbeChance > 0.0f &&
						FMath::FRand() < SearchSweepProbeChance;
					const bool bPreferAdvanceOnFirstAttempt =
						!bUseContainmentCandidate &&
						!bUseProbeCandidate &&
						AttemptIndex == 0 &&
						SearchSweepAdvanceChance >= 0.5f;
					const bool bUseAdvanceCandidate =
						!bUseContainmentCandidate &&
						!bUseProbeCandidate &&
						(bPreferAdvanceOnFirstAttempt || FMath::FRand() < SearchSweepAdvanceChance);
					FVector RawCandidate = FVector::ZeroVector;
					FString CandidateMode = TEXT("Flank");

					if (bUseContainmentCandidate)
					{
						const float ContainmentStepAngle = static_cast<float>((AttemptIndex * 47) % 360);
						const float ContainmentJitter = FMath::FRandRange(
							-SearchSweepSectorCrowdingAngleDegrees,
							SearchSweepSectorCrowdingAngleDegrees);
						const FVector CandidateDirection = FromSearchToCurrent.RotateAngleAxis(
							CharacterContainmentAngleOffset + ContainmentStepAngle + ContainmentJitter,
							FVector::UpVector).GetSafeNormal();
						const float CandidateRadius = FMath::FRandRange(SweepRadius * 0.72f, SweepRadius * 1.12f);
						RawCandidate = SearchCenter + (CandidateDirection * CandidateRadius);
						CandidateMode = TEXT("Contain");
					}
					else if (bUseProbeCandidate)
					{
						const float ProbeAngle = FMath::FRandRange(-180.0f, 180.0f);
						const FVector CandidateDirection = ToSearch.RotateAngleAxis(ProbeAngle, FVector::UpVector).GetSafeNormal();
						const float CandidateRadius = FMath::FRandRange(SweepInnerRadius * 0.45f, SweepRadius * 0.62f);
						RawCandidate = SearchCenter + (CandidateDirection * CandidateRadius);
						CandidateMode = TEXT("Probe");
					}
					else if (bUseAdvanceCandidate)
					{
						const float ForwardDistance = FMath::FRandRange(MinMoveDistance, SweepRadius);
						const float LateralDistance = FMath::FRandRange(-SweepRadius * 0.25f, SweepRadius * 0.25f);
						RawCandidate = CurrentLocation + (ToSearch * ForwardDistance) + (RightVector * LateralDistance);
						CandidateMode = TEXT("Advance");
					}
					else
					{
						const float SideSign = (AttemptIndex % 2) == 0 ? 1.0f : -1.0f;
						const float AngleMagnitude = FMath::FRandRange(SearchSweepFlankAngleMinDegrees, SearchSweepFlankAngleMaxDegrees);
						const FVector CandidateDirection = FromSearchToCurrent.RotateAngleAxis(SideSign * AngleMagnitude, FVector::UpVector).GetSafeNormal();
						const float CandidateRadius = FMath::FRandRange(SweepInnerRadius, SweepRadius);
						RawCandidate = SearchCenter + (CandidateDirection * CandidateRadius);
					}

					FNavLocation ProjectedLocation;
					if (!NavigationSystem->ProjectPointToNavigation(RawCandidate, ProjectedLocation))
					{
						continue;
					}

					const float MoveDistanceSquared = FVector::DistSquared2D(CurrentLocation, ProjectedLocation.Location);
					if (MoveDistanceSquared < MinMoveDistanceSquared || MoveDistanceSquared > MaxMoveDistanceSquared)
					{
						continue;
					}

					const float CandidateDistanceToSearchCenter = FVector::Dist2D(ProjectedLocation.Location, SearchCenter);
					if (CandidateDistanceToSearchCenter > SweepRadius * 1.35f)
					{
						continue;
					}

					const float MoveDistance = FMath::Sqrt(MoveDistanceSquared);
					const int32 SectorCrowdingCount = CountCandidateSectorCrowding(ProjectedLocation.Location);
					const float DesiredRadius = bUseProbeCandidate
						? FMath::Min(DesiredAdvanceRadius, SweepRadius * 0.5f)
						: (bUseAdvanceCandidate ? DesiredAdvanceRadius : DesiredPerimeterRadius);
					const float RadiusPenalty = FMath::Abs(CandidateDistanceToSearchCenter - DesiredRadius) * 0.18f;
					const float MoveDistancePenalty = FMath::Abs(MoveDistance - DesiredMoveDistance) * 0.08f;
					const float SectorCrowdingPenalty = static_cast<float>(SectorCrowdingCount) * SearchSweepSectorCrowdingPenalty;
					const FVector MoveDirection = (ProjectedLocation.Location - CurrentLocation).GetSafeNormal2D();
					const float AdvanceAlignment = MoveDirection.IsNearlyZero() ? 0.0f : FVector::DotProduct(MoveDirection, ToSearch);
					const float AdvancePenalty = bUseAdvanceCandidate ? FMath::Max(0.0f, 1.0f - AdvanceAlignment) * 80.0f : 0.0f;
					const float AdvanceBias = bUseAdvanceCandidate ? SearchSweepAdvanceChance * 70.0f : 0.0f;
					const float ContainmentBias = bUseContainmentCandidate ? SearchSweepContainmentChance * 95.0f : 0.0f;
					const float ProbeBias = bUseProbeCandidate ? SearchSweepProbeChance * 55.0f : 0.0f;
					const float CandidateScore =
						RadiusPenalty +
						MoveDistancePenalty +
						SectorCrowdingPenalty +
						AdvancePenalty -
						AdvanceBias -
						ContainmentBias -
						ProbeBias;

					if (!bFoundUsableMoveTarget || CandidateScore < BestCandidateScore)
					{
						BestCandidate = ProjectedLocation.Location;
						BestCandidateScore = CandidateScore;
						BestCandidateMode = CandidateMode;
						BestCandidateSectorCrowding = SectorCrowdingCount;
						bFoundUsableMoveTarget = true;
					}
				}

				if (bFoundUsableMoveTarget)
				{
					MoveTarget = BestCandidate;
					bUsedControlledSearchSweep = true;
					SelectedSearchSweepMode = BestCandidateMode;
					SelectedSearchSweepSectorCrowding = BestCandidateSectorCrowding;
					SelectedSearchSweepScore = BestCandidateScore;

					LogInvestigationDebug(FString::Printf(
						TEXT("SearchSweepMoveSelected target=%s current=%s lastKnown=%s moveTarget=%s mode=%s score=%.2f sectorCrowding=%d radius=%.2f flank=%.2f-%.2f"),
						IsValid(TargetActor) ? *TargetActor->GetName() : TEXT("None"),
						*CurrentLocation.ToCompactString(),
						*SearchCenter.ToCompactString(),
						*MoveTarget.ToCompactString(),
						*SelectedSearchSweepMode,
						SelectedSearchSweepScore,
						SelectedSearchSweepSectorCrowding,
						SweepRadius,
						SearchSweepFlankAngleMinDegrees,
						SearchSweepFlankAngleMaxDegrees));
				}
			}

			if (!bFoundUsableMoveTarget && SearchRadius > 0.0f)
			{
				for (int32 AttemptIndex = 0; AttemptIndex < 8; ++AttemptIndex)
				{
					FNavLocation RandomLocation;
					if (!NavigationSystem->GetRandomReachablePointInRadius(LastKnownTargetLocation, SearchRadius, RandomLocation))
					{
						continue;
					}

					if (FVector::DistSquared2D(CurrentLocation, RandomLocation.Location) < MinMoveDistanceSquared)
					{
						continue;
					}

					MoveTarget = RandomLocation.Location;
					bFoundUsableMoveTarget = true;
					break;
				}
			}

			if (!bFoundUsableMoveTarget)
			{
				FNavLocation ProjectedLastKnownLocation;
				if (NavigationSystem->ProjectPointToNavigation(LastKnownTargetLocation, ProjectedLastKnownLocation) &&
					FVector::DistSquared2D(CurrentLocation, ProjectedLastKnownLocation.Location) >= MinMoveDistanceSquared)
				{
					MoveTarget = ProjectedLastKnownLocation.Location;
					bFoundUsableMoveTarget = true;
				}
			}
		}
	}

	if (!bFoundUsableMoveTarget)
	{
		LogInvestigationDebug(FString::Printf(
			TEXT("InvestigationMoveNoUsableTarget current=%s lastKnown=%s searchRadius=%.2f minMoveDistance=%.2f searchSweep=%d"),
			*CurrentLocation.ToCompactString(),
			*LastKnownTargetLocation.ToCompactString(),
			InvestigationSearchRadius,
			MinMoveDistance,
			bUseControlledSearchSweep ? 1 : 0));

		CurrentInvestigationMoveTarget = FVector::ZeroVector;
		bHasInvestigationMoveTarget = false;
		bIsWaitingAtInvestigationPoint = true;
		CurrentInvestigationLookTarget = FVector::ZeroVector;
		NextInvestigationLookSweepTime = CurrentTimeSeconds;
		const float WaitMinSeconds = FMath::Max(0.0f, bUseControlledSearchSweep ? SearchSweepWaitMinSeconds : InvestigationWaitMinSeconds);
		const float WaitMaxSeconds = FMath::Max(WaitMinSeconds, bUseControlledSearchSweep ? SearchSweepWaitMaxSeconds : InvestigationWaitMaxSeconds);
		InvestigationWaitEndTime = CurrentTimeSeconds + FMath::FRandRange(
			WaitMinSeconds,
			WaitMaxSeconds);
		StopMovement();
		return false;
	}

	CurrentInvestigationMoveTarget = MoveTarget;
	bIsWaitingAtInvestigationPoint = false;

	const EPathFollowingRequestResult::Type MoveRequestResult = MoveToLocation(
		CurrentInvestigationMoveTarget,
		InvestigationAcceptanceRadius,
		true,
		true,
		true,
		true,
		nullptr,
		true);

	LogInvestigationDebug(FString::Printf(
		TEXT("InvestigationMoveRequest result=%s current=%s moveTarget=%s lastKnown=%s searchRadius=%.2f minMoveDistance=%.2f searchSweep=%d mode=%s sectorCrowding=%d score=%.2f"),
		*UEnum::GetValueAsString(MoveRequestResult),
		*CurrentLocation.ToCompactString(),
		*CurrentInvestigationMoveTarget.ToCompactString(),
		*LastKnownTargetLocation.ToCompactString(),
		InvestigationSearchRadius,
		MinMoveDistance,
		bUsedControlledSearchSweep ? 1 : 0,
		bUsedControlledSearchSweep ? *SelectedSearchSweepMode : TEXT("Fallback"),
		SelectedSearchSweepSectorCrowding,
		SelectedSearchSweepScore));

	if (MoveRequestResult == EPathFollowingRequestResult::Failed)
	{
		CurrentInvestigationMoveTarget = FVector::ZeroVector;
		bHasInvestigationMoveTarget = false;
		bIsWaitingAtInvestigationPoint = true;
		CurrentInvestigationLookTarget = FVector::ZeroVector;
		NextInvestigationLookSweepTime = CurrentTimeSeconds;
		const float WaitMinSeconds = FMath::Max(0.0f, bUseControlledSearchSweep ? SearchSweepWaitMinSeconds : InvestigationWaitMinSeconds);
		const float WaitMaxSeconds = FMath::Max(WaitMinSeconds, bUseControlledSearchSweep ? SearchSweepWaitMaxSeconds : InvestigationWaitMaxSeconds);
		InvestigationWaitEndTime = CurrentTimeSeconds + FMath::FRandRange(
			WaitMinSeconds,
			WaitMaxSeconds);
		return false;
	}

	bHasInvestigationMoveTarget = MoveRequestResult != EPathFollowingRequestResult::AlreadyAtGoal;
	SetFocalPoint(CurrentInvestigationMoveTarget, EAIFocusPriority::Gameplay);

	if (!bHasInvestigationMoveTarget)
	{
		bIsWaitingAtInvestigationPoint = true;
		CurrentInvestigationLookTarget = FVector::ZeroVector;
		NextInvestigationLookSweepTime = CurrentTimeSeconds;
		const float WaitMinSeconds = FMath::Max(0.0f, bUseControlledSearchSweep ? SearchSweepWaitMinSeconds : InvestigationWaitMinSeconds);
		const float WaitMaxSeconds = FMath::Max(WaitMinSeconds, bUseControlledSearchSweep ? SearchSweepWaitMaxSeconds : InvestigationWaitMaxSeconds);
		InvestigationWaitEndTime = CurrentTimeSeconds + FMath::FRandRange(
			WaitMinSeconds,
			WaitMaxSeconds);
		return false;
	}

	return true;
}

void ACombatNPCController::UpdateInvestigationLookSweep(
	ACombatNPCCharacter& CombatCharacter,
	const float CurrentTimeSeconds)
{
	if (!bUseControlledSearchSweep || SearchSweepLookAroundRadius <= 0.0f || !bHasLastKnownTargetLocation)
	{
		if (bHasLastKnownTargetLocation)
		{
			SetFocalPoint(LastKnownTargetLocation, EAIFocusPriority::Gameplay);
		}
		return;
	}

	if (CurrentTimeSeconds < NextInvestigationLookSweepTime && !CurrentInvestigationLookTarget.IsNearlyZero())
	{
		SetFocalPoint(CurrentInvestigationLookTarget, EAIFocusPriority::Gameplay);
		return;
	}

	FVector ToSearch = LastKnownTargetLocation - CombatCharacter.GetActorLocation();
	ToSearch.Z = 0.0f;
	if (ToSearch.IsNearlyZero())
	{
		ToSearch = CombatCharacter.GetActorForwardVector();
		ToSearch.Z = 0.0f;
	}
	if (ToSearch.IsNearlyZero())
	{
		return;
	}
	ToSearch = ToSearch.GetSafeNormal();

	float SweepAngleDegrees = FMath::FRandRange(-20.0f, 20.0f);
	switch (InvestigationLookSweepStep % 6)
	{
	case 1:
		SweepAngleDegrees = FMath::FRandRange(45.0f, 80.0f);
		break;
	case 2:
		SweepAngleDegrees = FMath::FRandRange(-80.0f, -45.0f);
		break;
	case 3:
		SweepAngleDegrees = FMath::FRandRange(105.0f, 145.0f);
		break;
	case 4:
		SweepAngleDegrees = FMath::FRandRange(-145.0f, -105.0f);
		break;
	case 5:
		SweepAngleDegrees = FMath::FRandRange(-170.0f, 170.0f);
		break;
	default:
		break;
	}

	const FVector LookDirection = ToSearch.RotateAngleAxis(SweepAngleDegrees, FVector::UpVector).GetSafeNormal();
	const FVector SweepCenter = CurrentInvestigationMoveTarget.IsNearlyZero()
		? LastKnownTargetLocation
		: FMath::Lerp(LastKnownTargetLocation, CurrentInvestigationMoveTarget, 0.35f);
	const float LookDistance = FMath::FRandRange(
		SearchSweepLookAroundRadius * 0.45f,
		FMath::Max(SearchSweepLookAroundRadius * 0.45f, SearchSweepLookAroundRadius));

	CurrentInvestigationLookTarget = SweepCenter + (LookDirection * LookDistance);
	CurrentInvestigationLookTarget.Z = CombatCharacter.GetActorLocation().Z + 145.0f;
	SetFocalPoint(CurrentInvestigationLookTarget, EAIFocusPriority::Gameplay);

	const float LookIntervalMin = FMath::Max(0.0f, SearchSweepLookAroundIntervalMinSeconds);
	const float LookIntervalMax = FMath::Max(LookIntervalMin, SearchSweepLookAroundIntervalMaxSeconds);
	NextInvestigationLookSweepTime = CurrentTimeSeconds + FMath::FRandRange(LookIntervalMin, LookIntervalMax);
	++InvestigationLookSweepStep;

	LogInvestigationDebug(FString::Printf(
		TEXT("InvestigationLookSweep current=%s lookTarget=%s lastKnown=%s moveTarget=%s angle=%.2f next=%.2f"),
		*CombatCharacter.GetActorLocation().ToCompactString(),
		*CurrentInvestigationLookTarget.ToCompactString(),
		*LastKnownTargetLocation.ToCompactString(),
		*CurrentInvestigationMoveTarget.ToCompactString(),
		SweepAngleDegrees,
		NextInvestigationLookSweepTime));
}

float ACombatNPCController::ResolveNextSemiAutoIntervalSeconds() const
{
	const bool bAllowDoubleShot = FireDiscipline != ECombatNPCFireDiscipline::SingleShot;
	const bool bAllowPauseVariation = FireDiscipline != ECombatNPCFireDiscipline::SingleShot;
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : -1000.0f;
	const float SuppressionMultiplier = IsSuppressionSupportActive(CurrentTimeSeconds)
		? SuppressionSemiAutoIntervalMultiplier
		: 1.0f;

	if (bAllowDoubleShot && SemiAutoDoubleShotChance > 0.0f && FMath::FRand() <= SemiAutoDoubleShotChance)
	{
		const float DoubleShotIntervalSeconds = FMath::FRandRange(
			FMath::Max(0.0f, SemiAutoDoubleShotDelayMinSeconds),
			FMath::Max(FMath::Max(0.0f, SemiAutoDoubleShotDelayMinSeconds), SemiAutoDoubleShotDelayMaxSeconds));
		return FMath::Max(0.01f, DoubleShotIntervalSeconds * SuppressionMultiplier);
	}

	float NextIntervalSeconds = SemiAutoShotIntervalSeconds;
	if (SemiAutoShotIntervalJitterSeconds > 0.0f)
	{
		NextIntervalSeconds += FMath::FRandRange(-SemiAutoShotIntervalJitterSeconds, SemiAutoShotIntervalJitterSeconds);
	}

	if (bAllowPauseVariation && SemiAutoPauseChance > 0.0f && FMath::FRand() <= SemiAutoPauseChance)
	{
		NextIntervalSeconds += FMath::FRandRange(
			FMath::Max(0.0f, SemiAutoPauseExtraDelayMinSeconds),
			FMath::Max(FMath::Max(0.0f, SemiAutoPauseExtraDelayMinSeconds), SemiAutoPauseExtraDelayMaxSeconds));
	}

	return FMath::Max(0.01f, NextIntervalSeconds * SuppressionMultiplier);
}

float ACombatNPCController::ResolveAutomaticBurstDurationSeconds() const
{
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : -1000.0f;
	const float SuppressionMultiplier = IsSuppressionSupportActive(CurrentTimeSeconds)
		? SuppressionAutomaticBurstMultiplier
		: 1.0f;
	const float JitteredBurstSeconds =
		AutomaticFireBurstSeconds +
		(AutomaticFireBurstJitterSeconds > 0.0f ? FMath::FRandRange(-AutomaticFireBurstJitterSeconds, AutomaticFireBurstJitterSeconds) : 0.0f);
	return FMath::Max(0.05f, JitteredBurstSeconds * SuppressionMultiplier);
}

float ACombatNPCController::ResolveAutomaticCooldownSeconds() const
{
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : -1000.0f;
	const float SuppressionMultiplier = IsSuppressionSupportActive(CurrentTimeSeconds)
		? SuppressionAutomaticCooldownMultiplier
		: 1.0f;
	const float JitteredCooldownSeconds =
		AutomaticFireCooldownSeconds +
		(AutomaticFireCooldownJitterSeconds > 0.0f ? FMath::FRandRange(-AutomaticFireCooldownJitterSeconds, AutomaticFireCooldownJitterSeconds) : 0.0f);
	return FMath::Max(0.01f, JitteredCooldownSeconds * SuppressionMultiplier);
}

void ACombatNPCController::LogInvestigationDebug(const FString& Message) const
{
	if (!bLogInvestigationDebug)
	{
		return;
	}

	const ACombatNPCCharacter* CombatCharacter = GetCombatCharacter();
	const UWorld* World = GetWorld();
	const float WorldTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const FString TraceLine = FString::Printf(
		TEXT("[%.2f] [CombatNPC] [npc=%s] %s\n"),
		WorldTimeSeconds,
		CombatCharacter ? *CombatCharacter->GetName() : TEXT("None"),
		*Message);
	AppendCombatTraceLine(TraceLine);
}
