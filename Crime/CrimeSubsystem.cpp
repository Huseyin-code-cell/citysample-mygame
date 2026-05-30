#include "MyGame/Crime/CrimeSubsystem.h"

#include "MyGame/AI/Debug/NPCDebugTraceSubsystem.h"
#include "MyGame/Crime/CrimeSettings.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/Npc/Mass/NPCMassBehaviorTypes.h"
#include "MyGame/Npc/MassGASPNPCCharacter.h"
#include "MyGame/Npc/NPCBehaviorProfileDataAsset.h"
#include "MyGame/PoliceV2/PoliceRuntimeValidationLogging.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "MassActorSubsystem.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassExecutionContext.h"
#include "MassSignalSubsystem.h"
#include "MassStateTreeFragments.h"
#include "MassStateTreeTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr float CrimeTickIntervalSeconds = 0.25f;
constexpr float DefaultWantedHeatThresholds[] = { 10.0f, 45.0f, 110.0f, 220.0f, 360.0f };
constexpr float FiveStarSustainedChaosWindowSeconds = 18.0f;
constexpr float FiveStarSustainedChaosMinimumSpanSeconds = 6.0f;
constexpr int32 FiveStarSustainedChaosMinimumEventCount = 3;
constexpr int32 FiveStarExtremeChaosEventCount = 5;
constexpr float PoliceEngagementExitHysteresisDistance = 1000.0f;
constexpr float CharacterHitDuplicateWindowSeconds = 0.25f;
constexpr float CharacterHitPruneWindowMultiplier = 8.0f;

const TCHAR* GetCrimeEventTypeName(const ECrimeEventType Type)
{
	switch (Type)
	{
	case ECrimeEventType::WeaponDrawnInPublic:
		return TEXT("WeaponDrawnInPublic");

	case ECrimeEventType::WeaponHolsteredInPublic:
		return TEXT("WeaponHolsteredInPublic");

	case ECrimeEventType::Gunshot:
		return TEXT("Gunshot");

	case ECrimeEventType::CivilianHit:
		return TEXT("CivilianHit");

	case ECrimeEventType::CivilianKilled:
		return TEXT("CivilianKilled");

	case ECrimeEventType::PoliceHit:
		return TEXT("PoliceHit");

	case ECrimeEventType::PoliceKilled:
		return TEXT("PoliceKilled");

	case ECrimeEventType::PoliceVehicleHit:
		return TEXT("PoliceVehicleHit");

	case ECrimeEventType::PoliceVehicleDestroyed:
		return TEXT("PoliceVehicleDestroyed");

	case ECrimeEventType::PoliceVehicleStolen:
		return TEXT("PoliceVehicleStolen");

	case ECrimeEventType::IllegalProduction:
		return TEXT("IllegalProduction");

	case ECrimeEventType::IllegalSupplyDeal:
		return TEXT("IllegalSupplyDeal");

	case ECrimeEventType::IllegalSale:
		return TEXT("IllegalSale");

	case ECrimeEventType::IllegalWaste:
		return TEXT("IllegalWaste");

	case ECrimeEventType::Explosion:
		return TEXT("Explosion");

	case ECrimeEventType::WitnessReport:
		return TEXT("WitnessReport");

	case ECrimeEventType::None:
	default:
		return TEXT("None");
	}
}

bool IsPlayerControlledCrimeInstigator(const AActor* InstigatorActor)
{
	const AActor* CurrentActor = InstigatorActor;
	for (int32 Depth = 0; IsValid(CurrentActor) && Depth < 4; ++Depth)
	{
		if (const APawn* InstigatorPawn = Cast<APawn>(CurrentActor))
		{
			if (InstigatorPawn->IsPlayerControlled())
			{
				return true;
			}
		}

		if (const AController* InstigatorController = CurrentActor->GetInstigatorController())
		{
			if (InstigatorController->IsPlayerController())
			{
				return true;
			}
		}

		const AActor* OwnerActor = CurrentActor->GetOwner();
		if (OwnerActor == CurrentActor)
		{
			break;
		}

		CurrentActor = OwnerActor;
	}

	return false;
}

FString SanitizeCrimeDebugField(const FString& Value)
{
	FString SanitizedValue = Value;
	SanitizedValue.ReplaceInline(TEXT("\t"), TEXT(" "));
	SanitizedValue.ReplaceInline(TEXT("\r"), TEXT(" "));
	SanitizedValue.ReplaceInline(TEXT("\n"), TEXT(" "));
	return SanitizedValue;
}

void AppendCrimeRuntimeValidationLog(const FString& Line)
{
	PoliceRuntimeValidationLogging::AppendLogLine(TEXT("CrimeRuntimeValidation.log"), Line);
}

FString GetActorClassDebugName(const AActor* Actor)
{
	return IsValid(Actor) && Actor->GetClass()
		? Actor->GetClass()->GetName()
		: TEXT("None");
}

const TCHAR* ResolveCrimeOwnerLabel(const FCrimeEvent& CrimeEvent)
{
	switch (CrimeEvent.Type)
	{
	case ECrimeEventType::PoliceVehicleHit:
	case ECrimeEventType::PoliceVehicleDestroyed:
		return TEXT("PoliceVehicleDamage");

	case ECrimeEventType::PoliceVehicleStolen:
		return TEXT("PoliceVehicleTheft");

	case ECrimeEventType::CivilianHit:
	case ECrimeEventType::CivilianKilled:
	case ECrimeEventType::PoliceHit:
	case ECrimeEventType::PoliceKilled:
		return Cast<ACitySampleVehicleBase>(CrimeEvent.InstigatorActor.Get())
			? TEXT("VehicleImpact")
			: TEXT("CharacterDamage");

	case ECrimeEventType::Gunshot:
		return TEXT("WeaponFire");

	case ECrimeEventType::WeaponDrawnInPublic:
	case ECrimeEventType::WeaponHolsteredInPublic:
		return TEXT("WeaponState");

	case ECrimeEventType::Explosion:
		return TEXT("ExplosionDamage");

	case ECrimeEventType::WitnessReport:
		return TEXT("Witness");

	case ECrimeEventType::IllegalProduction:
		return TEXT("IllegalProduction");

	case ECrimeEventType::IllegalSupplyDeal:
		return TEXT("IllegalSupplyDeal");

	case ECrimeEventType::IllegalSale:
		return TEXT("IllegalSale");

	case ECrimeEventType::IllegalWaste:
		return TEXT("IllegalWaste");

	case ECrimeEventType::None:
	default:
		return TEXT("None");
	}
}

void PruneExpiredCharacterHitCrimeTimes(
	TMap<TObjectKey<AActor>, float>& HitCrimeTimeByVictim,
	const float CurrentTimeSeconds,
	const float DuplicateWindowSeconds)
{
	const float PruneAgeSeconds = FMath::Max(0.0f, DuplicateWindowSeconds * CharacterHitPruneWindowMultiplier);
	for (auto HitIt = HitCrimeTimeByVictim.CreateIterator(); HitIt; ++HitIt)
	{
		const bool bInvalidVictim = HitIt.Key().ResolveObjectPtr() == nullptr;
		const bool bExpired = PruneAgeSeconds > 0.0f && CurrentTimeSeconds - HitIt.Value() > PruneAgeSeconds;
		if (bInvalidVictim || bExpired)
		{
			HitIt.RemoveCurrent();
		}
	}
}

void PruneInvalidCharacterKilledVictims(TSet<TObjectKey<AActor>>& KilledCrimeVictims)
{
	for (auto VictimIt = KilledCrimeVictims.CreateIterator(); VictimIt; ++VictimIt)
	{
		if ((*VictimIt).ResolveObjectPtr() == nullptr)
		{
			VictimIt.RemoveCurrent();
		}
	}
}

bool ShouldSuppressCharacterHitCrime(
	const FCrimeEvent& CrimeEvent,
	const float CurrentTimeSeconds,
	TMap<TObjectKey<AActor>, float>& HitCrimeTimeByVictim,
	TSet<TObjectKey<AActor>>& KilledCrimeVictims,
	const TCHAR* EventName,
	FString& OutReason)
{
	AActor* VictimActor = CrimeEvent.VictimActor.Get();
	if (!IsValid(VictimActor))
	{
		OutReason = FString::Printf(TEXT("%sMissingVictim"), EventName);
		return true;
	}

	PruneInvalidCharacterKilledVictims(KilledCrimeVictims);

	const TObjectKey<AActor> VictimKey(VictimActor);
	if (KilledCrimeVictims.Contains(VictimKey))
	{
		OutReason = FString::Printf(TEXT("%sAfterKillAlreadySubmitted"), EventName);
		return true;
	}

	PruneExpiredCharacterHitCrimeTimes(HitCrimeTimeByVictim, CurrentTimeSeconds, CharacterHitDuplicateWindowSeconds);

	if (const float* LastAcceptedTime = HitCrimeTimeByVictim.Find(VictimKey))
	{
		const float ElapsedSeconds = CurrentTimeSeconds - *LastAcceptedTime;
		if (CharacterHitDuplicateWindowSeconds > 0.0f && ElapsedSeconds < CharacterHitDuplicateWindowSeconds)
		{
			OutReason = FString::Printf(
				TEXT("%sDuplicateRateLimited remaining=%.2f"),
				EventName,
				CharacterHitDuplicateWindowSeconds - ElapsedSeconds);
			return true;
		}
	}

	HitCrimeTimeByVictim.Add(VictimKey, CurrentTimeSeconds);
	return false;
}

bool ShouldSuppressCharacterKilledCrime(
	const FCrimeEvent& CrimeEvent,
	TMap<TObjectKey<AActor>, float>& HitCrimeTimeByVictim,
	TSet<TObjectKey<AActor>>& KilledCrimeVictims,
	const TCHAR* EventName,
	FString& OutReason)
{
	AActor* VictimActor = CrimeEvent.VictimActor.Get();
	if (!IsValid(VictimActor))
	{
		OutReason = FString::Printf(TEXT("%sMissingVictim"), EventName);
		return true;
	}

	PruneInvalidCharacterKilledVictims(KilledCrimeVictims);

	const TObjectKey<AActor> VictimKey(VictimActor);
	if (KilledCrimeVictims.Contains(VictimKey))
	{
		OutReason = FString::Printf(TEXT("%sAlreadySubmitted"), EventName);
		return true;
	}

	KilledCrimeVictims.Add(VictimKey);
	HitCrimeTimeByVictim.Remove(VictimKey);
	return false;
}

template <typename TNPC, typename TCallback>
void ForEachCrimeStimulusNPC(UWorld& World, const AActor* InstigatorActor, TCallback&& Callback)
{
	for (TActorIterator<TNPC> It(&World); It; ++It)
	{
		TNPC* NPC = *It;
		if (!IsValid(NPC) || NPC->IsDead() || NPC == InstigatorActor)
		{
			continue;
		}

		Callback(*NPC);
	}
}

ENPCMassDecisionReason GetDecisionReasonFromStimulus(const ENPCThreatStimulusType StimulusType)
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

float GetFearImpulseForStimulus(
	const FNPCMassBehaviorParameters& BehaviorParameters,
	const ENPCThreatStimulusType StimulusType,
	const float StimulusStrength)
{
	const float SafeStrength = FMath::Max(0.0f, StimulusStrength);

	switch (StimulusType)
	{
	case ENPCThreatStimulusType::WeaponDrawn:
		return BehaviorParameters.WeaponDrawnFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::Gunshot:
		return BehaviorParameters.GunshotFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::DamageTaken:
		return BehaviorParameters.DamageTakenFearImpulse * SafeStrength;

	case ENPCThreatStimulusType::DirectThreat:
		return BehaviorParameters.DamageTakenFearImpulse * SafeStrength;

	default:
		return SafeStrength;
	}
}

bool IsActorHandledByCrimeStimulusLoop(const AActor* Actor)
{
	return Cast<AMassGASPNPCCharacter>(Actor) != nullptr;
}

bool IsAssertiveReactionProfile(const ECrowdReactionProfile ReactionProfile)
{
	return ReactionProfile == ECrowdReactionProfile::Brave || ReactionProfile == ECrowdReactionProfile::Hostile;
}

bool IsAssertiveBehaviorProfile(const UNPCBehaviorProfileDataAsset* BehaviorProfile)
{
	if (!BehaviorProfile)
	{
		return false;
	}

	return (BehaviorProfile->bOverrideReactionProfile && IsAssertiveReactionProfile(BehaviorProfile->ReactionProfile)) ||
		(BehaviorProfile->bCanUseWeapons && BehaviorProfile->CombatReplacementClass != nullptr);
}

