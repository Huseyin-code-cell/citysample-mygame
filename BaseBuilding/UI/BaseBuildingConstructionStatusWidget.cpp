#include "MyGame/BaseBuilding/UI/BaseBuildingConstructionStatusWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingActor.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingPieceActor.h"
#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "Widgets/SWidget.h"

void UBaseBuildingConstructionStatusWidget::SetObservedBuilding(ABaseBuildingActor* InBuildingActor)
{
	ObservedBuilding = InBuildingActor;
	ObservedPiece = nullptr;
	UpdateFromObservedBuilding();
}

void UBaseBuildingConstructionStatusWidget::SetObservedPiece(ABaseBuildingPieceActor* InPieceActor)
{
	ObservedPiece = InPieceActor;
	ObservedBuilding = nullptr;
	UpdateFromObservedBuilding();
}

TSharedRef<SWidget> UBaseBuildingConstructionStatusWidget::RebuildWidget()
{
	BuildDefaultLayout();
	return Super::RebuildWidget();
}

void UBaseBuildingConstructionStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UpdateFromObservedBuilding();
}

void UBaseBuildingConstructionStatusWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateFromObservedBuilding();
}

void UBaseBuildingConstructionStatusWidget::BuildDefaultLayout()
{
	if (!WidgetTree)
	{
		return;
	}

	if (WidgetTree->RootWidget)
	{
		TitleTextBlock = Cast<UTextBlock>(WidgetTree->FindWidget(FName(TEXT("TitleText"))));
		StateTextBlock = Cast<UTextBlock>(WidgetTree->FindWidget(FName(TEXT("StateText"))));
		DetailTextBlock = Cast<UTextBlock>(WidgetTree->FindWidget(FName(TEXT("DetailText"))));
		ActionHintTextBlock = Cast<UTextBlock>(WidgetTree->FindWidget(FName(TEXT("ActionHintText"))));
		ProgressBar = Cast<UProgressBar>(WidgetTree->FindWidget(FName(TEXT("Progress"))));

		if (TitleTextBlock && StateTextBlock && DetailTextBlock && ActionHintTextBlock && ProgressBar)
		{
			return;
		}
	}

	USizeBox* RootSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RootSizeBox"));
	RootSizeBox->SetWidthOverride(320.0f);
	RootSizeBox->SetMinDesiredHeight(136.0f);

	UBorder* RootBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("RootBorder"));
	RootBorder->SetPadding(FMargin(10.0f, 8.0f));
	RootBorder->SetBrushColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.82f));
	RootSizeBox->AddChild(RootBorder);

	UVerticalBox* VerticalBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootVerticalBox"));
	RootBorder->SetContent(VerticalBox);

	TitleTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	TitleTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.88f, 0.96f, 1.0f, 1.0f)));
	TitleTextBlock->SetJustification(ETextJustify::Center);
	FSlateFontInfo TitleFont = TitleTextBlock->GetFont();
	TitleFont.Size = 14;
	TitleFont.OutlineSettings.OutlineSize = 1;
	TitleTextBlock->SetFont(TitleFont);
	if (UVerticalBoxSlot* BoxSlot = VerticalBox->AddChildToVerticalBox(TitleTextBlock))
	{
		BoxSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
	}

	StateTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StateText"));
	StateTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.78f, 0.26f, 1.0f)));
	StateTextBlock->SetJustification(ETextJustify::Center);
	FSlateFontInfo StateFont = StateTextBlock->GetFont();
	StateFont.Size = 12;
	StateTextBlock->SetFont(StateFont);
	if (UVerticalBoxSlot* BoxSlot = VerticalBox->AddChildToVerticalBox(StateTextBlock))
	{
		BoxSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	}

	ProgressBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("Progress"));
	ProgressBar->SetPercent(0.0f);
	ProgressBar->SetFillColorAndOpacity(FLinearColor(0.08f, 0.9f, 0.72f, 1.0f));
	if (UVerticalBoxSlot* BoxSlot = VerticalBox->AddChildToVerticalBox(ProgressBar))
	{
		BoxSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}

	DetailTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DetailText"));
	DetailTextBlock->SetAutoWrapText(true);
	DetailTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.94f, 0.9f, 1.0f)));
	DetailTextBlock->SetJustification(ETextJustify::Center);
	FSlateFontInfo DetailFont = DetailTextBlock->GetFont();
	DetailFont.Size = 11;
	DetailTextBlock->SetFont(DetailFont);
	if (UVerticalBoxSlot* BoxSlot = VerticalBox->AddChildToVerticalBox(DetailTextBlock))
	{
		BoxSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 5.0f));
	}

	ActionHintTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ActionHintText"));
	ActionHintTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.0f, 0.9f, 1.0f, 1.0f)));
	ActionHintTextBlock->SetJustification(ETextJustify::Center);
	FSlateFontInfo ActionHintFont = ActionHintTextBlock->GetFont();
	ActionHintFont.Size = 12;
	ActionHintFont.OutlineSettings.OutlineSize = 1;
	ActionHintTextBlock->SetFont(ActionHintFont);
	VerticalBox->AddChildToVerticalBox(ActionHintTextBlock);

	WidgetTree->RootWidget = RootSizeBox;
}

