#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseBuildingDemolishHintWidget.generated.h"

class SWidget;

UCLASS(BlueprintType, meta = (DisplayName = "Bina Yikma Bilgi Widget"))
class CITYSAMPLE_API UBaseBuildingDemolishHintWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