bool ShouldBypassWeaponDrawnAffectChance(const AMassGASPNPCCharacter& NPC, const UCrimeSettings* CrimeSettings)
{
	return CrimeSettings &&
		CrimeSettings->bWeaponDrawnAlwaysAffectsAssertiveProfiles &&
		IsAssertiveBehaviorProfile(NPC.GetActiveBehaviorProfile());
}

bool ShouldBypassWeaponDrawnAffectChance(const FCrowdReactionFragment& Reaction, const UCrimeSettings* CrimeSettings)
{
	return CrimeSettings &&
		CrimeSettings->bWeaponDrawnAlwaysAffectsAssertiveProfiles &&
		IsAssertiveReactionProfile(Reaction.ReactionProfile);
}

bool ShouldReceiveCrimeCombatAuthorization(const ACombatNPCCharacter& CombatNPC)
{
	return CombatNPC.IsLawEnforcement();
}

bool IsFiveStarChaosEventType(const ECrimeEventType EventType)
{
	switch (EventType)
	{
	case ECrimeEventType::Gunshot:
	case ECrimeEventType::PoliceHit:
	case ECrimeEventType::PoliceKilled:
	case ECrimeEventType::PoliceVehicleHit:
	case ECrimeEventType::PoliceVehicleDestroyed:
	case ECrimeEventType::PoliceVehicleStolen:
	case ECrimeEventType::Explosion:
		return true;

	default:
		return false;
	}
}

bool DoesThreatMatchClearRequest(
	const FNPCMassThreatFragment& Threat,
	const ENPCThreatStimulusType StimulusType,
	const AActor* SourceActor)
{
	const bool bStimulusMatches = StimulusType == ENPCThreatStimulusType::None || Threat.ActiveStimulus == StimulusType;
	const bool bSourceMatches = SourceActor == nullptr || !Threat.SourceActor.IsValid() || Threat.SourceActor.Get() == SourceActor;
	return Threat.bThreatActive && bStimulusMatches && bSourceMatches;
}

void ResetCrowdReactionRequestState(FCrowdReactionFragment& Reaction)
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
}

void UCrimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMassEntitySubsystem>();
	ResetCrimeDebugLogIfNeeded();

	if (UWorld* World = GetWorld())
	{
		if (UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>())
		{
			ConfigureCrowdStimulusQuery(EntitySubsystem->GetMutableEntityManager());
		}
	}
}

void UCrimeSubsystem::Tick(float DeltaTime)
{
	AccumulatedCrimeTickDeltaSeconds += FMath::Max(0.0f, DeltaTime);
	if (AccumulatedCrimeTickDeltaSeconds < CrimeTickIntervalSeconds)
	{
		return;
	}

	const float EffectiveDeltaSeconds = AccumulatedCrimeTickDeltaSeconds;
	AccumulatedCrimeTickDeltaSeconds = 0.0f;

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	PruneExpiredPoliceEngagementSources(CurrentTimeSeconds);
	PruneExpiredPoliceResponsePendingSources(CurrentTimeSeconds);

	const float HeatBeforeDecay = CurrentHeat;
	const int32 WantedBeforeDecay = WantedLevel;
	LastWantedDecayBlockReason = TEXT("None");
	const float HeatDecayPerSecond = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->HeatDecayPerSecond) : 4.0f;
	const int32 ActiveEngagementMinimumWantedLevel = GetActivePoliceEngagementMinimumWantedLevel();
	const bool bDirectorAllowsActiveEngagementHold = HasActivePoliceEngagementHold();
	const bool bDirectorAllowsResponsePendingHold = HasActivePoliceResponsePending();
	if (bDirectorAllowsActiveEngagementHold && ActiveEngagementMinimumWantedLevel > 0)
	{
		const float MinimumHeldHeat = ResolveWantedHeatThresholdForLevel(ActiveEngagementMinimumWantedLevel);
		CurrentHeat = CurrentHeat > MinimumHeldHeat
			? FMath::Max(MinimumHeldHeat, CurrentHeat - (HeatDecayPerSecond * EffectiveDeltaSeconds))
			: FMath::Max(CurrentHeat, MinimumHeldHeat);
		LastWantedDecayBlockReason = TEXT("PoliceEngagement");
	}
	else if (bDirectorAllowsResponsePendingHold && CurrentHeat > KINDA_SMALL_NUMBER)
	{
		const float ResponsePendingHeatFloor = ResolvePoliceResponsePendingHeatFloor();
		CurrentHeat = CurrentHeat > ResponsePendingHeatFloor
			? FMath::Max(ResponsePendingHeatFloor, CurrentHeat - (HeatDecayPerSecond * EffectiveDeltaSeconds))
			: FMath::Max(CurrentHeat, ResponsePendingHeatFloor);
		LastWantedDecayBlockReason = TEXT("PoliceResponsePending");
	}
	else
	{
		CurrentHeat = FMath::Max(0.0f, CurrentHeat - (HeatDecayPerSecond * EffectiveDeltaSeconds));
	}

	CullExpiredEvents();
	RecalculateWantedLevel();

	AppendCrimeRuntimeValidationLog(FString::Printf(
		TEXT("%.2f\tHEAT_DECAY\tpreviousHeat=%.2f\tcurrentHeat=%.2f\tpreviousWanted=%d\twanted=%d\tdelta=%.2f\tdecayPerSecond=%.2f\tblockReason=%s\tactiveEngagement=%d\tactiveEngagementSources=%d\tresponsePending=%d\tresponsePendingSources=%d\tsuppressUntilNextCrime=%d\tholdRemaining=%.2f\tresponsePendingHoldRemaining=%.2f"),
		CurrentTimeSeconds,
		HeatBeforeDecay,
		CurrentHeat,
		WantedBeforeDecay,
		WantedLevel,
		EffectiveDeltaSeconds,
		HeatDecayPerSecond,
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason),
		bDirectorAllowsActiveEngagementHold ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		bDirectorAllowsResponsePendingHold ? 1 : 0,
		ActivePoliceResponsePendingSourceCount,
		bSuppressPoliceEngagementUntilNextCrime ? 1 : 0,
		GetPoliceEngagementHoldRemainingSeconds(),
		GetPoliceResponsePendingHoldRemainingSeconds()));

	if (WantedBeforeDecay > 0 && WantedLevel == 0 && CurrentHeat <= KINDA_SMALL_NUMBER)
	{
		AppendCrimeRuntimeValidationLog(FString::Printf(
			TEXT("%.2f\tNATURAL_ZERO_REACHED\tpreviousWanted=%d\twanted=%d\tcurrentHeat=%.2f\tcleanupApplied=0\tsuppressUntilNextCrime=%d\tactiveEngagement=%d\tactiveEngagementSources=%d\tresponsePending=%d\tresponsePendingSources=%d\tlastDecayBlockReason=%s"),
			CurrentTimeSeconds,
			WantedBeforeDecay,
			WantedLevel,
			CurrentHeat,
			bSuppressPoliceEngagementUntilNextCrime ? 1 : 0,
			HasActivePoliceEngagementHold() ? 1 : 0,
			ActivePoliceEngagementSourceCount,
			HasActivePoliceResponsePending() ? 1 : 0,
			ActivePoliceResponsePendingSourceCount,
			*SanitizeCrimeDebugField(LastWantedDecayBlockReason)));
	}
}

TStatId UCrimeSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCrimeSubsystem, STATGROUP_Tickables);
}

bool UCrimeSubsystem::IsTickable() const
{
	return CurrentHeat > KINDA_SMALL_NUMBER ||
		!RecentCrimeEvents.IsEmpty() ||
		HasActivePoliceEngagementHold() ||
		HasActivePoliceResponsePending();
}

bool UCrimeSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::Editor;
}

bool UCrimeSubsystem::HasActivePoliceEngagementHold() const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnablePoliceEngagementHold)
	{
		return false;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	return PoliceEngagementHoldUntilTimeSeconds >= CurrentTimeSeconds;
}

bool UCrimeSubsystem::HasActivePoliceResponsePending() const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnablePoliceEngagementHold)
	{
		return false;
	}

	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	return PoliceResponsePendingHoldUntilTimeSeconds >= CurrentTimeSeconds;
}

void UCrimeSubsystem::CheatSetWantedLevel(const int32 NewWantedLevel)
{
	const int32 ClampedWantedLevel = FMath::Clamp(NewWantedLevel, 0, 5);
	if (ClampedWantedLevel <= 0)
	{
		CheatClearWanted();
		return;
	}

	ResetPoliceEngagementState();
	bSuppressPoliceEngagementUntilNextCrime = false;
	ResetGunshotBurstState();
	ResetCrimeEscalationFloorState();
	RecentCrimeEvents.Reset();
	const int32 PreviousWantedLevel = WantedLevel;
	CurrentHeat = ResolveWantedHeatThresholdForLevel(ClampedWantedLevel) + 0.01f;
	RecalculateWantedLevel();

	AppendCrimeDebugLogLine(FString::Printf(
		TEXT("%.2f\tCheatSetWantedLevel\t0.00\t0.00\t0.00\t%.2f\t%.2f\t%d\t%d\t1\t%d\t%.2f\tNone\tNone\t(0,0,0)\tLevelSet\t%d\t%d\t%.0f\t%.2f\t%s\t0\tNone"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		CurrentHeat,
		CurrentHeat,
		PreviousWantedLevel,
		WantedLevel,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		NearestPoliceEngagementDistance,
		GetPoliceEngagementHoldRemainingSeconds(),
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason)));
}

void UCrimeSubsystem::CheatClearWanted()
{
	ClearWantedState(TEXT("CheatClearWanted"));
}

void UCrimeSubsystem::ClearWantedState(const FName Reason)
{
	ResetPoliceEngagementState();
	bSuppressPoliceEngagementUntilNextCrime = true;
	ResetGunshotBurstState();
	ResetCrimeEscalationFloorState();
	RecentCrimeEvents.Reset();
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
		{
			ACombatNPCCharacter* CombatNPC = *It;
			if (IsValid(CombatNPC) && CombatNPC->IsLawEnforcement())
			{
				CombatNPC->StopPoliceDismountCommandVoice(Reason);
			}
		}
	}
	const int32 PreviousWantedLevel = WantedLevel;
	const float PreviousHeat = CurrentHeat;
	CurrentHeat = 0.0f;
	WantedLevel = 0;
	if (PreviousWantedLevel != WantedLevel)
	{
		LogWantedLevelChanged(PreviousWantedLevel, WantedLevel);
	}
	OnWantedLevelChanged.Broadcast(WantedLevel, PreviousWantedLevel);

	AppendCrimeDebugLogLine(FString::Printf(
		TEXT("%.2f\tClearWantedState\t0.00\t0.00\t0.00\t%.2f\t%.2f\t%d\t%d\t1\t%d\t%.2f\tNone\tNone\t(0,0,0)\t%s\t%d\t%d\t%.0f\t%.2f\t%s\t0\tNone"),
		GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f,
		CurrentHeat,
		CurrentHeat,
		PreviousWantedLevel,
		WantedLevel,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		*SanitizeCrimeDebugField(Reason.ToString()),
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		NearestPoliceEngagementDistance,
		GetPoliceEngagementHoldRemainingSeconds(),
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason)));
	LogStage2PoliceEngagement(
		TEXT("ClearWantedState"),
		nullptr,
		nullptr,
		-1.0f,
		Reason.ToString());
}

