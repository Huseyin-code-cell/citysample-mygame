#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/PoliceV2/PolicePursuitV2Types.h"
#include "PoliceWantedResponseProfile.generated.h"

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FPoliceWantedLevelResponseRule
{
	GENERATED_BODY()

	FPoliceWantedLevelResponseRule() = default;

	FPoliceWantedLevelResponseRule(
		int32 InWantedLevel,
		int32 InTargetUnitCount,
		float InDispatchDelaySeconds,
		float InSpawnDistance,
		float InSpawnDistanceJitter,
		float InSearchDurationSeconds,
		float InEngagementHoldSeconds,
		EPolicePursuitV2Aggression InAggression,
		bool bInAllowPIT,
		bool bInAllowRoadblocks,
		bool bInAllowDismount,
		float InMinRoadblockIntervalSeconds,
		float InMinDismountIntervalSeconds)
		: WantedLevel(InWantedLevel)
		, TargetUnitCount(InTargetUnitCount)
		, DispatchDelaySeconds(InDispatchDelaySeconds)
		, SpawnDistance(InSpawnDistance)
		, SpawnDistanceJitter(InSpawnDistanceJitter)
		, SearchDurationSeconds(InSearchDurationSeconds)
		, EngagementHoldSeconds(InEngagementHoldSeconds)
		, Aggression(InAggression)
		, bAllowPIT(bInAllowPIT)
		, bAllowRoadblocks(bInAllowRoadblocks)
		, bAllowDismount(bInAllowDismount)
		, MinRoadblockIntervalSeconds(InMinRoadblockIntervalSeconds)
		, MinDismountIntervalSeconds(InMinDismountIntervalSeconds)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted", meta = (ClampMin = "1", ClampMax = "5"))
	int32 WantedLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "0", ClampMax = "12"))
	int32 TargetUnitCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "0.0", Units = "s"))
	float DispatchDelaySeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "1500.0", Units = "cm"))
	float SpawnDistance = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Response", meta = (ClampMin = "0.0", Units = "cm"))
	float SpawnDistanceJitter = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = "1.0", Units = "s"))
	float SearchDurationSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure", meta = (ClampMin = "0.0", Units = "s"))
	float EngagementHoldSeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure")
	EPolicePursuitV2Aggression Aggression = EPolicePursuitV2Aggression::HardRealistic;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	bool bAllowPIT = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	bool bAllowRoadblocks = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics")
	bool bAllowDismount = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics", meta = (ClampMin = "0.0", Units = "s"))
	float MinRoadblockIntervalSeconds = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tactics", meta = (ClampMin = "0.0", Units = "s"))
	float MinDismountIntervalSeconds = 18.0f;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UPoliceWantedResponseProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPoliceWantedResponseProfile();

	UFUNCTION(BlueprintPure, Category = "Police V2|Wanted")
	FPoliceWantedLevelResponseRule GetRuleForWantedLevel(int32 WantedLevel) const;

	const FPoliceWantedLevelResponseRule* FindRuleForWantedLevel(int32 WantedLevel) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted")
	TArray<FPoliceWantedLevelResponseRule> WantedRules;
};
