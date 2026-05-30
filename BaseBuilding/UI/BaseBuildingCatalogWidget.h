#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Input/Reply.h"
#include "Styling/SlateColor.h"
#include "BaseBuildingCatalogWidget.generated.h"

class SWidget;
class UBaseBuildingPlacementComponent;
class UBuildingCatalogDefinition;
class UBuildingDefinition;
class UBuildingPieceDefinition;

enum class EBaseBuildingCatalogTab : uint8
{
	Production,
	Pieces
};

UCLASS(BlueprintType, meta = (DisplayName = "Bina Katalogu Widget"))
class CITYSAMPLE_API UBaseBuildingCatalogWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetCatalogContext(
		UBaseBuildingPlacementComponent* InPlacementComponent,
		UBuildingCatalogDefinition* InCatalogDefinition);
	void SetSelectedBuilding(UBuildingDefinition* InSelectedBuildingDefinition);
	void SetSelectedPiece(UBuildingPieceDefinition* InSelectedPieceDefinition);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedRef<SWidget> BuildCatalogRow(UBuildingDefinition* BuildingDefinition, int32 EntryIndex);
	TSharedRef<SWidget> BuildPieceRow(UBuildingPieceDefinition* PieceDefinition, int32 EntryIndex);
	TSharedRef<SWidget> BuildSelectedDetails();

	FReply HandleProductionTabClicked();
	FReply HandlePiecesTabClicked();
	FReply HandleBuildingClicked(UBuildingDefinition* BuildingDefinition);
	FReply HandlePieceClicked(UBuildingPieceDefinition* PieceDefinition);
	FReply HandlePlaceClicked();

	FText GetCatalogTitleText() const;
	FText GetSelectedTitleText() const;
	FText GetSelectedCostText() const;
	FText GetSelectedBuildTimeText() const;
	FText GetSelectedRecipeText() const;
	FLinearColor GetRowBackgroundColor(UBuildingDefinition* BuildingDefinition) const;
	FLinearColor GetPieceRowBackgroundColor(UBuildingPieceDefinition* PieceDefinition) const;
	FLinearColor GetTabBackgroundColor(EBaseBuildingCatalogTab Tab) const;
	FSlateColor GetRowTextColor(UBuildingDefinition* BuildingDefinition) const;
	FSlateColor GetPieceRowTextColor(UBuildingPieceDefinition* PieceDefinition) const;

	FText BuildCostText(const UBuildingDefinition* BuildingDefinition) const;
	FText BuildPieceCostText(const UBuildingPieceDefinition* PieceDefinition) const;
	FText GetBuildingDisplayName(const UBuildingDefinition* BuildingDefinition) const;
	FText GetPieceDisplayName(const UBuildingPieceDefinition* PieceDefinition) const;
	FText GetPieceCategoryText(const UBuildingPieceDefinition* PieceDefinition) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<UBaseBuildingPlacementComponent> PlacementComponent;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingCatalogDefinition> CatalogDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingDefinition> SelectedBuildingDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingPieceDefinition> SelectedPieceDefinition = nullptr;

	EBaseBuildingCatalogTab ActiveCatalogTab = EBaseBuildingCatalogTab::Production;
};