void UCrimeSubsystem::ReportPoliceEngagement(
	AActor* PoliceActor,
	AActor* TargetActor,
	const FVector& EngagementLocation,
	const FName Reason)
{
	UWorld* World = GetWorld();
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!World || !CrimeSettings || !CrimeSettings->bEnablePoliceEngagementHold)
	{
		LogPoliceEngagementRejected(PoliceActor, TargetActor, EngagementLocation, Reason.IsNone() ? FName(TEXT("Disabled")) : Reason);
		return;
	}

	if (!IsValid(PoliceActor) || !IsValid(TargetActor) || PoliceActor == TargetActor)
	{
		LogPoliceEngagementRejected(PoliceActor, TargetActor, EngagementLocation, Reason.IsNone() ? FName(TEXT("InvalidActor")) : Reason);
		return;
	}

	if (bSuppressPoliceEngagementUntilNextCrime)
	{
		LogPoliceEngagementIgnored(Reason, PoliceActor, -1.0f, TEXT("SuppressedUntilNextCrime"));
		LogStage2PoliceEngagement(TEXT("ActiveSuppressed"), PoliceActor, TargetActor, -1.0f, Reason.ToString());
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	PruneExpiredPoliceEngagementSources(CurrentTimeSeconds);

	const FVector SourceLocation = EngagementLocation.IsNearlyZero() ? PoliceActor->GetActorLocation() : EngagementLocation;
	const float DistanceToTarget = FVector::Dist2D(SourceLocation, TargetActor->GetActorLocation());
	const TObjectKey<AActor> SourceKey(PoliceActor);
	const bool bExistingActiveSource = PoliceEngagementSources.Contains(SourceKey);
	const int32 MinimumWantedLevel = ResolvePoliceEngagementMinimumWantedLevel(DistanceToTarget, bExistingActiveSource);
	if (MinimumWantedLevel <= 0)
	{
		if (bExistingActiveSource)
		{
			PoliceEngagementSources.Remove(SourceKey);
			PruneExpiredPoliceEngagementSources(CurrentTimeSeconds);
		}
		LogPoliceEngagementIgnored(Reason, PoliceActor, DistanceToTarget, TEXT("OutsideRefreshDistance"));
		LogStage2PoliceEngagement(TEXT("ActiveIgnored"), PoliceActor, TargetActor, DistanceToTarget, Reason.ToString());
		return;
	}

	const float HoldSeconds = FMath::Max(0.0f, CrimeSettings->PoliceEngagementHoldSeconds);
	const float HoldUntilTimeSeconds = CurrentTimeSeconds + HoldSeconds;

	FPoliceEngagementSourceState& SourceState = PoliceEngagementSources.FindOrAdd(SourceKey);
	SourceState.SourceActor = PoliceActor;
	SourceState.Reason = Reason;
	SourceState.LastReportTimeSeconds = CurrentTimeSeconds;
	SourceState.HoldUntilTimeSeconds = HoldUntilTimeSeconds;
	SourceState.DistanceToTarget = DistanceToTarget;
	SourceState.MinimumWantedLevel = MinimumWantedLevel;

	PoliceEngagementHoldUntilTimeSeconds = FMath::Max(PoliceEngagementHoldUntilTimeSeconds, HoldUntilTimeSeconds);
	NearestPoliceEngagementDistance = NearestPoliceEngagementDistance < 0.0f
		? DistanceToTarget
		: FMath::Min(NearestPoliceEngagementDistance, DistanceToTarget);
	ActivePoliceEngagementMinimumWantedLevel = FMath::Max(
		FMath::Clamp(ActivePoliceEngagementMinimumWantedLevel, 0, 5),
		FMath::Clamp(MinimumWantedLevel, 0, 5));
	LastPoliceEngagementReason = Reason;

	PruneExpiredPoliceEngagementSources(CurrentTimeSeconds);
	RecalculateWantedLevel();

	const float LogIntervalSeconds = FMath::Max(0.0f, CrimeSettings->PoliceEngagementLogIntervalSeconds);
	if (CurrentTimeSeconds - LastPoliceEngagementLogTimeSeconds >= LogIntervalSeconds)
	{
		LastPoliceEngagementLogTimeSeconds = CurrentTimeSeconds;
		LogPoliceEngagementHold(Reason);
		LogStage2PoliceEngagement(TEXT("ActiveRefresh"), PoliceActor, TargetActor, DistanceToTarget, Reason.ToString());
	}
}

void UCrimeSubsystem::ReportPoliceResponsePending(
	AActor* PoliceActor,
	AActor* TargetActor,
	const FVector& ResponseLocation,
	const FName Reason)
{
	UWorld* World = GetWorld();
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!World || !CrimeSettings || !CrimeSettings->bEnablePoliceEngagementHold)
	{
		const FString RejectReason = Reason.IsNone() ? FString(TEXT("Disabled")) : Reason.ToString();
		LogStage2PoliceEngagement(
			TEXT("ResponsePendingRejected"),
			PoliceActor,
			TargetActor,
			-1.0f,
			RejectReason);
		return;
	}

	if (!IsValid(PoliceActor) || !IsValid(TargetActor) || PoliceActor == TargetActor || bSuppressPoliceEngagementUntilNextCrime)
	{
		const FString RejectReason = bSuppressPoliceEngagementUntilNextCrime
			? FString::Printf(TEXT("SuppressedUntilNextCrime:%s"), *Reason.ToString())
			: FString::Printf(TEXT("InvalidActor:%s"), *Reason.ToString());
		LogStage2PoliceEngagement(
			TEXT("ResponsePendingRejected"),
			PoliceActor,
			TargetActor,
			-1.0f,
			RejectReason);
		return;
	}

	const float CurrentTimeSeconds = World->GetTimeSeconds();
	PruneExpiredPoliceResponsePendingSources(CurrentTimeSeconds);

	const FVector SourceLocation = ResponseLocation.IsNearlyZero() ? PoliceActor->GetActorLocation() : ResponseLocation;
	const float DistanceToTarget = FVector::Dist2D(SourceLocation, TargetActor->GetActorLocation());
	const float MaxPendingDistance = ResolvePoliceResponsePendingMaxDistance();
	const TObjectKey<AActor> SourceKey(PoliceActor);
	if (MaxPendingDistance > 0.0f && DistanceToTarget > MaxPendingDistance)
	{
		if (PoliceResponsePendingSources.Remove(SourceKey) > 0)
		{
			PruneExpiredPoliceResponsePendingSources(CurrentTimeSeconds);
		}
		LogStage2PoliceEngagement(TEXT("ResponsePendingIgnored"), PoliceActor, TargetActor, DistanceToTarget, Reason.ToString());
		return;
	}

	const float HoldSeconds = FMath::Max(0.0f, CrimeSettings->PoliceEngagementHoldSeconds);
	const float HoldUntilTimeSeconds = CurrentTimeSeconds + HoldSeconds;

	FPoliceResponsePendingSourceState& SourceState = PoliceResponsePendingSources.FindOrAdd(SourceKey);
	SourceState.SourceActor = PoliceActor;
	SourceState.Reason = Reason;
	SourceState.LastReportTimeSeconds = CurrentTimeSeconds;
	SourceState.HoldUntilTimeSeconds = HoldUntilTimeSeconds;
	SourceState.DistanceToTarget = DistanceToTarget;

	PoliceResponsePendingHoldUntilTimeSeconds = FMath::Max(PoliceResponsePendingHoldUntilTimeSeconds, HoldUntilTimeSeconds);
	NearestPoliceResponsePendingDistance = NearestPoliceResponsePendingDistance < 0.0f
		? DistanceToTarget
		: FMath::Min(NearestPoliceResponsePendingDistance, DistanceToTarget);
	LastPoliceResponsePendingReason = Reason;

	PruneExpiredPoliceResponsePendingSources(CurrentTimeSeconds);

	const float LogIntervalSeconds = FMath::Max(0.0f, CrimeSettings->PoliceEngagementLogIntervalSeconds);
	if (CurrentTimeSeconds - LastPoliceResponsePendingLogTimeSeconds >= LogIntervalSeconds)
	{
		LastPoliceResponsePendingLogTimeSeconds = CurrentTimeSeconds;
		LogStage2PoliceEngagement(TEXT("ResponsePendingRefresh"), PoliceActor, TargetActor, DistanceToTarget, Reason.ToString());
	}
}

void UCrimeSubsystem::LogPoliceEngagementRejected(
	AActor* PoliceActor,
	AActor* TargetActor,
	const FVector& RejectedLocation,
	const FName Reason)
{
	const float DistanceToTarget = IsValid(TargetActor)
		? FVector::Dist2D(RejectedLocation.IsNearlyZero() && IsValid(PoliceActor) ? PoliceActor->GetActorLocation() : RejectedLocation, TargetActor->GetActorLocation())
		: -1.0f;
	LogPoliceEngagementIgnored(Reason, PoliceActor, DistanceToTarget, TEXT("Rejected"));
	LogStage2PoliceEngagement(TEXT("ActiveRejected"), PoliceActor, TargetActor, DistanceToTarget, Reason.ToString());
}

void UCrimeSubsystem::SubmitCrimeEvent(const FCrimeEvent& CrimeEvent)
{
	if (CrimeEvent.Type == ECrimeEventType::None)
	{
		return;
	}

	FCrimeEvent AdjustedCrimeEvent = CrimeEvent;
	if (AdjustedCrimeEvent.TimeSeconds <= 0.0f)
	{
		if (const UWorld* World = GetWorld())
		{
			AdjustedCrimeEvent.TimeSeconds = World->GetTimeSeconds();
		}
	}

	const float PreviousHeat = CurrentHeat;
	const int32 PreviousWantedLevel = WantedLevel;
	const float IncomingSeverity = FMath::Max(0.0f, CrimeEvent.Severity);
	const float BaseHeat = ResolveCrimeEventHeat(AdjustedCrimeEvent);
	const bool bWantedHeatEligible = ShouldCrimeEventAffectWantedHeat(AdjustedCrimeEvent);
	FString HeatReason = TEXT("Configured");
	FString EscalationFloorReason = TEXT("None");
	bool bEscalationFloorApplied = false;
	const bool bSuppressedWantedHeat =
		bWantedHeatEligible && ShouldSuppressCrimeEventForWantedHeat(AdjustedCrimeEvent, HeatReason);
	const float AppliedHeat = (!bWantedHeatEligible || bSuppressedWantedHeat)
		? 0.0f
		: AdjustedCrimeEvent.Type == ECrimeEventType::Gunshot
		? ApplyGunshotHeatModel(BaseHeat, AdjustedCrimeEvent.TimeSeconds, HeatReason)
		: BaseHeat;

	if (!bWantedHeatEligible)
	{
		HeatReason = TEXT("IgnoredNonPlayerInstigator");
	}

	AdjustedCrimeEvent.Severity = AppliedHeat;
	DispatchCrimeStimulus(AdjustedCrimeEvent);
	if (bWantedHeatEligible && !bSuppressedWantedHeat)
	{
		if (AppliedHeat > 0.0f)
		{
			bSuppressPoliceEngagementUntilNextCrime = false;
		}
		const float EventStartHeat = CurrentHeat;
		float ResultingHeat = EventStartHeat + FMath::Max(0.0f, AppliedHeat);
		bEscalationFloorApplied = ApplyCrimeEscalationFloor(
			AdjustedCrimeEvent,
			EventStartHeat,
			AppliedHeat,
			ResultingHeat,
			EscalationFloorReason);
		RecentCrimeEvents.Add(AdjustedCrimeEvent);
		CurrentHeat = ResultingHeat;
		ApplyFiveStarSustainedChaosGate(AdjustedCrimeEvent, PreviousWantedLevel, HeatReason);
		RecalculateWantedLevel();
		OnCrimeEventSubmitted.Broadcast(AdjustedCrimeEvent);
	}

	LogCrimeHeatChange(
		AdjustedCrimeEvent,
		IncomingSeverity,
		BaseHeat,
		AppliedHeat,
		PreviousHeat,
		PreviousWantedLevel,
		bWantedHeatEligible,
		HeatReason,
		bEscalationFloorApplied,
		EscalationFloorReason);

	LogStage3CrimeEvent(
		AdjustedCrimeEvent,
		IncomingSeverity,
		BaseHeat,
		AppliedHeat,
		PreviousHeat,
		PreviousWantedLevel,
		bWantedHeatEligible,
		bSuppressedWantedHeat,
		HeatReason,
		bEscalationFloorApplied,
		EscalationFloorReason);
}

void UCrimeSubsystem::DispatchCrimeStimulus(const FCrimeEvent& CrimeEvent)
{
	switch (CrimeEvent.Type)
	{
	case ECrimeEventType::WeaponDrawnInPublic:
		DispatchWeaponDrawnStimulus(CrimeEvent);
		break;

	case ECrimeEventType::WeaponHolsteredInPublic:
		DispatchWeaponHolsteredStimulus(CrimeEvent);
		break;

	case ECrimeEventType::Gunshot:
		DispatchGunshotStimulus(CrimeEvent);
		break;

	case ECrimeEventType::CivilianHit:
	case ECrimeEventType::CivilianKilled:
	case ECrimeEventType::PoliceHit:
	case ECrimeEventType::PoliceKilled:
	case ECrimeEventType::PoliceVehicleHit:
	case ECrimeEventType::PoliceVehicleDestroyed:
	case ECrimeEventType::PoliceVehicleStolen:
	case ECrimeEventType::Explosion:
	{
		const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
		const float EscalationRadius = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->GunshotStimulusRadius) : 4500.0f;
		DispatchCombatNPCFireAuthorization(CrimeEvent, EscalationRadius, TEXT("CrimeEscalation"));
		break;
	}

	case ECrimeEventType::None:
	case ECrimeEventType::WitnessReport:
	default:
		break;
	}
}

