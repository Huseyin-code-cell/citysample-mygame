#pragma once

#include "CoreMinimal.h"
#include "MassEntityHandle.h"
#include "MyGame/Crime/CrimeTypes.h"
#include "MyGame/PoliceV2/PolicePursuitV2Types.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "PoliceResponseDirectorSubsystem.generated.h"

class ACitySampleVehicleBase;
class UPolicePursuitDriverComponent;
class UPoliceVehicleAgentComponent;

struct FPolicePursuitV2MassTrafficClaimState
{
	FMassEntityHandle EntityHandle;
	bool bDetachedFromMassTraffic = false;
	bool bHadTrafficTag = false;
	bool bHadParkedTag = false;
	bool bHadDisturbedTag = false;
	bool bHadPlayerVehicleTag = false;
	bool bHadRecyclableTag = false;
};

struct FPolicePursuitV2ActiveUnit
{
	TWeakObjectPtr<ACitySampleVehicleBase> Vehicle;
	TWeakObjectPtr<UPoliceVehicleAgentComponent> Agent;
	TWeakObjectPtr<UPolicePursuitDriverComponent> Driver;
	FPolicePursuitV2MassTrafficClaimState MassTrafficClaimState;
	bool bSpawnedByDirector = false;
	bool bManagedByPool = false;
	FVector LastEffectivenessLocation = FVector::ZeroVector;
	float LastEffectivenessCheckTimeSeconds = -1000.0f;
	float LastProgressSampleTimeSeconds = -1000.0f;
	float IneffectiveAccumulatedSeconds = 0.0f;
	float FlippedAccumulatedSeconds = 0.0f;
};

struct FPolicePursuitV2MassClaimCooldown
{
	TWeakObjectPtr<ACitySampleVehicleBase> Vehicle;
	FMassEntityHandle EntityHandle;
	float ExpireTimeSeconds = -1000.0f;
	FString Reason;
};

struct FPolicePursuitV2PendingRetireVehicle
{
	TWeakObjectPtr<ACitySampleVehicleBase> Vehicle;
	FString Reason;
};

UCLASS()
class CITYSAMPLE_API UPoliceResponseDirectorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void HandleWantedLevelChanged(int32 NewWantedLevel, int32 PreviousWantedLevel);

	UFUNCTION()
	void HandleCrimeEventSubmitted(const FCrimeEvent& CrimeEvent);

	void PrimeActivePursuitRadioChatter(FName Reason);
	void RefreshIncidentTarget();
	void TickWantedResponse(float CurrentTimeSeconds);
	void EnsureResponseUnits(float CurrentTimeSeconds);
	void ClearResponseUnits();
	void PruneInvalidUnits();
	void PruneMassClaimCooldowns(float CurrentTimeSeconds);
	bool IsVehicleRetiredForResponse(const ACitySampleVehicleBase* Vehicle, FString& OutReason) const;
	bool IsVehicleIneffectiveForResponse(FPolicePursuitV2ActiveUnit& Unit, float CurrentTimeSeconds, FString& OutReason) const;
	void RetireResponseUnitAt(int32 UnitIndex, const FString& Reason);
	void RegisterStolenPoliceVehicle(AActor* StolenVehicle);
	AActor* ResolveIncidentTargetActor(AActor* Candidate) const;

	ACitySampleVehicleBase* ClaimExistingPoliceVehicle(float MaxClaimDistanceCm = 0.0f, bool bNearbyPriority = false);
	ACitySampleVehicleBase* SpawnPoliceVehicle(float CurrentTimeSeconds, FPolicePursuitV2SpawnLaneGraphInfo* OutLaneGraphInfo = nullptr);
	TSubclassOf<ACitySampleVehicleBase> ResolvePoliceVehicleClass() const;
	bool IsPotentialPoliceVehicle(ACitySampleVehicleBase* Vehicle) const;
	bool DetachVehicleFromMassTraffic(ACitySampleVehicleBase* Vehicle, FPolicePursuitV2MassTrafficClaimState* OutClaimState) const;
	bool RestoreClaimedMassTrafficVehicle(const FPolicePursuitV2ActiveUnit& Unit, const FString& Reason) const;
	void MarkMassClaimCooldownForVehicle(ACitySampleVehicleBase* Vehicle, const FMassEntityHandle& EntityHandle, const FString& Reason, float CurrentTimeSeconds);
	void MarkMassClaimCooldown(const FPolicePursuitV2ActiveUnit& Unit, const FString& Reason, float CurrentTimeSeconds);
	bool IsMassClaimCoolingDown(const ACitySampleVehicleBase* Vehicle, const FMassEntityHandle& EntityHandle, FString& OutReason) const;
	void PrunePendingRetireCleanupVehicles();
	bool IsVehiclePendingRetireCleanup(const ACitySampleVehicleBase* Vehicle) const;
	void MarkVehiclePendingRetireCleanup(ACitySampleVehicleBase* Vehicle, const FString& Reason);
	bool TryTriggerVehicleRetireDissolve(ACitySampleVehicleBase* Vehicle, FString& OutFunctionName) const;
	void DisableDeadOfficerVehicleForCleanup(ACitySampleVehicleBase* Vehicle, const FString& Reason, float CleanupDelaySeconds, const FString& Source);
	void FinishDeadOfficerVehicleCleanup(TWeakObjectPtr<ACitySampleVehicleBase> Vehicle, FString Reason, bool bTriggeredDissolve, FString TriggeredFunctionName);
	bool PrepareVehicleForPoliceControl(ACitySampleVehicleBase* Vehicle, bool bSpawnedByDirector) const;
	void SuppressVehicleInteractionCamera(ACitySampleVehicleBase* Vehicle) const;
	void RepairSpawnedVehicleVisualAttachments(ACitySampleVehicleBase* Vehicle) const;
	bool FindSpawnTransform(AActor* TargetActor, float SpawnDistance, float SpawnDistanceJitter, FTransform& OutTransform, FPolicePursuitV2SpawnLaneGraphInfo* OutLaneGraphInfo = nullptr, FName ValidationSource = NAME_None) const;
	EPolicePursuitV2UnitRole ChooseRoleForNextUnit();
	UPoliceVehicleAgentComponent* FindOrCreateAgentComponent(ACitySampleVehicleBase* Vehicle) const;
	UPolicePursuitDriverComponent* FindOrCreateDriverComponent(ACitySampleVehicleBase* Vehicle) const;
	void AppendDebugLog(const FString& Line) const;

	UPROPERTY(Transient)
	int32 ActiveWantedLevel = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> ActiveTargetActor;

	TArray<FPolicePursuitV2ActiveUnit> ActiveUnits;
	TArray<FPolicePursuitV2MassClaimCooldown> RecentMassClaimCooldowns;
	TArray<FPolicePursuitV2PendingRetireVehicle> PendingRetireCleanupVehicles;
	float AccumulatedTickSeconds = 0.0f;
	float NextDispatchTimeSeconds = -1000.0f;
	float NextNearbyPoliceClaimTimeSeconds = -1000.0f;
	float NextCrimeResponsePendingReportTimeSeconds = -1000.0f;
	int32 NextUnitRoleIndex = 0;
	bool bIncidentActive = false;
};
