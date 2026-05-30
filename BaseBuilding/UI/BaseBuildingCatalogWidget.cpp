#include "MyGame/BaseBuilding/UI/BaseBuildingCatalogWidget.h"

#include "MyGame/BaseBuilding/Data/BuildingCatalogDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionRecipeDefinition.h"
#include "MyGame/BaseBuilding/Placement/BaseBuildingPlacementComponent.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"

void UBaseBuildingCatalogWidget::SetCatalogContext(
	UBaseBuildingPlacementComponent* InPlacementComponent,
	UBuildingCatalogDefinition* InCatalogDefinition)
{
	PlacementComponent = InPlacementComponent;
	CatalogDefinition = InCatalogDefinition;

	if (!SelectedBuildingDefinition && CatalogDefinition)
	{
		SelectedBuildingDefinition = CatalogDefinition->GetDefaultBuildingDefinition();
	}
	if (!SelectedPieceDefinition && CatalogDefinition)
	{
		SelectedPieceDefinition = CatalogDefinition->GetDefaultBuildingPieceDefinition();
	}
}

void UBaseBuildingCatalogWidget::SetSelectedBuilding(UBuildingDefinition* InSelectedBuildingDefinition)
{
	SelectedBuildingDefinition = InSelectedBuildingDefinition;
	if (SelectedBuildingDefinition)
	{
		ActiveCatalogTab = EBaseBuildingCatalogTab::Production;
	}
}

void UBaseBuildingCatalogWidget::SetSelectedPiece(UBuildingPieceDefinition* InSelectedPieceDefinition)
{
	SelectedPieceDefinition = InSelectedPieceDefinition;
	if (SelectedPieceDefinition)
	{
		ActiveCatalogTab = EBaseBuildingCatalogTab::Pieces;
	}
}

TSharedRef<SWidget> UBaseBuildingCatalogWidget::RebuildWidget()
{
	TSharedRef<SVerticalBox> BuildingRows = SNew(SVerticalBox);
	TSharedRef<SVerticalBox> PieceRows = SNew(SVerticalBox);

	if (CatalogDefinition)
	{
		int32 EntryIndex = 0;
		for (UBuildingDefinition* BuildingDefinition : CatalogDefinition->Buildings)
		{
			if (!BuildingDefinition)
			{
				continue;
			}

			BuildingRows->AddSlot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 6.0f)
				[
					BuildCatalogRow(BuildingDefinition, EntryIndex)
				];
			++EntryIndex;
		}

		EntryIndex = 0;
		for (UBuildingPieceDefinition* PieceDefinition : CatalogDefinition->BuildingPieces)
		{
			if (!PieceDefinition)
			{
				continue;
			}

			PieceRows->AddSlot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 6.0f)
				[
					BuildPieceRow(PieceDefinition, EntryIndex)
				];
			++EntryIndex;
		}
	}

	return SNew(SBox)
		.WidthOverride(390.0f)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Fill)
		.Padding(FMargin(0.0f, 96.0f, 24.0f, 96.0f))
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.86f))
			.Padding(FMargin(14.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						return GetCatalogTitleText();
					})
					.ColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.96f, 1.0f, 1.0f)))
					.Justification(ETextJustify::Left)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 10.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.ButtonColorAndOpacity_Lambda([this]()
						{
							return GetTabBackgroundColor(EBaseBuildingCatalogTab::Production);
						})
						.OnClicked_UObject(this, &ThisClass::HandleProductionTabClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Uretim")))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.98f, 1.0f, 1.0f)))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.Padding(6.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.ButtonColorAndOpacity_Lambda([this]()
						{
							return GetTabBackgroundColor(EBaseBuildingCatalogTab::Pieces);
						})
						.OnClicked_UObject(this, &ThisClass::HandlePiecesTabClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Yapi")))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.98f, 1.0f, 1.0f)))
						]
					]
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(SWidgetSwitcher)
						.WidgetIndex_Lambda([this]()
						{
							return ActiveCatalogTab == EBaseBuildingCatalogTab::Production ? 0 : 1;
						})
						+ SWidgetSwitcher::Slot()
						[
							BuildingRows
						]
						+ SWidgetSwitcher::Slot()
						[
							PieceRows
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					BuildSelectedDetails()
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 12.0f, 0.0f, 0.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("B Kapat | Mouse Sec | Yerlestir ile devam")))
					.AutoWrapText(true)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.70f, 0.74f, 0.76f, 1.0f)))
				]
			]
		];
}