void UCrimeSubsystem::DispatchWeaponDrawnStimulus(const FCrimeEvent& CrimeEvent)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float WeaponDrawnStimulusRadius = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WeaponDrawnStimulusRadius) : 2500.0f;
	const float WeaponDrawnStimulusStrength = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WeaponDrawnStimulusStrength) : 1.0f;
	const float AffectChance = CrimeSettings ? FMath::Clamp(CrimeSettings->WeaponDrawnStimulusAffectChance, 0.0f, 1.0f) : 0.45f;
	const float RadiusSq = FMath::Square(WeaponDrawnStimulusRadius);
	int32 ConsideredNPCCount = 0;
	int32 AffectedNPCCount = 0;

	const auto ApplyStimulus = [&](auto& NPC)
	{
		++ConsideredNPCCount;

		const float DistanceSq = FVector::DistSquared(NPC.GetActorLocation(), CrimeEvent.Location);
		if (DistanceSq > RadiusSq)
		{
			return;
		}

		const bool bBypassAffectChance = ShouldBypassWeaponDrawnAffectChance(NPC, CrimeSettings);
		if (!bBypassAffectChance && AffectChance < 1.0f && FMath::FRand() > AffectChance)
		{
			return;
		}

		NPC.ReportThreatStimulus(
			ENPCThreatStimulusType::WeaponDrawn,
			CrimeEvent.Location,
			CrimeEvent.InstigatorActor.Get(),
			WeaponDrawnStimulusStrength);
		++AffectedNPCCount;
	};

	ForEachCrimeStimulusNPC<AMassGASPNPCCharacter>(*World, InstigatorActor, ApplyStimulus);

	const int32 MassAffectedNPCCount = DispatchMassCrowdStimulus(
		CrimeEvent,
		ENPCThreatStimulusType::WeaponDrawn,
		WeaponDrawnStimulusRadius,
		WeaponDrawnStimulusStrength,
		AffectChance);

	if (UNPCDebugTraceSubsystem* TraceSubsystem = World->GetSubsystem<UNPCDebugTraceSubsystem>())
	{
		const FString Message = FString::Printf(
			TEXT("event=WeaponDrawn location=%s radius=%.1f strength=%.2f chance=%.2f considered=%d affected=%d massAffected=%d source=%s"),
			*CrimeEvent.Location.ToCompactString(),
			WeaponDrawnStimulusRadius,
			WeaponDrawnStimulusStrength,
			AffectChance,
			ConsideredNPCCount,
			AffectedNPCCount,
			MassAffectedNPCCount,
			IsValid(InstigatorActor) ? *InstigatorActor->GetName() : TEXT("None"));
		TraceSubsystem->RecordNPCEvent(InstigatorActor, TEXT("CrimeStimulus"), Message);
	}
}

void UCrimeSubsystem::DispatchGunshotStimulus(const FCrimeEvent& CrimeEvent)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float GunshotStimulusRadius = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->GunshotStimulusRadius) : 4500.0f;
	const float GunshotStimulusStrength = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->GunshotStimulusStrength) : 1.0f;
	const float RadiusSq = FMath::Square(GunshotStimulusRadius);
	int32 ConsideredNPCCount = 0;
	int32 AffectedNPCCount = 0;

	const auto ApplyStimulus = [&](auto& NPC)
	{
		++ConsideredNPCCount;

		const float DistanceSq = FVector::DistSquared(NPC.GetActorLocation(), CrimeEvent.Location);
		if (DistanceSq > RadiusSq)
		{
			return;
		}

		NPC.ReportThreatStimulus(
			ENPCThreatStimulusType::Gunshot,
			CrimeEvent.Location,
			CrimeEvent.InstigatorActor.Get(),
			GunshotStimulusStrength);
		++AffectedNPCCount;
	};

	ForEachCrimeStimulusNPC<AMassGASPNPCCharacter>(*World, InstigatorActor, ApplyStimulus);

	const int32 MassAffectedNPCCount = DispatchMassCrowdStimulus(
		CrimeEvent,
		ENPCThreatStimulusType::Gunshot,
		GunshotStimulusRadius,
		GunshotStimulusStrength,
		1.0f);
	const int32 CombatAuthorizedNPCCount = DispatchCombatNPCFireAuthorization(
		CrimeEvent,
		GunshotStimulusRadius,
		TEXT("Gunshot"));

	if (UNPCDebugTraceSubsystem* TraceSubsystem = World->GetSubsystem<UNPCDebugTraceSubsystem>())
	{
		const FString Message = FString::Printf(
			TEXT("event=Gunshot location=%s radius=%.1f strength=%.2f considered=%d affected=%d massAffected=%d combatAuthorized=%d source=%s"),
			*CrimeEvent.Location.ToCompactString(),
			GunshotStimulusRadius,
			GunshotStimulusStrength,
			ConsideredNPCCount,
			AffectedNPCCount,
			MassAffectedNPCCount,
			CombatAuthorizedNPCCount,
			IsValid(InstigatorActor) ? *InstigatorActor->GetName() : TEXT("None"));
		TraceSubsystem->RecordNPCEvent(InstigatorActor, TEXT("CrimeStimulus"), Message);
	}
}

int32 UCrimeSubsystem::DispatchCombatNPCFireAuthorization(
	const FCrimeEvent& CrimeEvent,
	const float StimulusRadius,
	const FName Reason)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	if (Cast<ACombatNPCCharacter>(InstigatorActor))
	{
		return 0;
	}

	const float SafeRadius = FMath::Max(0.0f, StimulusRadius);
	const float RadiusSq = FMath::Square(SafeRadius);
	int32 AuthorizedCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		ACombatNPCCharacter* CombatNPC = *It;
		if (!IsValid(CombatNPC) || CombatNPC->IsDead() || CombatNPC == InstigatorActor)
		{
			continue;
		}

		if (!ShouldReceiveCrimeCombatAuthorization(*CombatNPC))
		{
			continue;
		}

		const float DistanceSq = FVector::DistSquared(CombatNPC->GetActorLocation(), CrimeEvent.Location);
		if (DistanceSq > RadiusSq)
		{
			continue;
		}

		if (CombatNPC->AuthorizeCombatFire(InstigatorActor, CrimeEvent.Location, Reason))
		{
			++AuthorizedCount;
		}
	}

	return AuthorizedCount;
}

int32 UCrimeSubsystem::DispatchCombatNPCWarningStandDown(
	const FCrimeEvent& CrimeEvent,
	const float ClearRadius)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float SafeRadius = FMath::Max(0.0f, ClearRadius);
	const float RadiusSq = FMath::Square(SafeRadius);
	int32 StandDownCount = 0;

	for (TActorIterator<ACombatNPCCharacter> It(World); It; ++It)
	{
		ACombatNPCCharacter* CombatNPC = *It;
		if (!IsValid(CombatNPC) || CombatNPC->IsDead() || CombatNPC == InstigatorActor)
		{
			continue;
		}

		if (!ShouldReceiveCrimeCombatAuthorization(*CombatNPC))
		{
			continue;
		}

		const float DistanceSq = FVector::DistSquared(CombatNPC->GetActorLocation(), CrimeEvent.Location);
		if (DistanceSq > RadiusSq)
		{
			continue;
		}

		if (CombatNPC->RequestWarningStandDown(TEXT("WeaponHolstered")))
		{
			++StandDownCount;
		}
	}

	return StandDownCount;
}

void UCrimeSubsystem::ConfigureCrowdStimulusQuery(FMassEntityManager& EntityManager)
{
	CrowdStimulusQuery.Clear();
	CrowdStimulusQuery.Initialize(EntityManager.AsShared());
	CrowdStimulusQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	CrowdStimulusQuery.AddRequirement<FNPCMassStateFragment>(EMassFragmentAccess::ReadWrite);
	CrowdStimulusQuery.AddRequirement<FNPCMassThreatFragment>(EMassFragmentAccess::ReadWrite);
	CrowdStimulusQuery.AddRequirement<FNPCMassDecisionFragment>(EMassFragmentAccess::ReadWrite);
	CrowdStimulusQuery.AddRequirement<FCrowdReactionFragment>(EMassFragmentAccess::ReadWrite);
	CrowdStimulusQuery.AddRequirement<FMassStateTreeInstanceFragment>(EMassFragmentAccess::ReadOnly);
	CrowdStimulusQuery.AddRequirement<FMassActorFragment>(EMassFragmentAccess::ReadOnly, EMassFragmentPresence::Optional);
	CrowdStimulusQuery.AddConstSharedRequirement<FNPCMassBehaviorParameters>();
	bCrowdStimulusQueryConfigured = true;
}

int32 UCrimeSubsystem::DispatchMassCrowdStimulus(
	const FCrimeEvent& CrimeEvent,
	const ENPCThreatStimulusType StimulusType,
	const float StimulusRadius,
	const float StimulusStrength,
	const float AffectChance)
{
	UWorld* World = GetWorld();
	if (!World || StimulusType == ENPCThreatStimulusType::None || StimulusRadius <= 0.0f)
	{
		return 0;
	}

	UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>();
	UMassSignalSubsystem* SignalSubsystem = World->GetSubsystem<UMassSignalSubsystem>();
	if (!EntitySubsystem || !SignalSubsystem)
	{
		return 0;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!bCrowdStimulusQueryConfigured)
	{
		ConfigureCrowdStimulusQuery(EntityManager);
	}

	const AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float RadiusSq = FMath::Square(StimulusRadius);
	const float ClampedAffectChance = FMath::Clamp(AffectChance, 0.0f, 1.0f);
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const float Now = World->GetTimeSeconds();
	int32 AffectedCount = 0;
	TArray<FMassEntityHandle> EntitiesToSignal;

	FMassExecutionContext ExecutionContext(EntityManager, 0.0f);
	CrowdStimulusQuery.ForEachEntityChunk(
		ExecutionContext,
		[&](FMassExecutionContext& Context)
		{
			const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
			TArrayView<FNPCMassStateFragment> StateList = Context.GetMutableFragmentView<FNPCMassStateFragment>();
			TArrayView<FNPCMassThreatFragment> ThreatList = Context.GetMutableFragmentView<FNPCMassThreatFragment>();
			TArrayView<FNPCMassDecisionFragment> DecisionList = Context.GetMutableFragmentView<FNPCMassDecisionFragment>();
			TArrayView<FCrowdReactionFragment> ReactionList = Context.GetMutableFragmentView<FCrowdReactionFragment>();
			const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetConstSharedFragment<FNPCMassBehaviorParameters>();
			const bool bHasActorFragment = Context.DoesArchetypeHaveFragment<FMassActorFragment>();
			const TConstArrayView<FMassActorFragment> ActorList =
				bHasActorFragment ? Context.GetFragmentView<FMassActorFragment>() : TConstArrayView<FMassActorFragment>();

			for (FMassExecutionContext::FEntityIterator EntityIt = Context.CreateEntityIterator(); EntityIt; ++EntityIt)
			{
				const AActor* AssociatedActor = bHasActorFragment ? ActorList[EntityIt].Get() : nullptr;
				if (AssociatedActor == InstigatorActor || IsActorHandledByCrimeStimulusLoop(AssociatedActor))
				{
					continue;
				}

				FNPCMassStateFragment& CoreState = StateList[EntityIt];
				if (CoreState.CurrentState == ENPCMassBehaviorState::Dead)
				{
					continue;
				}

				const FVector EntityLocation = TransformList[EntityIt].GetTransform().GetLocation();
				if (FVector::DistSquared(EntityLocation, CrimeEvent.Location) > RadiusSq)
				{
					continue;
				}

				const bool bBypassAffectChance =
					StimulusType == ENPCThreatStimulusType::WeaponDrawn &&
					ShouldBypassWeaponDrawnAffectChance(ReactionList[EntityIt], CrimeSettings);
				if (!bBypassAffectChance &&
					(ClampedAffectChance <= 0.0f || (ClampedAffectChance < 1.0f && FMath::FRand() > ClampedAffectChance)))
				{
					continue;
				}

				const ENPCMassThreatResponseMode ResponseMode =
					NPCMassBehavior::GetThreatResponseForStimulus(BehaviorParameters, StimulusType);
				if (ResponseMode == ENPCMassThreatResponseMode::Ignore)
				{
					continue;
				}

				FNPCMassThreatFragment& CoreThreat = ThreatList[EntityIt];
				FNPCMassDecisionFragment& CoreDecision = DecisionList[EntityIt];
				const float PreviousFear = CoreThreat.CurrentFear;
				const float FearImpulse = GetFearImpulseForStimulus(BehaviorParameters, StimulusType, StimulusStrength);
				const float MaxFear = FMath::Max(BehaviorParameters.MinimumFear, BehaviorParameters.MaximumFear);

				CoreThreat.ActiveStimulus = StimulusType;
				CoreThreat.SourceActor = const_cast<AActor*>(InstigatorActor);
				CoreThreat.LastKnownThreatLocation = CrimeEvent.Location;
				CoreThreat.StimulusStrength = FMath::Max(0.0f, StimulusStrength);
				CoreThreat.PendingFear = FearImpulse;
				CoreThreat.CurrentFear = FMath::Clamp(
					PreviousFear + FearImpulse,
					BehaviorParameters.MinimumFear,
					MaxFear);
				CoreThreat.LastStimulusTime = Now;
				CoreThreat.LastFearUpdateTime = Now;
				CoreThreat.bThreatActive = true;

				CoreDecision.SerialNumber += 1;
				CoreDecision.NextDecisionAllowedTime = Now;

				CoreState.LastReason = GetDecisionReasonFromStimulus(StimulusType);
				EntitiesToSignal.Add(Context.GetEntity(EntityIt));
				++AffectedCount;
			}
		});

	if (!EntitiesToSignal.IsEmpty())
	{
		SignalSubsystem->SignalEntities(UE::Mass::Signals::NewStateTreeTaskRequired, EntitiesToSignal);
	}

	return AffectedCount;
}

