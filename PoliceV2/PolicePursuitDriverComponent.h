#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PolicePursuitDriverComponent.generated.h"

class ACitySampleVehicleBase;
class UChaosWheeledVehicleMovementComponent;
class UPoliceVehicleBehaviorProfile;

enum class EPolicePursuitV2SteeringMode : uint8
{
	DirectFallback,
	CloseRangeAggressive,
	Mixed,
	LaneBiased,
	LaneBiasedTrafficQueued
};

UCLASS(ClassGroup=(Police), meta=(BlueprintSpawnableComponent))
class CITYSAMPLE_API UPolicePursuitDriverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPolicePursuitDriverComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void StartPursuit(AActor* NewTarget, const UPoliceVehicleBehaviorProfile* NewBehaviorProfile, float SearchDurationSeconds);
	void StopPursuit();

	UFUNCTION(BlueprintPure, Category = "Police V2")
	bool IsPursuitActive() const { return bPursuitActive; }

	bool IsRecentLaneGuidedPursuit(float CurrentTimeSeconds, float MaxAgeSeconds) const;
	bool IsRecentLaneTrafficQueuedPursuit(float CurrentTimeSeconds, float MaxAgeSeconds) const;
	bool WasRecentPursuitTargetPedestrian(float CurrentTimeSeconds, float MaxAgeSeconds) const;
	bool HasPursuitReadinessFailure(FString* OutReason = nullptr) const;
	FString GetRecentPursuitSteeringDebugString() const;

private:
	ACitySampleVehicleBase* GetOwnerVehicle() const;
	const UPoliceVehicleBehaviorProfile* GetBehaviorProfile() const;
	AActor* ResolveEffectiveTargetActor(AActor* Candidate) const;
	bool HasLineOfSightToTarget(AActor* TargetActor) const;
	bool ResolveDesiredTargetLocation(float CurrentTimeSeconds, FVector& OutLocation, bool& bOutSearching, bool& bOutHasLineOfSight);
	bool ResolveLaneAwarePursuitTarget(const FVector& RawDesiredLocation, bool bSearching, bool bHasLineOfSight, float CurrentTimeSeconds, FVector& OutLocation);
	bool IsPursuitPathBlocked(const FVector& FromLocation, const FVector& ToLocation, float ProbeRadius, float MaxProbeDistance, FString& OutReason, bool* bOutDynamicVehicleOrPawnBlocker = nullptr) const;
	void RecordPursuitSteeringDecision(EPolicePursuitV2SteeringMode Mode, float CurrentTimeSeconds, bool bTargetIsPedestrian, const FString& FallbackReason);
	bool IsVehicleReadyForPursuit(const ACitySampleVehicleBase& Vehicle, FString* OutReason = nullptr) const;
	int32 ResolveCurrentWantedLevel() const;
	bool ShouldUseLowWantedContainment(int32 WantedLevel) const;
	bool ShouldRequestPoliceDismount(const ACitySampleVehicleBase& Vehicle, float Distance, float Speed, int32 WantedLevel, bool bSearching) const;
	float ComputeObstacleAvoidanceSteering(const FVector& Forward, const FVector& Right, float& InOutBrake) const;
	void ApplyPursuitInput(float DeltaTime, const FVector& DesiredLocation, bool bSearching);
	void EnableReverseAsBrakeForPursuit(ACitySampleVehicleBase& Vehicle);
	void RestoreReverseAsBrakeAfterPursuit();
	void ReportCrimePressure(AActor* TargetActor, bool bHasLineOfSight, bool bSearching, float CurrentTimeSeconds);
	void ApplyVehicleInputs(ACitySampleVehicleBase& Vehicle, float Throttle, float Brake, bool bHandBrake, float Steering, bool bSetSteering) const;
	void LogVehicleTelemetry(const ACitySampleVehicleBase& Vehicle, const FVector& DesiredLocation, bool bSearching, float Throttle, float Brake, bool bHandBrake, float Steering, float Distance, float TargetSpeed, bool bCanBrakeWithoutReverse, int32 WantedLevel, bool bLowWantedContainment);
	void LogVehicleComponentTelemetry(const ACitySampleVehicleBase& Vehicle) const;
	void AppendTelemetryLog(const FString& FileName, const FString& Line) const;
	void AppendLanePursuitLog(const FString& Line) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> TargetActor;

	UPROPERTY(Transient)
	TObjectPtr<UPoliceVehicleBehaviorProfile> BehaviorProfile = nullptr;

	UPROPERTY(Transient)
	FVector LastKnownTargetLocation = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector LastKnownTargetVelocity = FVector::ZeroVector;

	UPROPERTY(Transient)
	float LastSeenTargetTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float SearchDurationSeconds = 12.0f;

	UPROPERTY(Transient)
	float StuckAccumulatedSeconds = 0.0f;

	UPROPERTY(Transient)
	float ReverseRecoveryUntilTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float PursuitStartTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float VehicleReadyDeadlineTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float NextTelemetryLogTimeSeconds = 0.0f;

	UPROPERTY(Transient)
	float NextComponentTelemetryLogTimeSeconds = 0.0f;

	UPROPERTY(Transient)
	float NextLanePursuitLogTimeSeconds = 0.0f;

	UPROPERTY(Transient)
	float NextCrimePressureReportTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float NextDismountAttemptTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float NextSeatAttachmentTargetDebugLogTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<UChaosWheeledVehicleMovementComponent> ReverseAsBrakeMovementComponent;

	EPolicePursuitV2SteeringMode LastPursuitSteeringMode = EPolicePursuitV2SteeringMode::DirectFallback;
	float LastPursuitSteeringDecisionTimeSeconds = -1000.0f;
	bool bLastPursuitTargetWasPedestrian = false;
	FString LastPursuitSteeringFallbackReason = TEXT("None");
	FString VehicleReadinessFailureReason = TEXT("None");
	bool bHasOriginalReverseAsBrake = false;
	bool bOriginalReverseAsBrake = false;

	UPROPERTY(Transient)
	bool bPursuitActive = false;

	UPROPERTY(Transient)
	bool bVehicleReadyForInput = false;

	UPROPERTY(Transient)
	bool bVehicleReadinessFailed = false;
};
