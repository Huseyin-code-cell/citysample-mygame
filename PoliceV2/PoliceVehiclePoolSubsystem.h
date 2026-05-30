#pragma once

#include "CoreMinimal.h"
#include "MyGame/PoliceV2/PolicePursuitV2Types.h"
#include "Subsystems/WorldSubsystem.h"
#include "Tickable.h"
#include "PoliceVehiclePoolSubsystem.generated.h"

class ACitySampleVehicleBase;
class UPoliceVehiclePoolProfile;

UENUM()
enum class EPoliceVehiclePoolEntryState : uint8
{
	PooledHidden,
	Staging,
	Active,
	RetireVisualPending
};

USTRUCT()
struct FPoliceVehiclePoolEntry
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<ACitySampleVehicleBase> Vehicle = nullptr;

	UPROPERTY(Transient)
	EPoliceVehiclePoolEntryState State = EPoliceVehiclePoolEntryState::PooledHidden;

	UPROPERTY(Transient)
	float StageStartTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	FTransform StageTransform = FTransform::Identity;

	UPROPERTY(Transient)
	FPolicePursuitV2SpawnLaneGraphInfo StageLaneGraphInfo;

	UPROPERTY(Transient)
	float RetireFinishTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	FString PendingReturnReason;

	UPROPERTY(Transient)
	bool bDiscardOnVisualRetireComplete = false;
};

USTRUCT()
struct FPoliceDestroyedVehicleWreck
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<ACitySampleVehicleBase> Vehicle = nullptr;

	UPROPERTY(Transient)
	float MinCleanupTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	float ForceCleanupTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	FString Reason;

	UPROPERTY(Transient)
	float VisualRetireFinishTimeSeconds = -1000.0f;

	UPROPERTY(Transient)
	bool bVisualRetireStarted = false;

	UPROPERTY(Transient)
	FString VisualRetireFunctionName;
};

UCLASS()
class CITYSAMPLE_API UPoliceVehiclePoolSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

	void PrewarmForWantedLevel(int32 WantedLevel);
	ACitySampleVehicleBase* AcquireVehicle(
		const FTransform& SpawnTransform,
		const FPolicePursuitV2SpawnLaneGraphInfo& SpawnLaneGraphInfo,
		FString* OutReason,
		FPolicePursuitV2SpawnLaneGraphInfo* OutAcquiredLaneGraphInfo = nullptr);
	void ReturnVehicle(ACitySampleVehicleBase* Vehicle, const FString& Reason);
	bool IsPoolVehicle(const ACitySampleVehicleBase* Vehicle) const;

private:
	const UPoliceVehiclePoolProfile* ResolvePoolProfile() const;
	bool IsPoolEnabled() const;
	bool CanManagePoolActors() const;
	void EnsureWarmPool(int32 DesiredCount);
	ACitySampleVehicleBase* CreatePoolVehicle(const UPoliceVehiclePoolProfile& Profile);
	int32 FindEntryIndex(const ACitySampleVehicleBase* Vehicle) const;
	FPoliceVehiclePoolEntry* FindEntry(const ACitySampleVehicleBase* Vehicle);
	const FPoliceVehiclePoolEntry* FindEntry(const ACitySampleVehicleBase* Vehicle) const;
	FPoliceVehiclePoolEntry* FindAvailableEntry(const UPoliceVehiclePoolProfile& Profile);
	bool StageVehicleForUse(
		FPoliceVehiclePoolEntry& Entry,
		const FTransform& SpawnTransform,
		const FPolicePursuitV2SpawnLaneGraphInfo& SpawnLaneGraphInfo,
		const UPoliceVehiclePoolProfile& Profile,
		FString* OutReason = nullptr);
	void HideVehicleInPool(FPoliceVehiclePoolEntry& Entry, const UPoliceVehiclePoolProfile& Profile, const FString& Reason);
	void BeginVisualRetireToPool(FPoliceVehiclePoolEntry& Entry, const UPoliceVehiclePoolProfile& Profile, const FString& Reason);
	void BeginDestroyedVehicleRetireToPool(FPoliceVehiclePoolEntry& Entry, const UPoliceVehiclePoolProfile& Profile, const FString& Reason);
	void CompleteVisualRetireToPool(int32 EntryIndex, const UPoliceVehiclePoolProfile& Profile);
	void TickDestroyedVehicleWrecks(float CurrentTimeSeconds, const UPoliceVehiclePoolProfile& Profile);
	void DiscardDestroyedVehicleWreck(int32 WreckIndex, const FString& TriggerReason, const UPoliceVehiclePoolProfile& Profile, float CurrentTimeSeconds);
	bool IsDestroyedVehicleWreckReadyForDiscard(const FPoliceDestroyedVehicleWreck& Wreck, const UPoliceVehiclePoolProfile& Profile, float CurrentTimeSeconds, FString* OutReason) const;
	bool IsDestroyedVehicleWreck(const ACitySampleVehicleBase* Vehicle) const;
	bool IsDestroyedVehicleRetireReason(const FString& Reason) const;
	bool ShouldUseVisualRetireForReason(const UPoliceVehiclePoolProfile& Profile, const FString& Reason) const;
	bool TryTriggerVisualRetireFunction(ACitySampleVehicleBase* Vehicle, const UPoliceVehiclePoolProfile& Profile, FString& OutFunctionName) const;
	bool IsVehicleReadyForCheckout(const ACitySampleVehicleBase& Vehicle, const UPoliceVehiclePoolProfile& Profile, FString* OutReason) const;
	void SuppressVehicleInteractionCamera(ACitySampleVehicleBase* Vehicle) const;
	void RepairVehicleVisualAttachments(ACitySampleVehicleBase* Vehicle);
	void AppendPoolLog(const FString& Line) const;

	UPROPERTY(Transient)
	TArray<FPoliceVehiclePoolEntry> PoolEntries;

	UPROPERTY(Transient)
	TArray<FPoliceDestroyedVehicleWreck> DestroyedVehicleWrecks;

	int32 DesiredWarmPoolCount = 0;
};