int32 UCrimeSubsystem::ClearMassCrowdStimulus(
	const FCrimeEvent& CrimeEvent,
	const ENPCThreatStimulusType StimulusType,
	const float ClearRadius)
{
	UWorld* World = GetWorld();
	if (!World || ClearRadius <= 0.0f)
	{
		return 0;
	}

	UMassEntitySubsystem* EntitySubsystem = World->GetSubsystem<UMassEntitySubsystem>();
	UMassSignalSubsystem* SignalSubsystem = World->GetSubsystem<UMassSignalSubsystem>();
	if (!EntitySubsystem || !SignalSubsystem)
	{
		return 0;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!bCrowdStimulusQueryConfigured)
	{
		ConfigureCrowdStimulusQuery(EntityManager);
	}

	const AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float RadiusSq = FMath::Square(ClearRadius);
	const float Now = World->GetTimeSeconds();
	int32 ClearedCount = 0;
	TArray<FMassEntityHandle> EntitiesToSignal;

	FMassExecutionContext ExecutionContext(EntityManager, 0.0f);
	CrowdStimulusQuery.ForEachEntityChunk(
		ExecutionContext,
		[&](FMassExecutionContext& Context)
		{
			const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
			TArrayView<FNPCMassStateFragment> StateList = Context.GetMutableFragmentView<FNPCMassStateFragment>();
			TArrayView<FNPCMassThreatFragment> ThreatList = Context.GetMutableFragmentView<FNPCMassThreatFragment>();
			TArrayView<FNPCMassDecisionFragment> DecisionList = Context.GetMutableFragmentView<FNPCMassDecisionFragment>();
			TArrayView<FCrowdReactionFragment> ReactionList = Context.GetMutableFragmentView<FCrowdReactionFragment>();
			const FNPCMassBehaviorParameters& BehaviorParameters = Context.GetConstSharedFragment<FNPCMassBehaviorParameters>();
			const bool bHasActorFragment = Context.DoesArchetypeHaveFragment<FMassActorFragment>();
			const TConstArrayView<FMassActorFragment> ActorList =
				bHasActorFragment ? Context.GetFragmentView<FMassActorFragment>() : TConstArrayView<FMassActorFragment>();

			for (FMassExecutionContext::FEntityIterator EntityIt = Context.CreateEntityIterator(); EntityIt; ++EntityIt)
			{
				const AActor* AssociatedActor = bHasActorFragment ? ActorList[EntityIt].Get() : nullptr;
				if (AssociatedActor == InstigatorActor || IsActorHandledByCrimeStimulusLoop(AssociatedActor))
				{
					continue;
				}

				if (StateList[EntityIt].CurrentState == ENPCMassBehaviorState::Dead)
				{
					continue;
				}

				const FVector EntityLocation = TransformList[EntityIt].GetTransform().GetLocation();
				if (FVector::DistSquared(EntityLocation, CrimeEvent.Location) > RadiusSq)
				{
					continue;
				}

				FNPCMassThreatFragment& CoreThreat = ThreatList[EntityIt];
				if (!DoesThreatMatchClearRequest(CoreThreat, StimulusType, InstigatorActor))
				{
					continue;
				}

				CoreThreat.ActiveStimulus = ENPCThreatStimulusType::None;
				CoreThreat.SourceActor.Reset();
				CoreThreat.LastKnownThreatLocation = CrimeEvent.Location;
				CoreThreat.StimulusStrength = 0.0f;
				CoreThreat.CurrentFear = BehaviorParameters.MinimumFear;
				CoreThreat.PendingFear = 0.0f;
				CoreThreat.LastStimulusTime = -1.0f;
				CoreThreat.LastFearUpdateTime = Now;
				CoreThreat.bThreatActive = false;
				CoreThreat.AlertHandledDecisionSerial = 0;

				ResetCrowdReactionRequestState(ReactionList[EntityIt]);

				FNPCMassDecisionFragment& CoreDecision = DecisionList[EntityIt];
				CoreDecision.SerialNumber += 1;
				CoreDecision.NextDecisionAllowedTime = Now;
				CoreDecision.LastDecisionTime = Now;

				EntitiesToSignal.Add(Context.GetEntity(EntityIt));
				++ClearedCount;
			}
		});

	if (!EntitiesToSignal.IsEmpty())
	{
		SignalSubsystem->SignalEntities(UE::Mass::Signals::NewStateTreeTaskRequired, EntitiesToSignal);
	}

	return ClearedCount;
}

void UCrimeSubsystem::DispatchWeaponHolsteredStimulus(const FCrimeEvent& CrimeEvent)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	AActor* InstigatorActor = CrimeEvent.InstigatorActor.Get();
	const float WeaponHolsteredClearRadius = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WeaponHolsteredClearRadius) : 2500.0f;
	const float RadiusSq = FMath::Square(WeaponHolsteredClearRadius);
	int32 ConsideredNPCCount = 0;
	int32 ClearedNPCCount = 0;

	const auto ClearStimulus = [&](auto& NPC)
	{
		++ConsideredNPCCount;

		const float DistanceSq = FVector::DistSquared(NPC.GetActorLocation(), CrimeEvent.Location);
		if (DistanceSq > RadiusSq)
		{
			return;
		}

		if (NPC.ClearThreatStimulus(ENPCThreatStimulusType::WeaponDrawn, InstigatorActor, CrimeEvent.Location))
		{
			++ClearedNPCCount;
		}
	};

	ForEachCrimeStimulusNPC<AMassGASPNPCCharacter>(*World, InstigatorActor, ClearStimulus);

	const int32 MassClearedNPCCount = ClearMassCrowdStimulus(
		CrimeEvent,
		ENPCThreatStimulusType::WeaponDrawn,
		WeaponHolsteredClearRadius);
	const int32 CombatStandDownNPCCount = DispatchCombatNPCWarningStandDown(
		CrimeEvent,
		WeaponHolsteredClearRadius);

	if (UNPCDebugTraceSubsystem* TraceSubsystem = World->GetSubsystem<UNPCDebugTraceSubsystem>())
	{
		const FString Message = FString::Printf(
			TEXT("event=WeaponHolstered location=%s radius=%.1f considered=%d cleared=%d massCleared=%d combatStandDown=%d source=%s"),
			*CrimeEvent.Location.ToCompactString(),
			WeaponHolsteredClearRadius,
			ConsideredNPCCount,
			ClearedNPCCount,
			MassClearedNPCCount,
			CombatStandDownNPCCount,
			IsValid(InstigatorActor) ? *InstigatorActor->GetName() : TEXT("None"));
		TraceSubsystem->RecordNPCEvent(InstigatorActor, TEXT("CrimeStimulus"), Message);
	}
}

float UCrimeSubsystem::ResolveCrimeEventHeat(const FCrimeEvent& CrimeEvent) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bUseConfiguredCrimeHeat)
	{
		return FMath::Max(0.0f, CrimeEvent.Severity);
	}

	switch (CrimeEvent.Type)
	{
	case ECrimeEventType::WeaponDrawnInPublic:
		return FMath::Max(0.0f, CrimeSettings->WeaponDrawnHeat);

	case ECrimeEventType::WeaponHolsteredInPublic:
		return 0.0f;

	case ECrimeEventType::Gunshot:
		return FMath::Max(0.0f, CrimeSettings->GunshotHeat);

	case ECrimeEventType::CivilianHit:
		return FMath::Max(0.0f, CrimeSettings->CivilianHitHeat);

	case ECrimeEventType::CivilianKilled:
		return FMath::Max(0.0f, CrimeSettings->CivilianKilledHeat);

	case ECrimeEventType::PoliceHit:
		return FMath::Max(0.0f, CrimeSettings->PoliceHitHeat);

	case ECrimeEventType::PoliceKilled:
		return FMath::Max(0.0f, CrimeSettings->PoliceKilledHeat);

	case ECrimeEventType::PoliceVehicleHit:
		return FMath::Max(0.0f, CrimeSettings->PoliceVehicleHitHeat);

	case ECrimeEventType::PoliceVehicleDestroyed:
		return FMath::Max(0.0f, CrimeSettings->PoliceVehicleDestroyedHeat);

	case ECrimeEventType::PoliceVehicleStolen:
		return FMath::Max(0.0f, CrimeSettings->PoliceVehicleStolenHeat);

	case ECrimeEventType::Explosion:
		return FMath::Max(0.0f, CrimeSettings->ExplosionHeat);

	case ECrimeEventType::WitnessReport:
		return FMath::Max(0.0f, CrimeSettings->WitnessReportHeat);

	case ECrimeEventType::IllegalProduction:
	case ECrimeEventType::IllegalSupplyDeal:
	case ECrimeEventType::IllegalSale:
	case ECrimeEventType::IllegalWaste:
		return FMath::Max(0.0f, CrimeEvent.Severity);

	case ECrimeEventType::None:
	default:
		return 0.0f;
	}
}

bool UCrimeSubsystem::ShouldCrimeEventAffectWantedHeat(const FCrimeEvent& CrimeEvent) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bOnlyPlayerInstigatedEventsAffectWantedHeat)
	{
		return true;
	}

	return IsPlayerControlledCrimeInstigator(CrimeEvent.InstigatorActor.Get());
}

bool UCrimeSubsystem::ShouldSuppressCrimeEventForWantedHeat(const FCrimeEvent& CrimeEvent, FString& OutReason)
{
	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : CrimeEvent.TimeSeconds;

	switch (CrimeEvent.Type)
	{
	case ECrimeEventType::CivilianHit:
		return ShouldSuppressCharacterHitCrime(
			CrimeEvent,
			CurrentTimeSeconds,
			CivilianHitCrimeTimeByVictim,
			CivilianKilledCrimeVictims,
			TEXT("CivilianHit"),
			OutReason);

	case ECrimeEventType::CivilianKilled:
		return ShouldSuppressCharacterKilledCrime(
			CrimeEvent,
			CivilianHitCrimeTimeByVictim,
			CivilianKilledCrimeVictims,
			TEXT("CivilianKilled"),
			OutReason);

	case ECrimeEventType::PoliceHit:
		return ShouldSuppressCharacterHitCrime(
			CrimeEvent,
			CurrentTimeSeconds,
			PoliceHitCrimeTimeByVictim,
			PoliceKilledCrimeVictims,
			TEXT("PoliceHit"),
			OutReason);

	case ECrimeEventType::PoliceKilled:
		return ShouldSuppressCharacterKilledCrime(
			CrimeEvent,
			PoliceHitCrimeTimeByVictim,
			PoliceKilledCrimeVictims,
			TEXT("PoliceKilled"),
			OutReason);

	default:
		break;
	}

	if (CrimeEvent.Type == ECrimeEventType::PoliceVehicleHit)
	{
		AActor* VictimActor = CrimeEvent.VictimActor.Get();
		if (!IsValid(VictimActor))
		{
			OutReason = TEXT("PoliceVehicleHitMissingVictim");
			return true;
		}

		const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
		const float CooldownSeconds = CrimeSettings
			? FMath::Max(0.0f, CrimeSettings->PoliceVehicleHitCrimeCooldownSeconds)
			: 1.5f;
		for (auto HitIt = PoliceVehicleHitCrimeTimeByVehicle.CreateIterator(); HitIt; ++HitIt)
		{
			if (!HitIt.Key().ResolveObjectPtr() || (CooldownSeconds > 0.0f && CurrentTimeSeconds - HitIt.Value() > CooldownSeconds * 4.0f))
			{
				HitIt.RemoveCurrent();
			}
		}

		const TObjectKey<AActor> VictimKey(VictimActor);
		if (const float* LastAcceptedTime = PoliceVehicleHitCrimeTimeByVehicle.Find(VictimKey))
		{
			if (CooldownSeconds > 0.0f && CurrentTimeSeconds - *LastAcceptedTime < CooldownSeconds)
			{
				OutReason = FString::Printf(TEXT("PoliceVehicleHitRateLimited remaining=%.2f"), CooldownSeconds - (CurrentTimeSeconds - *LastAcceptedTime));
				return true;
			}
		}

		PoliceVehicleHitCrimeTimeByVehicle.Add(VictimKey, CurrentTimeSeconds);
		return false;
	}

	if (CrimeEvent.Type == ECrimeEventType::PoliceVehicleDestroyed)
	{
		AActor* VictimActor = CrimeEvent.VictimActor.Get();
		if (!IsValid(VictimActor))
		{
			OutReason = TEXT("PoliceVehicleDestroyedMissingVictim");
			return true;
		}

		const TObjectKey<AActor> VictimKey(VictimActor);
		if (PoliceVehicleDestroyedCrimeVictims.Contains(VictimKey))
		{
			OutReason = TEXT("PoliceVehicleDestroyedAlreadySubmitted");
			return true;
		}

		PoliceVehicleDestroyedCrimeVictims.Add(VictimKey);
		return false;
	}

	return false;
}

