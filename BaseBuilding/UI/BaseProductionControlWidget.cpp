#include "MyGame/BaseBuilding/UI/BaseProductionControlWidget.h"

#include "Engine/World.h"
#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"
#include "Styling/SlateColor.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"

UBaseProductionControlWidget::UBaseProductionControlWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DebugResourceIds = {
		FName(TEXT("su")),
		FName(TEXT("elektrik")),
		FName(TEXT("yakit")),
		FName(TEXT("metal")),
		FName(TEXT("parca")),
		FName(TEXT("filtre")),
		FName(TEXT("tohum")),
		FName(TEXT("hammadde")),
		FName(TEXT("ham_urun")),
		FName(TEXT("kurutulmus_urun")),
		FName(TEXT("paketleme_malzemesi")),
		FName(TEXT("paketli_urun")),
		FName(TEXT("atik")),
		FName(TEXT("para"))
	};
}

void UBaseProductionControlWidget::AddAllDebugResources()
{
	for (const FName ResourceId : DebugResourceIds)
	{
		AddDebugResource(ResourceId);
	}
}

void UBaseProductionControlWidget::AddDebugResource(const FName ResourceId)
{
	if (ResourceId.IsNone() || DebugGrantAmount <= 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	UBaseBuildingSubsystem* BaseSubsystem = World ? World->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	if (!BaseSubsystem)
	{
		return;
	}

	BaseSubsystem->AddResourceById(ResourceId, DebugGrantAmount);
}

TSharedRef<SWidget> UBaseProductionControlWidget::RebuildWidget()
{
	TSharedRef<SVerticalBox> ResourceRows = SNew(SVerticalBox);
	for (const FName ResourceId : DebugResourceIds)
	{
		if (ResourceId.IsNone())
		{
			continue;
		}

		ResourceRows->AddSlot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SNew(SBorder)
				.BorderBackgroundColor(FLinearColor(0.045f, 0.052f, 0.056f, 0.92f))
				.Padding(FMargin(8.0f, 6.0f))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text_Lambda([this, ResourceId]()
						{
							return BuildResourceAmountText(ResourceId);
						})
						.ColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.91f, 0.91f, 1.0f)))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(8.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.OnClicked_Lambda([this, ResourceId]()
						{
							AddDebugResource(ResourceId);
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("+500")))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.92f, 1.0f, 1.0f)))
						]
					]
				]
			];
	}

	return SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(24.0f, 0.0f, 0.0f, 0.0f))
		[
			SNew(SBox)
			.WidthOverride(370.0f)
			.MaxDesiredHeight(620.0f)
			[
				SNew(SBorder)
				.BorderBackgroundColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.88f))
				.Padding(FMargin(14.0f, 12.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("Uretim Kontrolu")))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.90f, 0.96f, 1.0f, 1.0f)))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 4.0f, 0.0f, 10.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("M Kapat | Test kaynaklarini buradan ekle")))
						.AutoWrapText(true)
						.ColorAndOpacity(FSlateColor(FLinearColor(0.66f, 0.71f, 0.73f, 1.0f)))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 0.0f, 0.0f, 10.0f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.OnClicked_Lambda([this]()
						{
							AddAllDebugResources();
							return FReply::Handled();
						})
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Gerekli kaynaklari +500")))
							.ColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.92f, 1.0f, 1.0f)))
						]
					]
					+ SVerticalBox::Slot()
					.FillHeight(1.0f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()
						[
							ResourceRows
						]
					]
				]
			]
		];
}

int32 UBaseProductionControlWidget::GetResourceAmount(const FName ResourceId) const
{
	UWorld* World = GetWorld();
	const UBaseBuildingSubsystem* BaseSubsystem = World ? World->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
	return BaseSubsystem ? BaseSubsystem->GetResourceAmountById(ResourceId) : 0;
}

FText UBaseProductionControlWidget::BuildResourceAmountText(const FName ResourceId) const
{
	return FText::FromString(FString::Printf(
		TEXT("%s: %d"),
		*ResourceId.ToString(),
		GetResourceAmount(ResourceId)));
}
