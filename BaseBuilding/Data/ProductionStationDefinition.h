#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "ProductionStationDefinition.generated.h"

UCLASS(BlueprintType, meta = (DisplayName = "Uretim Istasyonu Tanimi"))
class CITYSAMPLE_API UProductionStationDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Istasyon Kimligi Al"))
	FName GetStationId() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Istasyon Etiketi Var Mi"))
	bool HasStationTag(FName StationTag) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon", meta = (DisplayName = "Istasyon Kimligi"))
	FName StationId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon", meta = (DisplayName = "Istasyon Etiketleri"))
	TArray<FName> StationTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon|Uretim", meta = (ClampMin = "0.01", DisplayName = "Uretim Hizi Carpani"))
	float ProductionSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon|Uretim", meta = (ClampMin = "1", DisplayName = "Ayni Anda Is Kapasitesi"))
	int32 WorkCapacity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon|Depo", meta = (ClampMin = "0", DisplayName = "Depo Kapasitesi"))
	int32 StorageCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Istasyon|Baslatma", meta = (DisplayName = "Baslatma Maliyeti"))
	TArray<FBaseResourceAmount> StartupCost;
};