bool UCrimeSubsystem::ApplyCrimeEscalationFloor(
	const FCrimeEvent& CrimeEvent,
	const float PreviousHeat,
	const float AppliedHeat,
	float& InOutResultingHeat,
	FString& OutFloorReason) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	int32 MinimumWantedLevel = 0;
	const TCHAR* FloorName = TEXT("None");

	switch (CrimeEvent.Type)
	{
	case ECrimeEventType::PoliceHit:
		MinimumWantedLevel = CrimeSettings ? CrimeSettings->PoliceHitMinimumWantedLevel : 3;
		FloorName = TEXT("PoliceHitMinimum");
		break;

	case ECrimeEventType::PoliceKilled:
		MinimumWantedLevel = CrimeSettings ? CrimeSettings->PoliceKilledMinimumWantedLevel : 3;
		FloorName = TEXT("PoliceKilledMinimum");
		break;

	case ECrimeEventType::PoliceVehicleHit:
		MinimumWantedLevel = CrimeSettings ? CrimeSettings->PoliceVehicleHitMinimumWantedLevel : 2;
		FloorName = TEXT("PoliceVehicleHitMinimum");
		break;

	case ECrimeEventType::PoliceVehicleDestroyed:
		MinimumWantedLevel = CrimeSettings ? CrimeSettings->PoliceVehicleDestroyedMinimumWantedLevel : 4;
		FloorName = TEXT("PoliceVehicleDestroyedMinimum");
		break;

	case ECrimeEventType::PoliceVehicleStolen:
		MinimumWantedLevel = CrimeSettings ? CrimeSettings->PoliceVehicleStolenMinimumWantedLevel : 2;
		FloorName = TEXT("PoliceVehicleStolenMinimum");
		break;

	default:
		OutFloorReason = TEXT("None");
		return false;
	}

	MinimumWantedLevel = FMath::Clamp(MinimumWantedLevel, 0, 5);
	if (MinimumWantedLevel <= 0)
	{
		OutFloorReason = FString::Printf(TEXT("%s disabled"), FloorName);
		return false;
	}

	const float FloorHeat = ResolveWantedHeatThresholdForLevel(MinimumWantedLevel);
	if (FloorHeat <= 0.0f)
	{
		OutFloorReason = FString::Printf(TEXT("%s invalidFloor"), FloorName);
		return false;
	}

	const float NaturalHeat = FMath::Max(0.0f, InOutResultingHeat);
	InOutResultingHeat = NaturalHeat;

	if (PreviousHeat >= FloorHeat)
	{
		OutFloorReason = FString::Printf(
			TEXT("%s alreadySatisfied minWanted=%d previousHeat=%.2f eventHeat=%.2f naturalHeat=%.2f floorHeat=%.2f resultHeat=%.2f"),
			FloorName,
			MinimumWantedLevel,
			PreviousHeat,
			AppliedHeat,
			NaturalHeat,
			FloorHeat,
			InOutResultingHeat);
		return false;
	}

	if (NaturalHeat >= FloorHeat)
	{
		OutFloorReason = FString::Printf(
			TEXT("%s naturalSatisfied minWanted=%d previousHeat=%.2f eventHeat=%.2f naturalHeat=%.2f floorHeat=%.2f resultHeat=%.2f"),
			FloorName,
			MinimumWantedLevel,
			PreviousHeat,
			AppliedHeat,
			NaturalHeat,
			FloorHeat,
			InOutResultingHeat);
		return false;
	}

	InOutResultingHeat = FloorHeat;
	OutFloorReason = FString::Printf(
		TEXT("%s applied minWanted=%d previousHeat=%.2f eventHeat=%.2f naturalHeat=%.2f floorHeat=%.2f resultHeat=%.2f"),
		FloorName,
		MinimumWantedLevel,
		PreviousHeat,
		AppliedHeat,
		NaturalHeat,
		FloorHeat,
		InOutResultingHeat);
	return true;
}

void UCrimeSubsystem::ApplyFiveStarSustainedChaosGate(
	const FCrimeEvent& CrimeEvent,
	const int32 PreviousWantedLevel,
	FString& InOutHeatReason)
{
	if (PreviousWantedLevel >= 5 || !IsFiveStarChaosEventType(CrimeEvent.Type))
	{
		return;
	}

	const float FiveStarHeat = ResolveWantedHeatThresholdForLevel(5);
	if (FiveStarHeat <= 0.0f || CurrentHeat < FiveStarHeat)
	{
		return;
	}

	const float EventTimeSeconds = CrimeEvent.TimeSeconds > 0.0f
		? CrimeEvent.TimeSeconds
		: GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	int32 ChaosEventCount = 0;
	float FirstChaosEventTime = TNumericLimits<float>::Max();
	float LastChaosEventTime = -TNumericLimits<float>::Max();

	for (const FCrimeEvent& RecentEvent : RecentCrimeEvents)
	{
		if (!IsFiveStarChaosEventType(RecentEvent.Type) ||
			EventTimeSeconds - RecentEvent.TimeSeconds > FiveStarSustainedChaosWindowSeconds)
		{
			continue;
		}

		++ChaosEventCount;
		FirstChaosEventTime = FMath::Min(FirstChaosEventTime, RecentEvent.TimeSeconds);
		LastChaosEventTime = FMath::Max(LastChaosEventTime, RecentEvent.TimeSeconds);
	}

	const float ChaosSpanSeconds = ChaosEventCount > 1
		? FMath::Max(0.0f, LastChaosEventTime - FirstChaosEventTime)
		: 0.0f;
	const bool bSustainedChaos =
		ChaosEventCount >= FiveStarSustainedChaosMinimumEventCount &&
		ChaosSpanSeconds >= FiveStarSustainedChaosMinimumSpanSeconds;
	const bool bExtremeChaos = ChaosEventCount >= FiveStarExtremeChaosEventCount;
	if (bSustainedChaos || bExtremeChaos)
	{
		return;
	}

	CurrentHeat = FMath::Min(CurrentHeat, FMath::Max(0.0f, FiveStarHeat - 0.01f));
	InOutHeatReason += FString::Printf(
		TEXT(";FiveStarSustainedChaosGate count=%d span=%.2f"),
		ChaosEventCount,
		ChaosSpanSeconds);
}

void UCrimeSubsystem::ResetGunshotBurstState()
{
	GunshotHeatWindowStartTimeSeconds = -1000.0f;
	GunshotHeatInWindow = 0.0f;
	LastGunshotTimeSeconds = -1000.0f;
	GunshotBurstShotCount = 0;
}

void UCrimeSubsystem::ResetCrimeEscalationFloorState()
{
	CivilianHitCrimeTimeByVictim.Reset();
	CivilianKilledCrimeVictims.Reset();
	PoliceHitCrimeTimeByVictim.Reset();
	PoliceKilledCrimeVictims.Reset();
	PoliceVehicleHitCrimeTimeByVehicle.Reset();
	PoliceVehicleDestroyedCrimeVictims.Reset();
}

float UCrimeSubsystem::ApplyGunshotHeatModel(const float BaseHeat, const float EventTimeSeconds, FString& OutHeatReason)
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bUseGunshotBurstHeatModel)
	{
		OutHeatReason = TEXT("GunshotRaw");
		return FMath::Max(0.0f, BaseHeat);
	}

	const float WindowSeconds = FMath::Max(0.01f, CrimeSettings->GunshotHeatWindowSeconds);
	if (EventTimeSeconds - GunshotHeatWindowStartTimeSeconds > WindowSeconds)
	{
		GunshotHeatWindowStartTimeSeconds = EventTimeSeconds;
		GunshotHeatInWindow = 0.0f;
	}

	const float BurstResetSeconds = FMath::Max(0.0f, CrimeSettings->GunshotBurstResetSeconds);
	if (LastGunshotTimeSeconds < 0.0f || EventTimeSeconds - LastGunshotTimeSeconds > BurstResetSeconds)
	{
		GunshotBurstShotCount = 0;
	}

	const float RepeatMultiplier = FMath::Clamp(CrimeSettings->GunshotRepeatHeatMultiplier, 0.0f, 1.0f);
	const float DiminishedHeat = FMath::Max(0.0f, BaseHeat) * FMath::Pow(RepeatMultiplier, GunshotBurstShotCount);
	const float MinHeat = FMath::Max(0.0f, CrimeSettings->GunshotMinHeatPerShot);
	const float CandidateHeat = FMath::Max(MinHeat, DiminishedHeat);
	const float MaxHeatPerWindow = FMath::Max(0.0f, CrimeSettings->GunshotMaxHeatPerWindow);
	const float RemainingWindowHeat = FMath::Max(0.0f, MaxHeatPerWindow - GunshotHeatInWindow);
	const float AppliedHeat = MaxHeatPerWindow > 0.0f
		? FMath::Min(CandidateHeat, RemainingWindowHeat)
		: CandidateHeat;

	GunshotHeatInWindow += AppliedHeat;
	LastGunshotTimeSeconds = EventTimeSeconds;
	++GunshotBurstShotCount;

	OutHeatReason = FString::Printf(
		TEXT("GunshotBurst shot=%d candidate=%.2f window=%.2f/%.2f"),
		GunshotBurstShotCount,
		CandidateHeat,
		GunshotHeatInWindow,
		MaxHeatPerWindow);
	return AppliedHeat;
}

int32 UCrimeSubsystem::CalculateWantedLevelFromHeat(const float Heat) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const TArray<float>* ConfigThresholds = CrimeSettings ? &CrimeSettings->WantedHeatThresholds : nullptr;

	if (ConfigThresholds && ConfigThresholds->Num() > 0)
	{
		const int32 MaxStarCount = FMath::Min(ConfigThresholds->Num(), 5);
		for (int32 ThresholdIndex = MaxStarCount - 1; ThresholdIndex >= 0; --ThresholdIndex)
		{
			if (Heat >= FMath::Max(0.0f, (*ConfigThresholds)[ThresholdIndex]))
			{
				return ThresholdIndex + 1;
			}
		}

		return 0;
	}

	for (int32 ThresholdIndex = UE_ARRAY_COUNT(DefaultWantedHeatThresholds) - 1; ThresholdIndex >= 0; --ThresholdIndex)
	{
		if (Heat >= DefaultWantedHeatThresholds[ThresholdIndex])
		{
			return ThresholdIndex + 1;
		}
	}

	return 0;
}

float UCrimeSubsystem::ResolveWantedHeatThresholdForLevel(const int32 DesiredWantedLevel) const
{
	if (DesiredWantedLevel <= 0)
	{
		return 0.0f;
	}

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const TArray<float>* ConfigThresholds = CrimeSettings ? &CrimeSettings->WantedHeatThresholds : nullptr;
	if (ConfigThresholds && ConfigThresholds->IsValidIndex(DesiredWantedLevel - 1))
	{
		return FMath::Max(0.0f, (*ConfigThresholds)[DesiredWantedLevel - 1]);
	}

	const int32 DefaultThresholdIndex = DesiredWantedLevel - 1;
	if (DefaultThresholdIndex >= 0 && DefaultThresholdIndex < UE_ARRAY_COUNT(DefaultWantedHeatThresholds))
	{
		return DefaultWantedHeatThresholds[DefaultThresholdIndex];
	}

	return DefaultWantedHeatThresholds[UE_ARRAY_COUNT(DefaultWantedHeatThresholds) - 1];
}

