#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CodexMinimapMapDataAsset.generated.h"

class UTexture2D;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCodexMinimapCalibrationPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Calibration")
	FName PointId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Calibration", meta = (ForceUnits = "cm"))
	FVector2D WorldLocation = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Calibration", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	FVector2D MapUV = FVector2D(0.5f, 0.5f);
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UCodexMinimapMapDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UCodexMinimapMapDataAsset();

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|World")
	FVector2D GetResolvedWorldCenter() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|World")
	FVector2D GetResolvedWorldSize() const;

	bool TryProjectWorldToMapUV(const FVector2D& WorldLocation, FVector2D& OutMapUV) const;
	bool GetCalibrationMetrics(int32& OutPointCount, float& OutRmsErrorUV, float& OutMaxErrorUV, FName& OutWorstPointId) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Map")
	TObjectPtr<UTexture2D> MapTexture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual")
	bool bUseMapSurfaceMaterial = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (EditCondition = "bUseMapSurfaceMaterial"))
	TObjectPtr<UMaterialInterface> MapSurfaceMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (EditCondition = "bUseMapSurfaceMaterial"))
	FLinearColor MapTint = FLinearColor(0.86f, 0.90f, 0.92f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (ClampMin = "0.0", ClampMax = "4.0", EditCondition = "bUseMapSurfaceMaterial"))
	float MapBrightness = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "bUseMapSurfaceMaterial"))
	float MapMaterialOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (ClampMin = "0.0", ClampMax = "0.45"))
	float MapEdgeFadeFraction = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MapVignetteStrength = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|CitySample")
	bool bUseCitySampleWorldInfoProjection = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|CitySample", meta = (EditCondition = "bUseCitySampleWorldInfoProjection"))
	bool bUseCitySampleWorldInfoMapTexture = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|CitySample", meta = (ClampMin = "0.0", ForceUnits = "cm", EditCondition = "bUseCitySampleWorldInfoProjection"))
	float MinimumCitySampleWorldInfoBoundsSize = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World", meta = (ForceUnits = "cm"))
	FVector2D WorldCenter = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	FVector2D WorldSize = FVector2D(50000.0f, 50000.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World|Bounds")
	bool bUseExplicitWorldBounds = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World|Bounds", meta = (ForceUnits = "cm", EditCondition = "bUseExplicitWorldBounds"))
	FVector2D WorldMin = FVector2D(-25000.0f, -25000.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World|Bounds", meta = (ForceUnits = "cm", EditCondition = "bUseExplicitWorldBounds"))
	FVector2D WorldMax = FVector2D(25000.0f, 25000.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World", meta = (ForceUnits = "deg"))
	float MapRotationDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|World")
	bool bInvertMapY = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Calibration")
	bool bUseCalibrationPoints = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Calibration", meta = (TitleProperty = "PointId"))
	TArray<FCodexMinimapCalibrationPoint> CalibrationPoints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Calibration", meta = (ClampMin = "0.0"))
	float CalibrationErrorWarningUV = 0.015f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Zoom", meta = (ClampMin = "500.0", ForceUnits = "cm"))
	float DefaultViewWorldSize = 8500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Zoom", meta = (ClampMin = "500.0", ForceUnits = "cm"))
	float MinViewWorldSize = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Zoom", meta = (ClampMin = "500.0", ForceUnits = "cm"))
	float MaxViewWorldSize = 18000.0f;
};