TSharedRef<SWidget> UBaseBuildingCatalogWidget::BuildCatalogRow(
	UBuildingDefinition* BuildingDefinition,
	const int32 EntryIndex)
{
	return SNew(SButton)
		.ContentPadding(0.0f)
		.ButtonColorAndOpacity(FLinearColor::Transparent)
		.OnClicked_UObject(this, &ThisClass::HandleBuildingClicked, BuildingDefinition)
		[
			SNew(SBorder)
			.BorderBackgroundColor_Lambda([this, BuildingDefinition]()
			{
				return GetRowBackgroundColor(BuildingDefinition);
			})
			.Padding(FMargin(10.0f, 8.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 10.0f, 0.0f)
				[
					SNew(SBox)
					.WidthOverride(36.0f)
					.HeightOverride(36.0f)
					[
						SNew(SBorder)
						.BorderBackgroundColor_Lambda([this, BuildingDefinition]()
						{
							return SelectedBuildingDefinition == BuildingDefinition
								? FLinearColor(0.0f, 0.82f, 1.0f, 0.42f)
								: FLinearColor(0.12f, 0.14f, 0.15f, 0.92f);
						})
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::AsNumber(EntryIndex + 1))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.98f, 1.0f, 1.0f)))
						]
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([this, BuildingDefinition]()
						{
							return GetBuildingDisplayName(BuildingDefinition);
						})
						.ColorAndOpacity_Lambda([this, BuildingDefinition]()
						{
							return GetRowTextColor(BuildingDefinition);
						})
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text_Lambda([this, BuildingDefinition]()
						{
							return BuildCostText(BuildingDefinition);
						})
						.ColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.78f, 0.76f, 1.0f)))
					]
				]
			]
		];
}

TSharedRef<SWidget> UBaseBuildingCatalogWidget::BuildPieceRow(
	UBuildingPieceDefinition* PieceDefinition,
	const int32 EntryIndex)
{
	return SNew(SButton)
		.ContentPadding(0.0f)
		.ButtonColorAndOpacity(FLinearColor::Transparent)
		.OnClicked_UObject(this, &ThisClass::HandlePieceClicked, PieceDefinition)
		[
			SNew(SBorder)
			.BorderBackgroundColor_Lambda([this, PieceDefinition]()
			{
				return GetPieceRowBackgroundColor(PieceDefinition);
			})
			.Padding(FMargin(10.0f, 8.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.0f, 0.0f, 10.0f, 0.0f)
				[
					SNew(SBox)
					.WidthOverride(36.0f)
					.HeightOverride(36.0f)
					[
						SNew(SBorder)
						.BorderBackgroundColor_Lambda([this, PieceDefinition]()
						{
							return SelectedPieceDefinition == PieceDefinition
								? FLinearColor(0.0f, 0.82f, 1.0f, 0.42f)
								: FLinearColor(0.12f, 0.14f, 0.15f, 0.92f);
						})
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::AsNumber(EntryIndex + 1))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.98f, 1.0f, 1.0f)))
						]
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([this, PieceDefinition]()
						{
							return GetPieceDisplayName(PieceDefinition);
						})
						.ColorAndOpacity_Lambda([this, PieceDefinition]()
						{
							return GetPieceRowTextColor(PieceDefinition);
						})
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 3.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text_Lambda([this, PieceDefinition]()
						{
							return FText::Format(
								FText::FromString(TEXT("{0} | {1}")),
								GetPieceCategoryText(PieceDefinition),
								BuildPieceCostText(PieceDefinition));
						})
						.ColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.78f, 0.76f, 1.0f)))
					]
				]
			]
		];
}

TSharedRef<SWidget> UBaseBuildingCatalogWidget::BuildSelectedDetails()
{
	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.03f, 0.04f, 0.045f, 0.92f))
		.Padding(FMargin(10.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return GetSelectedTitleText();
				})
				.ColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.96f, 1.0f, 1.0f)))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 6.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return GetSelectedCostText();
				})
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.84f, 0.80f, 1.0f)))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 4.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return GetSelectedBuildTimeText();
				})
				.ColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.84f, 0.80f, 1.0f)))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 4.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return GetSelectedRecipeText();
				})
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.84f, 0.80f, 1.0f)))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f, 0.0f, 0.0f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.OnClicked_UObject(this, &ThisClass::HandlePlaceClicked)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Yerlestir")))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.92f, 1.0f, 1.0f)))
				]
			]
		];
}

FReply UBaseBuildingCatalogWidget::HandleBuildingClicked(UBuildingDefinition* BuildingDefinition)
{
	ActiveCatalogTab = EBaseBuildingCatalogTab::Production;
	SelectedBuildingDefinition = BuildingDefinition;
	if (UBaseBuildingPlacementComponent* Placement = PlacementComponent.Get())
	{
		Placement->SelectCatalogBuilding(BuildingDefinition);
	}

	return FReply::Handled();
}