FString UCrimeSubsystem::ResolveCrimeDebugLogPath() const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	FString RelativePath = CrimeSettings ? CrimeSettings->CrimeDebugLogRelativePath : FString();
	if (RelativePath.IsEmpty())
	{
		RelativePath = TEXT("AI/CrimeWanted.log");
	}

	FString ResolvedLogFilePath = FPaths::IsRelative(RelativePath)
		? FPaths::Combine(FPaths::ProjectSavedDir(), RelativePath)
		: RelativePath;
	FPaths::NormalizeFilename(ResolvedLogFilePath);
	return ResolvedLogFilePath;
}

FString UCrimeSubsystem::ResolveStage1CrimeDebugLogPath() const
{
	const FString BaseLogFilePath = ResolveCrimeDebugLogPath();
	const FString LogDirectory = FPaths::GetPath(BaseLogFilePath);
	const FString LogFileName = FPaths::GetBaseFilename(BaseLogFilePath);
	const FString LogExtension = FPaths::GetExtension(BaseLogFilePath, true);
	FString ResolvedLogFilePath = FPaths::Combine(LogDirectory, LogFileName + TEXT("_Stage1") + LogExtension);
	FPaths::NormalizeFilename(ResolvedLogFilePath);
	return ResolvedLogFilePath;
}

FString UCrimeSubsystem::ResolveStage2PoliceEngagementLogPath() const
{
	FString ResolvedLogFilePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AI/PoliceEngagement_Stage2.log"));
	FPaths::NormalizeFilename(ResolvedLogFilePath);
	return ResolvedLogFilePath;
}

FString UCrimeSubsystem::ResolveStage3CrimeDebugLogPath() const
{
	FString ResolvedLogFilePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AI/CrimeEvents_Stage3.log"));
	FPaths::NormalizeFilename(ResolvedLogFilePath);
	return ResolvedLogFilePath;
}

void UCrimeSubsystem::ResetCrimeDebugLogIfNeeded()
{
	if (bCrimeDebugLogInitialized)
	{
		return;
	}

	bCrimeDebugLogInitialized = true;

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnableCrimeDebugLog)
	{
		return;
	}

	const FString ResolvedLogFilePath = ResolveCrimeDebugLogPath();
	const FString Stage1LogFilePath = ResolveStage1CrimeDebugLogPath();
	const FString Stage2PoliceEngagementLogFilePath = ResolveStage2PoliceEngagementLogPath();
	const FString Stage3CrimeLogFilePath = ResolveStage3CrimeDebugLogPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(ResolvedLogFilePath), true);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Stage1LogFilePath), true);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Stage2PoliceEngagementLogFilePath), true);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Stage3CrimeLogFilePath), true);
	if (CrimeSettings->bClearCrimeDebugLogOnInitialize)
	{
		IFileManager::Get().Delete(*ResolvedLogFilePath, false, true);
		IFileManager::Get().Delete(*Stage1LogFilePath, false, true);
		IFileManager::Get().Delete(*Stage2PoliceEngagementLogFilePath, false, true);
		IFileManager::Get().Delete(*Stage3CrimeLogFilePath, false, true);
	}

	AppendCrimeDebugLogLine(TEXT("time\tevent\tincomingSeverity\tbaseHeat\tappliedHeat\tpreviousHeat\tcurrentHeat\tpreviousWanted\twanted\twantedHeatEligible\tgunshotBurst\tgunshotWindowHeat\tinstigator\tvictim\tlocation\treason\tpoliceEngagementActive\tpoliceEngagementSources\tnearestPoliceDistance\tholdRemaining\tdecayBlockedReason\tescalationFloorApplied\tescalationFloorReason"));
	AppendCrimeDebugLogLineToPath(
		TEXT("time\tevent\tactor\ttarget\tdistanceToTarget\tresponsePending\tresponsePendingSources\tactiveEngagement\tactiveEngagementSources\tholdRemaining\tresponsePendingHoldRemaining\twantedLevel\tcurrentHeat\treason"),
		Stage2PoliceEngagementLogFilePath);
	AppendCrimeDebugLogLineToPath(
		TEXT("time\tevent\tcrimeType\tsourceActor\tsourceClass\tvictimActor\tvictimClass\tauthoritativeOwner\taccepted\tduplicateRejected\twantedHeatEligible\treason\tpreviousHeat\tcurrentHeat\tpreviousWanted\twanted\tincomingSeverity\tbaseHeat\tappliedHeat\tescalationFloorApplied\tescalationFloorReason"),
		Stage3CrimeLogFilePath);
}

void UCrimeSubsystem::AppendCrimeDebugLogLine(const FString& Line) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnableCrimeDebugLog)
	{
		return;
	}

	const FString ResolvedLogFilePath = ResolveCrimeDebugLogPath();
	AppendCrimeDebugLogLineToPath(Line, ResolvedLogFilePath);
	AppendCrimeDebugLogLineToPath(Line, ResolveStage1CrimeDebugLogPath());
}

void UCrimeSubsystem::AppendCrimeDebugLogLineToPath(const FString& Line, const FString& ResolvedLogFilePath) const
{
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(ResolvedLogFilePath), true);
	FFileHelper::SaveStringToFile(
		Line + LINE_TERMINATOR,
		*ResolvedLogFilePath,
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

void UCrimeSubsystem::LogCrimeHeatChange(
	const FCrimeEvent& CrimeEvent,
	const float IncomingSeverity,
	const float BaseHeat,
	const float AppliedHeat,
	const float PreviousHeat,
	const int32 PreviousWantedLevel,
	const bool bWantedHeatEligible,
	const FString& HeatReason,
	const bool bEscalationFloorApplied,
	const FString& EscalationFloorReason) const
{
	const FString Line = FString::Printf(
		TEXT("%.2f\t%s\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f\t%d\t%d\t%d\t%d\t%.2f\t%s\t%s\t%s\t%s\t%d\t%d\t%.0f\t%.2f\t%s\t%d\t%s"),
		CrimeEvent.TimeSeconds,
		GetCrimeEventTypeName(CrimeEvent.Type),
		IncomingSeverity,
		BaseHeat,
		AppliedHeat,
		PreviousHeat,
		CurrentHeat,
		PreviousWantedLevel,
		WantedLevel,
		bWantedHeatEligible ? 1 : 0,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		*SanitizeCrimeDebugField(GetNameSafe(CrimeEvent.InstigatorActor.Get())),
		*SanitizeCrimeDebugField(GetNameSafe(CrimeEvent.VictimActor.Get())),
		*SanitizeCrimeDebugField(CrimeEvent.Location.ToCompactString()),
		*SanitizeCrimeDebugField(HeatReason),
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		NearestPoliceEngagementDistance,
		GetPoliceEngagementHoldRemainingSeconds(),
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason),
		bEscalationFloorApplied ? 1 : 0,
		*SanitizeCrimeDebugField(EscalationFloorReason));
	AppendCrimeDebugLogLine(Line);
}

void UCrimeSubsystem::LogStage3CrimeEvent(
	const FCrimeEvent& CrimeEvent,
	const float IncomingSeverity,
	const float BaseHeat,
	const float AppliedHeat,
	const float PreviousHeat,
	const int32 PreviousWantedLevel,
	const bool bWantedHeatEligible,
	const bool bSuppressedWantedHeat,
	const FString& HeatReason,
	const bool bEscalationFloorApplied,
	const FString& EscalationFloorReason) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnableCrimeDebugLog)
	{
		return;
	}

	const bool bAccepted = bWantedHeatEligible && !bSuppressedWantedHeat;
	const FString EventName = bAccepted
		? TEXT("CrimeAccepted")
		: bSuppressedWantedHeat
		? TEXT("CrimeRejected")
		: TEXT("CrimeObservedNoHeat");
	const AActor* SourceActor = CrimeEvent.InstigatorActor.Get();
	const AActor* VictimActor = CrimeEvent.VictimActor.Get();

	const FString Line = FString::Printf(
		TEXT("%.2f\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%.2f\t%.2f\t%d\t%d\t%.2f\t%.2f\t%.2f\t%d\t%s"),
		CrimeEvent.TimeSeconds,
		*EventName,
		GetCrimeEventTypeName(CrimeEvent.Type),
		*SanitizeCrimeDebugField(GetNameSafe(SourceActor)),
		*SanitizeCrimeDebugField(GetActorClassDebugName(SourceActor)),
		*SanitizeCrimeDebugField(GetNameSafe(VictimActor)),
		*SanitizeCrimeDebugField(GetActorClassDebugName(VictimActor)),
		ResolveCrimeOwnerLabel(CrimeEvent),
		bAccepted ? 1 : 0,
		bSuppressedWantedHeat ? 1 : 0,
		bWantedHeatEligible ? 1 : 0,
		*SanitizeCrimeDebugField(HeatReason),
		PreviousHeat,
		CurrentHeat,
		PreviousWantedLevel,
		WantedLevel,
		IncomingSeverity,
		BaseHeat,
		AppliedHeat,
		bEscalationFloorApplied ? 1 : 0,
		*SanitizeCrimeDebugField(EscalationFloorReason));

	AppendCrimeDebugLogLineToPath(Line, ResolveStage3CrimeDebugLogPath());
}

void UCrimeSubsystem::LogWantedLevelChanged(const int32 PreviousWantedLevel, const int32 NewWantedLevel) const
{
	const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	AppendCrimeRuntimeValidationLog(FString::Printf(
		TEXT("%.2f\tWANTED_LEVEL_CHANGED\tpreviousWanted=%d\twanted=%d\tcurrentHeat=%.2f\tdecayBlockedReason=%s\tactiveEngagement=%d\tactiveEngagementSources=%d\tresponsePending=%d\tresponsePendingSources=%d\tsuppressUntilNextCrime=%d"),
		TimeSeconds,
		PreviousWantedLevel,
		NewWantedLevel,
		CurrentHeat,
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason),
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		HasActivePoliceResponsePending() ? 1 : 0,
		ActivePoliceResponsePendingSourceCount,
		bSuppressPoliceEngagementUntilNextCrime ? 1 : 0));
	const FString Line = FString::Printf(
		TEXT("%.2f\tWantedLevelChanged\t0.00\t0.00\t0.00\t%.2f\t%.2f\t%d\t%d\t1\t%d\t%.2f\tNone\tNone\t(0,0,0)\tLevelChanged\t%d\t%d\t%.0f\t%.2f\t%s\t0\tNone"),
		TimeSeconds,
		CurrentHeat,
		CurrentHeat,
		PreviousWantedLevel,
		NewWantedLevel,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		NearestPoliceEngagementDistance,
		GetPoliceEngagementHoldRemainingSeconds(),
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason));
	AppendCrimeDebugLogLine(Line);
}

void UCrimeSubsystem::LogPoliceEngagementHold(const FName Reason) const
{
	const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	AActor* LoggedSourceActor = nullptr;
	if (auto SourceIt = PoliceEngagementSources.CreateConstIterator(); SourceIt)
	{
		LoggedSourceActor = SourceIt.Value().SourceActor.Get();
	}

	const FString Line = FString::Printf(
		TEXT("%.2f\tPoliceEngagementHold\t0.00\t0.00\t0.00\t%.2f\t%.2f\t%d\t%d\t1\t%d\t%.2f\t%s\tNone\t(0,0,0)\t%s\t%d\t%d\t%.0f\t%.2f\tPoliceEngagement\t0\tNone"),
		TimeSeconds,
		CurrentHeat,
		CurrentHeat,
		WantedLevel,
		WantedLevel,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		*SanitizeCrimeDebugField(GetNameSafe(LoggedSourceActor)),
		*SanitizeCrimeDebugField(Reason.ToString()),
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		NearestPoliceEngagementDistance,
		GetPoliceEngagementHoldRemainingSeconds());
	AppendCrimeDebugLogLine(Line);
}

