#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseBuildingPlacementHintWidget.generated.h"

class SWidget;
class UBaseBuildingPlacementComponent;
class UBuildingDefinition;
class UBuildingPieceDefinition;

UCLASS(BlueprintType, meta = (DisplayName = "Bina Yerlestirme Bilgi Widget"))
class CITYSAMPLE_API UBaseBuildingPlacementHintWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetPlacementComponent(UBaseBuildingPlacementComponent* InPlacementComponent);
	void SetCustomHintText(const FText& InTitleText, const FText& InInstructionText);
	void ClearCustomHintText();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FText GetTitleText() const;
	FText GetInstructionText() const;
	FText GetSelectedBuildingText() const;
	FText GetBuildingDisplayName(const UBuildingDefinition* BuildingDefinition) const;
	FText GetPieceDisplayName(const UBuildingPieceDefinition* PieceDefinition) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<UBaseBuildingPlacementComponent> PlacementComponent;

	bool bUseCustomHintText = false;
	FText CustomTitleText;
	FText CustomInstructionText;
};
