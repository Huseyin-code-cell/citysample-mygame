#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "UObject/ObjectKey.h"
#include "MyGame/Crime/CrimeTypes.h"
#include "CrimeSubsystem.generated.h"

enum class ENPCThreatStimulusType : uint8;
struct FMassEntityManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCrimeEventSubmittedSignature, const FCrimeEvent&, CrimeEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCrimeWantedLevelChangedSignature, int32, NewWantedLevel, int32, PreviousWantedLevel);

struct FPoliceEngagementSourceState
{
	TWeakObjectPtr<AActor> SourceActor;
	FName Reason = NAME_None;
	float LastReportTimeSeconds = -1000.0f;
	float HoldUntilTimeSeconds = -1000.0f;
	float DistanceToTarget = -1.0f;
	int32 MinimumWantedLevel = 0;
};

struct FPoliceResponsePendingSourceState
{
	TWeakObjectPtr<AActor> SourceActor;
	FName Reason = NAME_None;
	float LastReportTimeSeconds = -1000.0f;
	float HoldUntilTimeSeconds = -1000.0f;
	float DistanceToTarget = -1.0f;
};

UCLASS()
class CITYSAMPLE_API UCrimeSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	void SubmitCrimeEvent(const FCrimeEvent& CrimeEvent);
	void ReportPoliceEngagement(AActor* PoliceActor, AActor* TargetActor, const FVector& EngagementLocation, FName Reason);
	void ReportPoliceResponsePending(AActor* PoliceActor, AActor* TargetActor, const FVector& ResponseLocation, FName Reason);
	void LogPoliceEngagementRejected(AActor* PoliceActor, AActor* TargetActor, const FVector& RejectedLocation, FName Reason);

	UFUNCTION(BlueprintPure, Category = "Crime|Police")
	bool HasActivePoliceEngagementHold() const;

	UFUNCTION(BlueprintPure, Category = "Crime")
	float GetCurrentHeat() const { return CurrentHeat; }

	UFUNCTION(BlueprintPure, Category = "Crime")
	int32 GetWantedLevel() const { return WantedLevel; }

	UFUNCTION(BlueprintPure, Category = "Crime")
	const TArray<FCrimeEvent>& GetRecentCrimeEvents() const { return RecentCrimeEvents; }

	UFUNCTION(BlueprintCallable, Category = "Crime|Cheat")
	void CheatSetWantedLevel(int32 NewWantedLevel);

	UFUNCTION(BlueprintCallable, Category = "Crime|Cheat")
	void CheatClearWanted();

	void ClearWantedState(FName Reason);

	UPROPERTY(BlueprintAssignable, Category = "Crime")
	FCrimeEventSubmittedSignature OnCrimeEventSubmitted;

	UPROPERTY(BlueprintAssignable, Category = "Crime")
	FCrimeWantedLevelChangedSignature OnWantedLevelChanged;