FReply UBaseBuildingCatalogWidget::HandleProductionTabClicked()
{
	ActiveCatalogTab = EBaseBuildingCatalogTab::Production;
	return FReply::Handled();
}

FReply UBaseBuildingCatalogWidget::HandlePiecesTabClicked()
{
	ActiveCatalogTab = EBaseBuildingCatalogTab::Pieces;
	return FReply::Handled();
}

FReply UBaseBuildingCatalogWidget::HandlePieceClicked(UBuildingPieceDefinition* PieceDefinition)
{
	ActiveCatalogTab = EBaseBuildingCatalogTab::Pieces;
	SelectedPieceDefinition = PieceDefinition;
	if (UBaseBuildingPlacementComponent* Placement = PlacementComponent.Get())
	{
		Placement->SelectCatalogPiece(PieceDefinition);
	}

	return FReply::Handled();
}

FReply UBaseBuildingCatalogWidget::HandlePlaceClicked()
{
	if (UBaseBuildingPlacementComponent* Placement = PlacementComponent.Get())
	{
		if (ActiveCatalogTab == EBaseBuildingCatalogTab::Pieces)
		{
			Placement->StartPiecePlacementFromCatalog(SelectedPieceDefinition);
		}
		else
		{
			Placement->StartPlacementFromCatalog(SelectedBuildingDefinition);
		}
	}

	return FReply::Handled();
}

FText UBaseBuildingCatalogWidget::GetCatalogTitleText() const
{
	if (CatalogDefinition && !CatalogDefinition->DisplayName.IsEmpty())
	{
		return CatalogDefinition->DisplayName;
	}

	return FText::FromString(TEXT("BINA KATALOGU"));
}

FText UBaseBuildingCatalogWidget::GetSelectedTitleText() const
{
	if (ActiveCatalogTab == EBaseBuildingCatalogTab::Pieces)
	{
		return GetPieceDisplayName(SelectedPieceDefinition);
	}

	return GetBuildingDisplayName(SelectedBuildingDefinition);
}

FText UBaseBuildingCatalogWidget::GetSelectedCostText() const
{
	if (ActiveCatalogTab == EBaseBuildingCatalogTab::Pieces)
	{
		return FText::Format(
			FText::FromString(TEXT("Maliyet: {0}")),
			BuildPieceCostText(SelectedPieceDefinition));
	}

	return FText::Format(
		FText::FromString(TEXT("Maliyet: {0}")),
		BuildCostText(SelectedBuildingDefinition));
}

FText UBaseBuildingCatalogWidget::GetSelectedBuildTimeText() const
{
	if (ActiveCatalogTab == EBaseBuildingCatalogTab::Pieces)
	{
		if (!SelectedPieceDefinition)
		{
			return FText::FromString(TEXT("Insa suresi: -"));
		}

		return FText::FromString(FString::Printf(
			TEXT("Insa suresi: %.1f sn"),
			FMath::Max(0.01f, SelectedPieceDefinition->BuildDurationSeconds)));
	}

	if (!SelectedBuildingDefinition)
	{
		return FText::FromString(TEXT("Insa suresi: -"));
	}

	return FText::FromString(FString::Printf(
		TEXT("Insa suresi: %.1f sn"),
		FMath::Max(0.01f, SelectedBuildingDefinition->BuildDurationSeconds)));
}

FText UBaseBuildingCatalogWidget::GetSelectedRecipeText() const
{
	if (ActiveCatalogTab == EBaseBuildingCatalogTab::Pieces)
	{
		return FText::Format(
			FText::FromString(TEXT("Kategori: {0}")),
			GetPieceCategoryText(SelectedPieceDefinition));
	}

	if (!SelectedBuildingDefinition || !SelectedBuildingDefinition->DefaultRecipe)
	{
		return FText::FromString(TEXT("Uretim: Yok"));
	}

	const UProductionRecipeDefinition* RecipeDefinition = SelectedBuildingDefinition->DefaultRecipe;
	const FText RecipeName = !RecipeDefinition->DisplayName.IsEmpty()
		? RecipeDefinition->DisplayName
		: FText::FromName(RecipeDefinition->RecipeId);

	return FText::Format(FText::FromString(TEXT("Uretim: {0}")), RecipeName);
}

FLinearColor UBaseBuildingCatalogWidget::GetRowBackgroundColor(UBuildingDefinition* BuildingDefinition) const
{
	return SelectedBuildingDefinition == BuildingDefinition
		? FLinearColor(0.0f, 0.70f, 0.86f, 0.42f)
		: FLinearColor(0.055f, 0.065f, 0.07f, 0.90f);
}

