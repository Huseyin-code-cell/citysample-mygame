#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "BuildingDefinition.generated.h"

class ABaseBuildingActor;
class UProductionRecipeDefinition;
class UProductionStationDefinition;
class UStaticMesh;

UCLASS(BlueprintType, meta = (DisplayName = "Bina Tanimi"))
class CITYSAMPLE_API UBuildingDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Bina", meta = (DisplayName = "Bina Kimligi Al"))
	FName GetBuildingId() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina", meta = (DisplayName = "Bina Kimligi"))
	FName BuildingId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Spawn", meta = (DisplayName = "Bina Actor Sinifi"))
	TSubclassOf<ABaseBuildingActor> BuildingActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Yerlestirme", meta = (DisplayName = "Onizleme Meshi"))
	TSoftObjectPtr<UStaticMesh> PreviewMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Maliyet", meta = (DisplayName = "Kurulum Maliyeti"))
	TArray<FBaseResourceAmount> BuildCost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Saglik", meta = (ClampMin = "1.0", DisplayName = "Maksimum Saglik"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Insa", meta = (ClampMin = "0.01", DisplayName = "Insa Suresi Saniye"))
	float BuildDurationSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Uretim", meta = (DisplayName = "Varsayilan Tarif"))
	TObjectPtr<UProductionRecipeDefinition> DefaultRecipe = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Uretim", meta = (DisplayName = "Varsayilan Tarifi Otomatik Baslat"))
	bool bAutoStartDefaultRecipe = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Uretim", meta = (DisplayName = "Uretim Istasyonu"))
	TObjectPtr<UProductionStationDefinition> ProductionStation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bina|Depo", meta = (ClampMin = "0", DisplayName = "Depo Kapasitesi"))
	int32 StorageCapacity = 0;
};