void UBaseBuildingConstructionStatusWidget::UpdateFromObservedBuilding()
{
	ABaseBuildingActor* BuildingActor = ObservedBuilding.Get();
	ABaseBuildingPieceActor* PieceActor = ObservedPiece.Get();
	const bool bUseBuilding = IsValid(BuildingActor) && BuildingActor->IsConstructionStateActive();
	const bool bUsePiece = !bUseBuilding && IsValid(PieceActor) && PieceActor->IsConstructionStateActive();
	if (!bUseBuilding && !bUsePiece)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);

	const UBuildingDefinition* BuildingDefinition = bUseBuilding ? BuildingActor->GetBuildingDefinition() : nullptr;
	const UBuildingPieceDefinition* PieceDefinition = bUsePiece ? PieceActor->GetPieceDefinition() : nullptr;
	FText TitleText = FText::FromString(TEXT("Bina Insasi"));
	if (BuildingDefinition)
	{
		if (!BuildingDefinition->DisplayName.IsEmpty())
		{
			TitleText = BuildingDefinition->DisplayName;
		}
		else if (!BuildingDefinition->GetBuildingId().IsNone())
		{
			TitleText = FText::FromName(BuildingDefinition->GetBuildingId());
		}
	}
	else if (PieceDefinition)
	{
		if (!PieceDefinition->DisplayName.IsEmpty())
		{
			TitleText = PieceDefinition->DisplayName;
		}
		else if (!PieceDefinition->GetPieceId().IsNone())
		{
			TitleText = FText::FromName(PieceDefinition->GetPieceId());
		}
	}

	if (TitleTextBlock)
	{
		TitleTextBlock->SetText(TitleText);
	}

	TArray<FBaseBuildingConstructionResourceStatus> ResourceStatuses;
	if (bUseBuilding)
	{
		BuildingActor->GetConstructionResourceStatus(ResourceStatuses);
	}
	else
	{
		PieceActor->GetConstructionResourceStatus(ResourceStatuses);
	}

	const EBaseBuildingState ConstructionState = bUseBuilding ? BuildingActor->GetBuildingState() : PieceActor->GetPieceState();
	if (ConstructionState == EBaseBuildingState::UnderConstruction)
	{
		const float Progress = bUseBuilding ? BuildingActor->GetConstructionProgress01() : PieceActor->GetConstructionProgress01();
		const float BuildDuration = BuildingDefinition
			? FMath::Max(0.01f, BuildingDefinition->BuildDurationSeconds)
			: (PieceDefinition ? FMath::Max(0.01f, PieceDefinition->BuildDurationSeconds) : 0.01f);
		const float RemainingSeconds = FMath::Max(0.0f, BuildDuration * (1.0f - Progress));

		if (StateTextBlock)
		{
			StateTextBlock->SetText(FText::FromString(TEXT("Insa ediliyor")));
			StateTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.18f, 1.0f, 0.35f, 1.0f)));
		}
		if (ProgressBar)
		{
			ProgressBar->SetPercent(Progress);
			ProgressBar->SetFillColorAndOpacity(FLinearColor(0.18f, 1.0f, 0.35f, 1.0f));
		}
		if (DetailTextBlock)
		{
			DetailTextBlock->SetText(FText::FromString(FString::Printf(TEXT("Kalan sure: %.1f sn"), RemainingSeconds)));
		}
		if (ActionHintTextBlock)
		{
			ActionHintTextBlock->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	if (StateTextBlock)
	{
		StateTextBlock->SetText(FText::FromString(TEXT("Kaynak bekliyor")));
		StateTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.78f, 0.26f, 1.0f)));
	}
	if (ProgressBar)
	{
		ProgressBar->SetPercent(CalculateResourceProgress(ResourceStatuses));
		ProgressBar->SetFillColorAndOpacity(FLinearColor(0.0f, 0.86f, 1.0f, 1.0f));
	}

	FString DetailText;
	for (const FBaseBuildingConstructionResourceStatus& Status : ResourceStatuses)
	{
		if (!DetailText.IsEmpty())
		{
			DetailText += TEXT("\n");
		}

		DetailText += FString::Printf(
			TEXT("%s: %d/%d  kalan %d"),
			*Status.ResourceId.ToString(),
			Status.SuppliedAmount,
			Status.RequiredAmount,
			Status.RemainingAmount);
	}

	if (DetailText.IsEmpty())
	{
		DetailText = TEXT("Kurulum maliyeti tanimsiz");
	}

	if (DetailTextBlock)
	{
		DetailTextBlock->SetText(FText::FromString(DetailText));
	}
	if (ActionHintTextBlock)
	{
		const bool bHasValidCost = ResourceStatuses.Num() > 0;
		ActionHintTextBlock->SetText(FText::FromString(TEXT("E - Kaynak aktar")));
		ActionHintTextBlock->SetVisibility(bHasValidCost ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

float UBaseBuildingConstructionStatusWidget::CalculateResourceProgress(
	const TArray<FBaseBuildingConstructionResourceStatus>& Statuses) const
{
	int32 RequiredTotal = 0;
	int32 SuppliedTotal = 0;
	for (const FBaseBuildingConstructionResourceStatus& Status : Statuses)
	{
		RequiredTotal += FMath::Max(0, Status.RequiredAmount);
		SuppliedTotal += FMath::Clamp(Status.SuppliedAmount, 0, Status.RequiredAmount);
	}

	if (RequiredTotal <= 0)
	{
		return 0.0f;
	}

	return FMath::Clamp(static_cast<float>(SuppliedTotal) / static_cast<float>(RequiredTotal), 0.0f, 1.0f);
}
