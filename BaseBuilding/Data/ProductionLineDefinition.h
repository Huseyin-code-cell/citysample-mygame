#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ProductionLineDefinition.generated.h"

class UBuildingCatalogDefinition;
class UBuildingDefinition;
class UProductionRecipeDefinition;
class UProductionStationDefinition;
class UResourceDefinition;

USTRUCT(BlueprintType, meta = (DisplayName = "Uretim Hatti Bina Asamasi"))
struct CITYSAMPLE_API FProductionLineBuildingStage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Asama Kimligi"))
	FName StageId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Bina"))
	TObjectPtr<UBuildingDefinition> Building = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Zorunlu"))
	bool bRequired = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (ClampMin = "0", DisplayName = "Sira"))
	int32 Order = 0;
};

UCLASS(BlueprintType, meta = (DisplayName = "Uretim Hatti Tanimi"))
class CITYSAMPLE_API UProductionLineDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim Hatti", meta = (DisplayName = "Hat Kimligi Al"))
	FName GetLineId() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Hat Kimligi"))
	FName LineId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Kaynaklar"))
	TArray<TObjectPtr<UResourceDefinition>> Resources;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Istasyonlar"))
	TArray<TObjectPtr<UProductionStationDefinition>> Stations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Tarifler"))
	TArray<TObjectPtr<UProductionRecipeDefinition>> Recipes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Bina Asamalari"))
	TArray<FProductionLineBuildingStage> BuildingStages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Uretim Hatti", meta = (DisplayName = "Katalog"))
	TObjectPtr<UBuildingCatalogDefinition> Catalog = nullptr;
};
