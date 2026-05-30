#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PoliceVehicleBehaviorProfile.generated.h"

UCLASS(BlueprintType)
class CITYSAMPLE_API UPoliceVehicleBehaviorProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase", meta = (ClampMin = "300.0", Units = "cm"))
	float DesiredFollowDistance = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase", meta = (ClampMin = "200.0", Units = "cm"))
	float CloseBrakeDistance = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase", meta = (ClampMin = "1000.0", Units = "cm/s"))
	float MaxChaseSpeed = 5200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase", meta = (ClampMin = "500.0", Units = "cm/s"))
	float MaxSearchSpeed = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containment", meta = (ClampMin = "1", ClampMax = "5"))
	int32 LowWantedContainmentMaxWantedLevel = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containment", meta = (ClampMin = "500.0", Units = "cm"))
	float LowWantedContainmentStopDistance = 1700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containment", meta = (ClampMin = "1000.0", Units = "cm"))
	float LowWantedContainmentSlowDistance = 4200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containment", meta = (ClampMin = "500.0", Units = "cm/s"))
	float LowWantedContainmentMaxSpeed = 2200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containment", meta = (ClampMin = "0.0", Units = "cm/s"))
	float LowWantedContainmentCrawlSpeed = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Control", meta = (ClampMin = "0.1"))
	float SteeringSensitivity = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Control", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ThrottleResponse = 0.82f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Control", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BrakeResponse = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception", meta = (ClampMin = "20.0", Units = "cm"))
	float TargetSightProbeHeight = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avoidance", meta = (ClampMin = "100.0", Units = "cm"))
	float ObstacleLookAheadDistance = 1150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avoidance", meta = (ClampMin = "20.0", Units = "cm"))
	float ObstacleSweepRadius = 135.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Avoidance", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ObstacleAvoidanceSteering = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery", meta = (ClampMin = "0.0", Units = "cm/s"))
	float StuckSpeedThreshold = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery", meta = (ClampMin = "0.1", Units = "s"))
	float StuckTimeToReverse = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery", meta = (ClampMin = "0.1", Units = "s"))
	float ReverseRecoverySeconds = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery")
	bool bAllowReverseRecovery = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire")
	bool bRetireIneffectiveUnits = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.0", Units = "deg"))
	float FlippedRetireRollThreshold = 105.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.1", Units = "s"))
	float FlippedRetireSeconds = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.0", Units = "cm/s"))
	float FlippedRetireMaxSpeed = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.1", Units = "s"))
	float IneffectiveSampleIntervalSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.0", Units = "cm"))
	float IneffectiveMinProgressDistance = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.1", Units = "s"))
	float IneffectiveRetireSeconds = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recovery|Retire", meta = (ClampMin = "0.0", Units = "cm"))
	float IneffectiveMinTargetDistance = 2200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roles", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InterceptWeight = 0.62f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roles", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlankWeight = 0.45f;
};
