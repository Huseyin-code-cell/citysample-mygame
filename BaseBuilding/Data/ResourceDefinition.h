#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ResourceDefinition.generated.h"

class UTexture2D;

UENUM(BlueprintType)
enum class EBaseResourceCategory : uint8
{
	RawMaterial UMETA(DisplayName = "Hammadde"),
	Intermediate UMETA(DisplayName = "Ara Urun"),
	FinalProduct UMETA(DisplayName = "Final Urun"),
	Fuel UMETA(DisplayName = "Yakit"),
	Utility UMETA(DisplayName = "Yardimci Kaynak"),
	Packaging UMETA(DisplayName = "Paketleme"),
	Waste UMETA(DisplayName = "Atik"),
	Money UMETA(DisplayName = "Para")
};

UCLASS(BlueprintType, meta = (DisplayName = "Kaynak Tanimi"))
class CITYSAMPLE_API UResourceDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Kimligi Al"))
	FName GetResourceId() const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak", meta = (DisplayName = "Kaynak Kimligi"))
	FName ResourceId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak", meta = (DisplayName = "Kategori"))
	EBaseResourceCategory Category = EBaseResourceCategory::RawMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|UI", meta = (DisplayName = "Ikon"))
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak", meta = (ClampMin = "1", DisplayName = "Maksimum Depo Miktari"))
	int32 MaxStoredAmount = 999;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|Ekonomi", meta = (ClampMin = "0", DisplayName = "Birim Deger"))
	int32 UnitValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|Ekonomi", meta = (DisplayName = "Yasadisi Deger Tasir"))
	bool bCarriesIllegalValue = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|Ekonomi", meta = (ClampMin = "0.0", DisplayName = "Birim Heat Riski"))
	float UnitHeatRisk = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|Depo", meta = (ClampMin = "0.0", DisplayName = "Birim Hacim"))
	float UnitVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kaynak|Depo", meta = (ClampMin = "0.0", DisplayName = "Birim Agirlik"))
	float UnitWeight = 1.0f;
};
