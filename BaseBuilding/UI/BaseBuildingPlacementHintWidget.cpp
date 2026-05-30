#include "MyGame/BaseBuilding/UI/BaseBuildingPlacementHintWidget.h"

#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "MyGame/BaseBuilding/Placement/BaseBuildingPlacementComponent.h"
#include "Styling/SlateColor.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"

void UBaseBuildingPlacementHintWidget::SetPlacementComponent(UBaseBuildingPlacementComponent* InPlacementComponent)
{
	PlacementComponent = InPlacementComponent;
}

void UBaseBuildingPlacementHintWidget::SetCustomHintText(const FText& InTitleText, const FText& InInstructionText)
{
	bUseCustomHintText = true;
	CustomTitleText = InTitleText;
	CustomInstructionText = InInstructionText;
}

void UBaseBuildingPlacementHintWidget::ClearCustomHintText()
{
	bUseCustomHintText = false;
	CustomTitleText = FText::GetEmpty();
	CustomInstructionText = FText::GetEmpty();
}

TSharedRef<SWidget> UBaseBuildingPlacementHintWidget::RebuildWidget()
{
	return SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(24.0f, 0.0f, 0.0f, 42.0f))
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.82f))
			.Padding(FMargin(14.0f, 10.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						return GetTitleText();
					})
					.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.98f, 1.0f, 1.0f)))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 7.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						return GetInstructionText();
					})
					.AutoWrapText(true)
					.WrapTextAt(760.0f)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.74f, 0.80f, 0.82f, 1.0f)))
				]
			]
		];
}

FText UBaseBuildingPlacementHintWidget::GetTitleText() const
{
	if (bUseCustomHintText)
	{
		return CustomTitleText;
	}

	return GetSelectedBuildingText();
}

FText UBaseBuildingPlacementHintWidget::GetInstructionText() const
{
	if (bUseCustomHintText)
	{
		return CustomInstructionText;
	}

	return FText::FromString(TEXT("Mouse - Konum ayarla   |   Sol Tik - Yerlestir   |   R / Tekerlek - Dondur   |   Sag Tik / Esc / B - Iptal"));
}

FText UBaseBuildingPlacementHintWidget::GetSelectedBuildingText() const
{
	const UBaseBuildingPlacementComponent* Placement = PlacementComponent.Get();
	const UBuildingPieceDefinition* PieceDefinition = Placement ? Placement->GetActiveBuildingPieceDefinition() : nullptr;
	if (PieceDefinition)
	{
		return FText::Format(FText::FromString(TEXT("YERLESTIRME: {0}")), GetPieceDisplayName(PieceDefinition));
	}

	const UBuildingDefinition* BuildingDefinition = Placement ? Placement->GetActiveBuildingDefinition() : nullptr;
	return FText::Format(FText::FromString(TEXT("YERLESTIRME: {0}")), GetBuildingDisplayName(BuildingDefinition));
}

FText UBaseBuildingPlacementHintWidget::GetBuildingDisplayName(const UBuildingDefinition* BuildingDefinition) const
{
	if (!BuildingDefinition)
	{
		return FText::FromString(TEXT("Bina"));
	}

	if (!BuildingDefinition->DisplayName.IsEmpty())
	{
		return BuildingDefinition->DisplayName;
	}

	if (!BuildingDefinition->GetBuildingId().IsNone())
	{
		return FText::FromName(BuildingDefinition->GetBuildingId());
	}

	return FText::FromString(TEXT("Bina"));
}

FText UBaseBuildingPlacementHintWidget::GetPieceDisplayName(const UBuildingPieceDefinition* PieceDefinition) const
{
	if (!PieceDefinition)
	{
		return FText::FromString(TEXT("Yapi parcasi"));
	}

	if (!PieceDefinition->DisplayName.IsEmpty())
	{
		return PieceDefinition->DisplayName;
	}

	if (!PieceDefinition->GetPieceId().IsNone())
	{
		return FText::FromName(PieceDefinition->GetPieceId());
	}

	return FText::FromString(TEXT("Yapi parcasi"));
}