private:
	void DispatchCrimeStimulus(const FCrimeEvent& CrimeEvent);
	void DispatchWeaponDrawnStimulus(const FCrimeEvent& CrimeEvent);
	void DispatchWeaponHolsteredStimulus(const FCrimeEvent& CrimeEvent);
	void DispatchGunshotStimulus(const FCrimeEvent& CrimeEvent);
	int32 DispatchCombatNPCFireAuthorization(const FCrimeEvent& CrimeEvent, float StimulusRadius, FName Reason);
	int32 DispatchCombatNPCWarningStandDown(const FCrimeEvent& CrimeEvent, float ClearRadius);
	void ConfigureCrowdStimulusQuery(FMassEntityManager& EntityManager);
	bool ShouldCrimeEventAffectWantedHeat(const FCrimeEvent& CrimeEvent) const;
	bool ShouldSuppressCrimeEventForWantedHeat(const FCrimeEvent& CrimeEvent, FString& OutReason);
	float ResolveCrimeEventHeat(const FCrimeEvent& CrimeEvent) const;
	bool ApplyCrimeEscalationFloor(
		const FCrimeEvent& CrimeEvent,
		float PreviousHeat,
		float AppliedHeat,
		float& InOutResultingHeat,
		FString& OutFloorReason) const;
	void ApplyFiveStarSustainedChaosGate(const FCrimeEvent& CrimeEvent, int32 PreviousWantedLevel, FString& InOutHeatReason);
	float ApplyGunshotHeatModel(float BaseHeat, float EventTimeSeconds, FString& OutHeatReason);
	void ResetGunshotBurstState();
	void ResetCrimeEscalationFloorState();
	int32 CalculateWantedLevelFromHeat(float Heat) const;
	float ResolveWantedHeatThresholdForLevel(int32 DesiredWantedLevel) const;
	FString ResolveCrimeDebugLogPath() const;
	FString ResolveStage1CrimeDebugLogPath() const;
	FString ResolveStage2PoliceEngagementLogPath() const;
	FString ResolveStage3CrimeDebugLogPath() const;
	void ResetCrimeDebugLogIfNeeded();
	void AppendCrimeDebugLogLine(const FString& Line) const;
	void AppendCrimeDebugLogLineToPath(const FString& Line, const FString& ResolvedLogFilePath) const;
	void LogCrimeHeatChange(
		const FCrimeEvent& CrimeEvent,
		float IncomingSeverity,
		float BaseHeat,
		float AppliedHeat,
		float PreviousHeat,
		int32 PreviousWantedLevel,
		bool bWantedHeatEligible,
		const FString& HeatReason,
		bool bEscalationFloorApplied,
		const FString& EscalationFloorReason) const;
	void LogStage3CrimeEvent(
		const FCrimeEvent& CrimeEvent,
		float IncomingSeverity,
		float BaseHeat,
		float AppliedHeat,
		float PreviousHeat,
		int32 PreviousWantedLevel,
		bool bWantedHeatEligible,
		bool bSuppressedWantedHeat,
		const FString& HeatReason,
		bool bEscalationFloorApplied,
		const FString& EscalationFloorReason) const;
	void LogWantedLevelChanged(int32 PreviousWantedLevel, int32 NewWantedLevel) const;
	void LogPoliceEngagementHold(FName Reason) const;
	void LogPoliceEngagementIgnored(FName Reason, AActor* SourceActor, float DistanceToTarget, const FString& IgnoreReason) const;
	void LogStage2PoliceEngagement(
		const FString& Event,
		AActor* SourceActor,
		AActor* TargetActor,
		float DistanceToTarget,
		const FString& Reason) const;
	void PruneExpiredPoliceEngagementSources(float CurrentTimeSeconds);
	void PruneExpiredPoliceResponsePendingSources(float CurrentTimeSeconds);
	float GetPoliceEngagementHoldRemainingSeconds() const;
	float GetPoliceResponsePendingHoldRemainingSeconds() const;
	bool HasActivePoliceResponsePending() const;
	int32 ResolvePoliceEngagementMinimumWantedLevel(float DistanceToTarget, bool bExistingActiveSource) const;
	float ResolvePoliceResponsePendingMaxDistance() const;
	float ResolvePoliceResponsePendingHeatFloor() const;
	int32 GetActivePoliceEngagementMinimumWantedLevel() const;
	void ResetPoliceEngagementState();
	int32 DispatchMassCrowdStimulus(
		const FCrimeEvent& CrimeEvent,
		ENPCThreatStimulusType StimulusType,
		float StimulusRadius,
		float StimulusStrength,
		float AffectChance);
	int32 ClearMassCrowdStimulus(
		const FCrimeEvent& CrimeEvent,
		ENPCThreatStimulusType StimulusType,
		float ClearRadius);
	void RecalculateWantedLevel();
	void CullExpiredEvents();

private:
	UPROPERTY(Transient)
	float CurrentHeat = 0.0f;

	UPROPERTY(Transient)
	int32 WantedLevel = 0;

	UPROPERTY(Transient)
	TArray<FCrimeEvent> RecentCrimeEvents;

	FMassEntityQuery CrowdStimulusQuery;
	float AccumulatedCrimeTickDeltaSeconds = 0.0f;
	float GunshotHeatWindowStartTimeSeconds = -1000.0f;
	float GunshotHeatInWindow = 0.0f;
	float LastGunshotTimeSeconds = -1000.0f;
	int32 GunshotBurstShotCount = 0;
	float PoliceEngagementHoldUntilTimeSeconds = -1000.0f;
	float PoliceResponsePendingHoldUntilTimeSeconds = -1000.0f;
	float LastPoliceEngagementLogTimeSeconds = -1000.0f;
	float LastPoliceEngagementIgnoredLogTimeSeconds = -1000.0f;
	float LastPoliceResponsePendingLogTimeSeconds = -1000.0f;
	float NearestPoliceEngagementDistance = -1.0f;
	float NearestPoliceResponsePendingDistance = -1.0f;
	int32 ActivePoliceEngagementSourceCount = 0;
	int32 ActivePoliceResponsePendingSourceCount = 0;
	int32 ActivePoliceEngagementMinimumWantedLevel = 0;
	FName LastPoliceEngagementReason = NAME_None;
	FName LastPoliceResponsePendingReason = NAME_None;
	FString LastWantedDecayBlockReason = TEXT("None");
	bool bSuppressPoliceEngagementUntilNextCrime = false;
	TMap<TObjectKey<AActor>, FPoliceEngagementSourceState> PoliceEngagementSources;
	TMap<TObjectKey<AActor>, FPoliceResponsePendingSourceState> PoliceResponsePendingSources;
	TMap<TObjectKey<AActor>, float> CivilianHitCrimeTimeByVictim;
	TSet<TObjectKey<AActor>> CivilianKilledCrimeVictims;
	TMap<TObjectKey<AActor>, float> PoliceHitCrimeTimeByVictim;
	TSet<TObjectKey<AActor>> PoliceKilledCrimeVictims;
	TMap<TObjectKey<AActor>, float> PoliceVehicleHitCrimeTimeByVehicle;
	TSet<TObjectKey<AActor>> PoliceVehicleDestroyedCrimeVictims;
	bool bCrowdStimulusQueryConfigured = false;
	bool bCrimeDebugLogInitialized = false;
};
