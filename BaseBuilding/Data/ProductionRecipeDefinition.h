#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "ProductionRecipeDefinition.generated.h"

class UBuildingDefinition;

UCLASS(BlueprintType, meta = (DisplayName = "Uretim Tarifi"))
class CITYSAMPLE_API UProductionRecipeDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Tarif Kimligi Al"))
	FName GetRecipeId() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Bina Bu Tarifi Calistirabilir Mi"))
	bool CanRunOnBuildingDefinition(const UBuildingDefinition* CandidateDefinition) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif", meta = (DisplayName = "Tarif Kimligi"))
	FName RecipeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif", meta = (DisplayName = "Tarif Etiketleri"))
	TArray<FName> RecipeTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Girdi", meta = (DisplayName = "Girdiler"))
	TArray<FBaseResourceAmount> Inputs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Girdi", meta = (DisplayName = "Yardimci Girdiler"))
	TArray<FBaseResourceAmount> UtilityInputs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Cikti", meta = (DisplayName = "Ciktilar"))
	TArray<FBaseResourceAmount> Outputs;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Cikti", meta = (DisplayName = "Yan Ciktilar"))
	TArray<FBaseResourceAmount> Byproducts;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Sure", meta = (ClampMin = "0.01", DisplayName = "Sure Saniye"))
	float DurationSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Bina", meta = (DisplayName = "Izinli Bina Tanimlari"))
	TArray<TObjectPtr<UBuildingDefinition>> AllowedBuildingDefinitions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Bina", meta = (DisplayName = "Gerekli Istasyon Etiketleri"))
	TArray<FName> RequiredStationTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Dongu", meta = (DisplayName = "Varsayilan Dongu"))
	bool bLoopByDefault = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Risk", meta = (ClampMin = "0.0", DisplayName = "Baslangic Heat"))
	float HeatOnStart = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Risk", meta = (ClampMin = "0.0", DisplayName = "Tamamlaninca Heat"))
	float HeatOnComplete = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tarif|Risk", meta = (DisplayName = "Heat Nedeni"))
	FName HeatReason = TEXT("IllegalProduction");
};