FLinearColor UBaseBuildingCatalogWidget::GetPieceRowBackgroundColor(UBuildingPieceDefinition* PieceDefinition) const
{
	return SelectedPieceDefinition == PieceDefinition
		? FLinearColor(0.0f, 0.70f, 0.86f, 0.42f)
		: FLinearColor(0.055f, 0.065f, 0.07f, 0.90f);
}

FLinearColor UBaseBuildingCatalogWidget::GetTabBackgroundColor(const EBaseBuildingCatalogTab Tab) const
{
	return ActiveCatalogTab == Tab
		? FLinearColor(0.0f, 0.70f, 0.86f, 0.82f)
		: FLinearColor(0.10f, 0.12f, 0.13f, 0.92f);
}

FSlateColor UBaseBuildingCatalogWidget::GetRowTextColor(UBuildingDefinition* BuildingDefinition) const
{
	return FSlateColor(SelectedBuildingDefinition == BuildingDefinition
		? FLinearColor(0.92f, 1.0f, 1.0f, 1.0f)
		: FLinearColor(0.84f, 0.88f, 0.88f, 1.0f));
}

FSlateColor UBaseBuildingCatalogWidget::GetPieceRowTextColor(UBuildingPieceDefinition* PieceDefinition) const
{
	return FSlateColor(SelectedPieceDefinition == PieceDefinition
		? FLinearColor(0.92f, 1.0f, 1.0f, 1.0f)
		: FLinearColor(0.84f, 0.88f, 0.88f, 1.0f));
}

FText UBaseBuildingCatalogWidget::BuildCostText(const UBuildingDefinition* BuildingDefinition) const
{
	if (!BuildingDefinition)
	{
		return FText::FromString(TEXT("-"));
	}

	FString CostText;
	for (const FBaseResourceAmount& CostEntry : BuildingDefinition->BuildCost)
	{
		const FName ResourceId = CostEntry.GetResourceId();
		const int32 Amount = FMath::Max(0, CostEntry.Amount);
		if (ResourceId.IsNone() || Amount <= 0)
		{
			continue;
		}

		if (!CostText.IsEmpty())
		{
			CostText += TEXT("  |  ");
		}

		CostText += FString::Printf(TEXT("%s %d"), *ResourceId.ToString(), Amount);
	}

	if (CostText.IsEmpty())
	{
		CostText = TEXT("Maliyet yok");
	}

	return FText::FromString(CostText);
}

FText UBaseBuildingCatalogWidget::BuildPieceCostText(const UBuildingPieceDefinition* PieceDefinition) const
{
	if (!PieceDefinition)
	{
		return FText::FromString(TEXT("-"));
	}

	FString CostText;
	for (const FBaseResourceAmount& CostEntry : PieceDefinition->BuildCost)
	{
		const FName ResourceId = CostEntry.GetResourceId();
		const int32 Amount = FMath::Max(0, CostEntry.Amount);
		if (ResourceId.IsNone() || Amount <= 0)
		{
			continue;
		}

		if (!CostText.IsEmpty())
		{
			CostText += TEXT("  |  ");
		}

		CostText += FString::Printf(TEXT("%s %d"), *ResourceId.ToString(), Amount);
	}

	if (CostText.IsEmpty())
	{
		CostText = TEXT("Maliyet yok");
	}

	return FText::FromString(CostText);
}

FText UBaseBuildingCatalogWidget::GetBuildingDisplayName(const UBuildingDefinition* BuildingDefinition) const
{
	if (!BuildingDefinition)
	{
		return FText::FromString(TEXT("Bina secilmedi"));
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

FText UBaseBuildingCatalogWidget::GetPieceDisplayName(const UBuildingPieceDefinition* PieceDefinition) const
{
	if (!PieceDefinition)
	{
		return FText::FromString(TEXT("Yapi parcasi secilmedi"));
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

FText UBaseBuildingCatalogWidget::GetPieceCategoryText(const UBuildingPieceDefinition* PieceDefinition) const
{
	if (!PieceDefinition)
	{
		return FText::FromString(TEXT("Kategori yok"));
	}

	switch (PieceDefinition->Category)
	{
	case EBaseBuildingPieceCategory::Foundation:
		return FText::FromString(TEXT("Zemin"));
	case EBaseBuildingPieceCategory::Wall:
		return FText::FromString(TEXT("Duvar"));
	case EBaseBuildingPieceCategory::Roof:
		return FText::FromString(TEXT("Cati"));
	case EBaseBuildingPieceCategory::Door:
		return FText::FromString(TEXT("Kapi"));
	case EBaseBuildingPieceCategory::Stairs:
		return FText::FromString(TEXT("Merdiven"));
	default:
		return FText::FromString(TEXT("Yapi"));
	}
}
