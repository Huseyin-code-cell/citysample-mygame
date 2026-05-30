#pragma once

#include "CoreMinimal.h"
#include "PolicePursuitV2Types.generated.h"

UENUM(BlueprintType)
enum class EPolicePursuitV2Aggression : uint8
{
	Restrained UMETA(DisplayName = "Restrained"),
	Standard UMETA(DisplayName = "Standard"),
	HardRealistic UMETA(DisplayName = "Hard Realistic")
};

UENUM(BlueprintType)
enum class EPolicePursuitV2UnitRole : uint8
{
	Follower UMETA(DisplayName = "Follower"),
	Interceptor UMETA(DisplayName = "Interceptor"),
	Pressure UMETA(DisplayName = "Pressure"),
	Search UMETA(DisplayName = "Search"),
	Roadblock UMETA(DisplayName = "Roadblock"),
	Transport UMETA(DisplayName = "Transport")
};

UENUM(BlueprintType)
enum class EPolicePursuitV2VehicleState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Dispatching UMETA(DisplayName = "Dispatching"),
	Pursuing UMETA(DisplayName = "Pursuing"),
	Searching UMETA(DisplayName = "Searching"),
	Roadblock UMETA(DisplayName = "Roadblock"),
	Dismounting UMETA(DisplayName = "Dismounting"),
	PlayerStolen UMETA(DisplayName = "Player Stolen"),
	Disabled UMETA(DisplayName = "Disabled")
};

UENUM(BlueprintType)
enum class EPolicePursuitV2DebugVerbosity : uint8
{
	Off UMETA(DisplayName = "Off"),
	Errors UMETA(DisplayName = "Errors"),
	Normal UMETA(DisplayName = "Normal"),
	Verbose UMETA(DisplayName = "Verbose")
};

USTRUCT(BlueprintType)
struct FPolicePursuitV2SpawnLaneGraphInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	int32 ZoneGraphDataIndex = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	int32 ZoneGraphDataGeneration = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	int32 LaneIndex = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	float DistanceAlongLane = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	FVector LaneLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Police V2|Spawn")
	FVector LaneDirection = FVector::ForwardVector;

	bool IsValid() const
	{
		return ZoneGraphDataIndex >= 0 && ZoneGraphDataGeneration > 0 && LaneIndex >= 0;
	}

	void Reset()
	{
		ZoneGraphDataIndex = INDEX_NONE;
		ZoneGraphDataGeneration = 0;
		LaneIndex = INDEX_NONE;
		DistanceAlongLane = 0.0f;
		LaneLocation = FVector::ZeroVector;
		LaneDirection = FVector::ForwardVector;
	}

	FString ToDebugString() const
	{
		return IsValid()
			? FString::Printf(TEXT("[%d:%d/%d]"), ZoneGraphDataIndex, ZoneGraphDataGeneration, LaneIndex)
			: FString(TEXT("Invalid"));
	}
};
