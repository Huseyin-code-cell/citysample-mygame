#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PoliceTrafficCrowdProfile.generated.h"

UCLASS(BlueprintType)
class CITYSAMPLE_API UPoliceTrafficCrowdProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traffic", meta = (ClampMin = "0.0", Units = "cm"))
	float SirenYieldRadius = 3600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traffic", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LocalTrafficReductionAlpha = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traffic", meta = (ClampMin = "0.0", Units = "s"))
	float TrafficInfluenceRefreshSeconds = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Traffic", meta = (ClampMin = "1", ClampMax = "8"))
	int32 MaxTrafficYieldSources = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd")
	bool bEnableCivilianFleeStimulus = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd", meta = (ClampMin = "1", ClampMax = "5"))
	int32 MinimumWantedLevelForFlee = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd", meta = (ClampMin = "0.0", Units = "cm"))
	float CivilianFleeRadius = 2800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd", meta = (ClampMin = "0.0"))
	float CivilianPanicStrength = 1.0f;
};
