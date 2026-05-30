#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PoliceVehiclePoolProfile.generated.h"

class ACitySampleVehicleBase;

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FPoliceVehiclePoolWantedRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wanted", meta = (ClampMin = "1", ClampMax = "5"))
	int32 WantedLevel = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "0", ClampMax = "100"))
	int32 WarmPoolCount = 8;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UPoliceVehiclePoolProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPoliceVehiclePoolProfile();

	int32 GetWarmPoolCountForWantedLevel(int32 WantedLevel) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool")
	bool bEnableVehiclePool = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool")
	bool bAllowDirectSpawnFallback = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool")
	TSoftClassPtr<ACitySampleVehicleBase> VehicleClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "0", ClampMax = "100"))
	int32 WarmPoolCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = "1", ClampMax = "100"))
	int32 MaxPoolCapacity = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool")
	TArray<FPoliceVehiclePoolWantedRule> WantedWarmPoolRules;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging", meta = (ClampMin = "0.0", Units = "s"))
	float MinStageSettleSeconds = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging", meta = (ClampMin = "0.1", Units = "s"))
	float ReadyCheckTimeoutSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging", meta = (ClampMin = "0", ClampMax = "8"))
	int32 RequiredWheelContactCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging")
	bool bRequireMeshBoundsValid = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging")
	bool bRepairVisualAttachmentsOnStage = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Staging", meta = (Units = "cm"))
	FVector HiddenPoolLocation = FVector(0.0f, 0.0f, -50000.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual")
	bool bUseVisualRetireForDisabledVehicles = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual", meta = (ClampMin = "0.0", Units = "s"))
	float VisualRetireDelaySeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual")
	bool bDiscardVehicleAfterTriggeredVisualRetire = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destroyed Wreck Cleanup", meta = (ClampMin = "0.0", Units = "s"))
	float DestroyedVehicleWreckMinLifetimeSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destroyed Wreck Cleanup", meta = (ClampMin = "0.0", Units = "s"))
	float DestroyedVehicleWreckForceCleanupSeconds = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destroyed Wreck Cleanup", meta = (ClampMin = "0.0", Units = "cm"))
	float DestroyedVehicleWreckCleanupDistance = 6000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Destroyed Wreck Cleanup", meta = (ClampMin = "0.0", Units = "s"))
	float DestroyedVehicleWreckRecentlyRenderedGraceSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual")
	bool bDisableCollisionDuringVisualRetire = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual")
	TArray<FName> VisualRetireFunctionNames;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Retire Visual")
	TArray<FName> VisualRetireReasonTokens;
};
