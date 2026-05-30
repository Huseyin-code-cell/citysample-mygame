#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "CombatTargetTrailSubsystem.generated.h"

class AActor;
class FSubsystemCollectionBase;

USTRUCT(BlueprintType)
struct FCombatTargetTrailPoint
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	float TimeSeconds = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 Serial = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct FCombatTargetTrailHuntResult
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	float AgeSeconds = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 Serial = INDEX_NONE;
};

USTRUCT(BlueprintType)
struct FCombatTargetTrailDebugInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 PointCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 FreshPointCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 OldestSerial = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	int32 NewestSerial = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat Trail")
	float NewestAgeSeconds = -1.0f;
};

UCLASS()
class CITYSAMPLE_API UCombatTargetTrailSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	bool FindTrailHuntPoint(
		const AActor* TargetActor,
		const FVector& SearchAnchor,
		int32 AfterSerial,
		int32 LookAheadPoints,
		float MaxAgeSeconds,
		float MinDistanceFromAnchor,
		FCombatTargetTrailHuntResult& OutResult) const;

	bool GetTrailDebugInfo(
		const AActor* TargetActor,
		float MaxAgeSeconds,
		FCombatTargetTrailDebugInfo& OutInfo) const;

	void ReportTrailHuntTarget(
		const AActor* HunterActor,
		const AActor* TargetActor,
		const FVector& HuntLocation,
		int32 TrailSerial);

	void ClearAllTrails();

private:
	struct FCombatTargetTrailData
	{
		TWeakObjectPtr<const AActor> TargetActor;
		TArray<FCombatTargetTrailPoint> Points;
		FVector LastRecordedLocation = FVector::ZeroVector;
		float LastRecordedTimeSeconds = -1000.0f;
		int32 NextSerial = 0;
		bool bHasRecordedLocation = false;
	};

	struct FCombatTrailDebugTarget
	{
		TWeakObjectPtr<const AActor> HunterActor;
		TWeakObjectPtr<const AActor> TargetActor;
		FVector Location = FVector::ZeroVector;
		float LastUpdateTimeSeconds = -1000.0f;
		int32 TrailSerial = INDEX_NONE;
	};

	void SamplePlayerTrail();
	void RecordTargetTrailPoint(const AActor& TargetActor, const FVector& RawLocation, float CurrentTimeSeconds);
	void PruneTrail(FCombatTargetTrailData& TrailData, float CurrentTimeSeconds);
	void PruneInvalidTrails();
	void DrawDebugTrails(float CurrentTimeSeconds);
	bool ProjectTrailLocationToNavigation(const FVector& RawLocation, FVector& OutProjectedLocation) const;
	bool ShouldRunForWorld() const;

private:
	TMap<FObjectKey, FCombatTargetTrailData> TargetTrails;
	TMap<FObjectKey, FCombatTrailDebugTarget> DebugHuntTargets;
	float NextPlayerSampleTimeSeconds = 0.0f;
	float NextTrailPruneTimeSeconds = 0.0f;
};
