#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BuildingCatalogDefinition.generated.h"

class UBuildingDefinition;
class UBuildingPieceDefinition;

UCLASS(BlueprintType, meta = (DisplayName = "Bina Katalogu"))
class CITYSAMPLE_API UBuildingCatalogDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Varsayilan Binayi Al"))
	UBuildingDefinition* GetDefaultBuildingDefinition() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Varsayilan Yapi Parcasini Al"))
	UBuildingPieceDefinition* GetDefaultBuildingPieceDefinition() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Katalog", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Katalog", meta = (DisplayName = "Binalar"))
	TArray<TObjectPtr<UBuildingDefinition>> Buildings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Katalog", meta = (DisplayName = "Yapi Parcalari"))
	TArray<TObjectPtr<UBuildingPieceDefinition>> BuildingPieces;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Katalog", meta = (ClampMin = "0", DisplayName = "Varsayilan Bina Indeksi"))
	int32 DefaultBuildingIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Katalog", meta = (ClampMin = "0", DisplayName = "Varsayilan Yapi Parcasi Indeksi"))
	int32 DefaultBuildingPieceIndex = 0;
};
