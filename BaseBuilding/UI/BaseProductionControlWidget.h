#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseProductionControlWidget.generated.h"

class SWidget;

UCLASS(BlueprintType, meta = (DisplayName = "Uretim Kontrol Widget"))
class CITYSAMPLE_API UBaseProductionControlWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UBaseProductionControlWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Tum Debug Kaynaklarini Ekle"))
	void AddAllDebugResources();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Debug Kaynagi Ekle"))
	void AddDebugResource(FName ResourceId);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	int32 GetResourceAmount(FName ResourceId) const;
	FText BuildResourceAmountText(FName ResourceId) const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "1", DisplayName = "Eklenecek Miktar"))
	int32 DebugGrantAmount = 500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", DisplayName = "Debug Kaynaklari"))
	TArray<FName> DebugResourceIds;
};