void UCrimeSubsystem::LogPoliceEngagementIgnored(
	const FName Reason,
	AActor* SourceActor,
	const float DistanceToTarget,
	const FString& IgnoreReason) const
{
	const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const FString CombinedReason = FString::Printf(TEXT("%s:%s"), *IgnoreReason, *Reason.ToString());
	const FString Line = FString::Printf(
		TEXT("%.2f\tPoliceEngagementIgnored\t0.00\t0.00\t0.00\t%.2f\t%.2f\t%d\t%d\t0\t%d\t%.2f\t%s\tNone\t(0,0,0)\t%s\t%d\t%d\t%.0f\t%.2f\t%s\t0\tNone"),
		TimeSeconds,
		CurrentHeat,
		CurrentHeat,
		WantedLevel,
		WantedLevel,
		GunshotBurstShotCount,
		GunshotHeatInWindow,
		*SanitizeCrimeDebugField(GetNameSafe(SourceActor)),
		*SanitizeCrimeDebugField(CombinedReason),
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		DistanceToTarget,
		GetPoliceEngagementHoldRemainingSeconds(),
		*SanitizeCrimeDebugField(LastWantedDecayBlockReason));
	AppendCrimeDebugLogLine(Line);
}

void UCrimeSubsystem::LogStage2PoliceEngagement(
	const FString& Event,
	AActor* SourceActor,
	AActor* TargetActor,
	const float DistanceToTarget,
	const FString& Reason) const
{
	const float TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	const FString Line = FString::Printf(
		TEXT("%.2f\t%s\t%s\t%s\t%.2f\t%d\t%d\t%d\t%d\t%.2f\t%.2f\t%d\t%.2f\t%s"),
		TimeSeconds,
		*SanitizeCrimeDebugField(Event),
		*SanitizeCrimeDebugField(GetNameSafe(SourceActor)),
		*SanitizeCrimeDebugField(GetNameSafe(TargetActor)),
		DistanceToTarget,
		HasActivePoliceResponsePending() ? 1 : 0,
		ActivePoliceResponsePendingSourceCount,
		HasActivePoliceEngagementHold() ? 1 : 0,
		ActivePoliceEngagementSourceCount,
		GetPoliceEngagementHoldRemainingSeconds(),
		GetPoliceResponsePendingHoldRemainingSeconds(),
		WantedLevel,
		CurrentHeat,
		*SanitizeCrimeDebugField(Reason));

	if (PoliceRuntimeValidationLogging::IsEnabled())
	{
		PoliceRuntimeValidationLogging::AppendLogLineUnchecked(TEXT("PoliceEngagement_RuntimeValidation.log"), Line);
	}

	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnableCrimeDebugLog)
	{
		return;
	}

	AppendCrimeDebugLogLineToPath(Line, ResolveStage2PoliceEngagementLogPath());
}

void UCrimeSubsystem::PruneExpiredPoliceEngagementSources(const float CurrentTimeSeconds)
{
	int32 NewActiveSourceCount = 0;
	int32 NewActiveMinimumWantedLevel = 0;
	float NewNearestDistance = -1.0f;

	for (auto SourceIt = PoliceEngagementSources.CreateIterator(); SourceIt; ++SourceIt)
	{
		FPoliceEngagementSourceState& SourceState = SourceIt.Value();
		if (!SourceState.SourceActor.IsValid() || SourceState.HoldUntilTimeSeconds < CurrentTimeSeconds)
		{
			LogStage2PoliceEngagement(
				TEXT("ActiveExpired"),
				SourceState.SourceActor.Get(),
				nullptr,
				SourceState.DistanceToTarget,
				FString::Printf(TEXT("%s expiredOrInvalid"), *SourceState.Reason.ToString()));
			SourceIt.RemoveCurrent();
			continue;
		}

		++NewActiveSourceCount;
		NewActiveMinimumWantedLevel = FMath::Max(
			NewActiveMinimumWantedLevel,
			FMath::Clamp(SourceState.MinimumWantedLevel, 0, 5));
		if (SourceState.DistanceToTarget >= 0.0f &&
			(NewNearestDistance < 0.0f || SourceState.DistanceToTarget < NewNearestDistance))
		{
			NewNearestDistance = SourceState.DistanceToTarget;
		}
	}

	ActivePoliceEngagementSourceCount = NewActiveSourceCount;
	NearestPoliceEngagementDistance = NewNearestDistance;
	if (ActivePoliceEngagementSourceCount > 0)
	{
		ActivePoliceEngagementMinimumWantedLevel = NewActiveMinimumWantedLevel;
	}
	else if (PoliceEngagementHoldUntilTimeSeconds < CurrentTimeSeconds)
	{
		PoliceEngagementHoldUntilTimeSeconds = -1000.0f;
		ActivePoliceEngagementMinimumWantedLevel = 0;
		LastPoliceEngagementReason = NAME_None;
	}
}

void UCrimeSubsystem::PruneExpiredPoliceResponsePendingSources(const float CurrentTimeSeconds)
{
	int32 NewActiveSourceCount = 0;
	float NewNearestDistance = -1.0f;

	for (auto SourceIt = PoliceResponsePendingSources.CreateIterator(); SourceIt; ++SourceIt)
	{
		FPoliceResponsePendingSourceState& SourceState = SourceIt.Value();
		if (!SourceState.SourceActor.IsValid() || SourceState.HoldUntilTimeSeconds < CurrentTimeSeconds)
		{
			LogStage2PoliceEngagement(
				TEXT("ResponsePendingExpired"),
				SourceState.SourceActor.Get(),
				nullptr,
				SourceState.DistanceToTarget,
				FString::Printf(TEXT("%s expiredOrInvalid"), *SourceState.Reason.ToString()));
			SourceIt.RemoveCurrent();
			continue;
		}

		++NewActiveSourceCount;
		if (SourceState.DistanceToTarget >= 0.0f &&
			(NewNearestDistance < 0.0f || SourceState.DistanceToTarget < NewNearestDistance))
		{
			NewNearestDistance = SourceState.DistanceToTarget;
		}
	}

	ActivePoliceResponsePendingSourceCount = NewActiveSourceCount;
	NearestPoliceResponsePendingDistance = NewNearestDistance;
	if (ActivePoliceResponsePendingSourceCount <= 0 && PoliceResponsePendingHoldUntilTimeSeconds < CurrentTimeSeconds)
	{
		PoliceResponsePendingHoldUntilTimeSeconds = -1000.0f;
		LastPoliceResponsePendingReason = NAME_None;
	}
}

float UCrimeSubsystem::GetPoliceEngagementHoldRemainingSeconds() const
{
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	return FMath::Max(0.0f, PoliceEngagementHoldUntilTimeSeconds - CurrentTimeSeconds);
}

float UCrimeSubsystem::GetPoliceResponsePendingHoldRemainingSeconds() const
{
	const float CurrentTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	return FMath::Max(0.0f, PoliceResponsePendingHoldUntilTimeSeconds - CurrentTimeSeconds);
}

int32 UCrimeSubsystem::ResolvePoliceEngagementMinimumWantedLevel(
	const float DistanceToTarget,
	const bool bExistingActiveSource) const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings || !CrimeSettings->bEnablePoliceEngagementHold)
	{
		return 0;
	}

	const int32 FullPressureWantedLevel = FMath::Clamp(CrimeSettings->PoliceEngagementMinimumWantedLevel, 0, 5);
	const int32 DistantWantedLevel = FMath::Clamp(CrimeSettings->PoliceEngagementDistantMinimumWantedLevel, 0, 5);
	const float FullPressureDistance = FMath::Max(0.0f, CrimeSettings->PoliceEngagementFullPressureDistance);
	const float MaxRefreshDistance = FMath::Max(FullPressureDistance, CrimeSettings->PoliceEngagementMaxRefreshDistance);
	const float ExitDistance = bExistingActiveSource
		? MaxRefreshDistance + PoliceEngagementExitHysteresisDistance
		: MaxRefreshDistance;

	if (DistanceToTarget < 0.0f)
	{
		return FullPressureWantedLevel;
	}

	if (ExitDistance > 0.0f && DistanceToTarget > ExitDistance)
	{
		return 0;
	}

	if (DistanceToTarget > FullPressureDistance)
	{
		if (DistantWantedLevel <= 0)
		{
			return 0;
		}

		const float DistantFloorHeat = ResolveWantedHeatThresholdForLevel(DistantWantedLevel);
		if (CurrentHeat <= DistantFloorHeat + KINDA_SMALL_NUMBER &&
			CalculateWantedLevelFromHeat(CurrentHeat) <= DistantWantedLevel)
		{
			return 0;
		}

		return DistantWantedLevel;
	}

	return FullPressureWantedLevel;
}

float UCrimeSubsystem::ResolvePoliceResponsePendingMaxDistance() const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	if (!CrimeSettings)
	{
		return 0.0f;
	}

	const float FullPressureDistance = FMath::Max(0.0f, CrimeSettings->PoliceEngagementFullPressureDistance);
	const float MaxRefreshDistance = FMath::Max(FullPressureDistance, CrimeSettings->PoliceEngagementMaxRefreshDistance);
	const float ResponseBandDistance = FMath::Max(MaxRefreshDistance - FullPressureDistance, PoliceEngagementExitHysteresisDistance);
	return MaxRefreshDistance + (ResponseBandDistance * 2.0f);
}

float UCrimeSubsystem::ResolvePoliceResponsePendingHeatFloor() const
{
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const int32 ResponsePendingWantedLevel = CrimeSettings
		? FMath::Clamp(CrimeSettings->PoliceEngagementDistantMinimumWantedLevel, 0, 1)
		: 1;
	if (ResponsePendingWantedLevel <= 0)
	{
		return 0.0f;
	}

	const float ResponsePendingHeatFloor = ResolveWantedHeatThresholdForLevel(ResponsePendingWantedLevel);
	return CurrentHeat > ResponsePendingHeatFloor + KINDA_SMALL_NUMBER ? ResponsePendingHeatFloor : 0.0f;
}

int32 UCrimeSubsystem::GetActivePoliceEngagementMinimumWantedLevel() const
{
	return HasActivePoliceEngagementHold()
		? FMath::Clamp(ActivePoliceEngagementMinimumWantedLevel, 0, 5)
		: 0;
}

void UCrimeSubsystem::ResetPoliceEngagementState()
{
	PoliceEngagementSources.Reset();
	PoliceResponsePendingSources.Reset();
	PoliceEngagementHoldUntilTimeSeconds = -1000.0f;
	PoliceResponsePendingHoldUntilTimeSeconds = -1000.0f;
	LastPoliceEngagementLogTimeSeconds = -1000.0f;
	LastPoliceEngagementIgnoredLogTimeSeconds = -1000.0f;
	LastPoliceResponsePendingLogTimeSeconds = -1000.0f;
	NearestPoliceEngagementDistance = -1.0f;
	NearestPoliceResponsePendingDistance = -1.0f;
	ActivePoliceEngagementSourceCount = 0;
	ActivePoliceResponsePendingSourceCount = 0;
	ActivePoliceEngagementMinimumWantedLevel = 0;
	LastPoliceEngagementReason = NAME_None;
	LastPoliceResponsePendingReason = NAME_None;
	LastWantedDecayBlockReason = TEXT("None");
}

void UCrimeSubsystem::RecalculateWantedLevel()
{
	const int32 ActiveEngagementMinimumWantedLevel = GetActivePoliceEngagementMinimumWantedLevel();
	if (ActiveEngagementMinimumWantedLevel > 0)
	{
		CurrentHeat = FMath::Max(CurrentHeat, ResolveWantedHeatThresholdForLevel(ActiveEngagementMinimumWantedLevel));
	}

	const int32 PreviousWantedLevel = WantedLevel;
	int32 NewWantedLevel = CalculateWantedLevelFromHeat(CurrentHeat);
	if (NewWantedLevel < PreviousWantedLevel)
	{
		const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
		const float DropHysteresisHeat = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->WantedLevelDropHysteresisHeat) : 0.0f;
		if (DropHysteresisHeat > 0.0f)
		{
			NewWantedLevel = FMath::Min(PreviousWantedLevel, CalculateWantedLevelFromHeat(CurrentHeat + DropHysteresisHeat));
		}
	}

	WantedLevel = NewWantedLevel;
	if (WantedLevel != PreviousWantedLevel)
	{
		LogWantedLevelChanged(PreviousWantedLevel, WantedLevel);
		OnWantedLevelChanged.Broadcast(WantedLevel, PreviousWantedLevel);
	}
}

void UCrimeSubsystem::CullExpiredEvents()
{
	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	const UCrimeSettings* CrimeSettings = UCrimeSettings::Get();
	const float RecentEventRetentionSeconds = CrimeSettings ? FMath::Max(0.0f, CrimeSettings->RecentEventRetentionSeconds) : 20.0f;
	RecentCrimeEvents.RemoveAll(
		[Now, RecentEventRetentionSeconds](const FCrimeEvent& Event)
		{
			return (Now - Event.TimeSeconds) > RecentEventRetentionSeconds;
		});
}
