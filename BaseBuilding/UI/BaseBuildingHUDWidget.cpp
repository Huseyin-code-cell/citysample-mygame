#include "MyGame/BaseBuilding/UI/BaseBuildingHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"
#include "Widgets/Layout/Anchors.h"
#include "Widgets/SWidget.h"

namespace
{
	void ConfigureTextBlock(UTextBlock* TextBlock, const int32 FontSize, const FLinearColor& Color)
	{
		if (!TextBlock)
		{
			return;
		}

		FSlateFontInfo Font = TextBlock->GetFont();
		Font.Size = FontSize;
		TextBlock->SetFont(Font);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
	}
}

void UBaseBuildingHUDWidget::RefreshHUD()
{
	RefreshResourcePanel();
	RefreshFeedPanel();
}

TSharedRef<SWidget> UBaseBuildingHUDWidget::RebuildWidget()
{
	BuildDefaultLayout();
	return Super::RebuildWidget();
}

void UBaseBuildingHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindToSubsystem();
	RefreshHUD();
}

void UBaseBuildingHUDWidget::NativeDestruct()
{
	UnbindFromSubsystem();
	Super::NativeDestruct();
}

void UBaseBuildingHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bFeedChanged = false;
	for (int32 EntryIndex = FeedEntries.Num() - 1; EntryIndex >= 0; --EntryIndex)
	{
		FeedEntries[EntryIndex].RemainingSeconds -= InDeltaTime;
		if (FeedEntries[EntryIndex].RemainingSeconds <= 0.0f)
		{
			FeedEntries.RemoveAt(EntryIndex);
			bFeedChanged = true;
		}
	}

	if (bFeedChanged)
	{
		RefreshFeedPanel();
	}
}

void UBaseBuildingHUDWidget::BuildDefaultLayout()
{
	if (!WidgetTree)
	{
		return;
	}

	if (WidgetTree->RootWidget)
	{
		ResourceRowsBox = Cast<UVerticalBox>(WidgetTree->FindWidget(FName(TEXT("ResourceRows"))));
		FeedRowsBox = Cast<UVerticalBox>(WidgetTree->FindWidget(FName(TEXT("FeedRows"))));
		if (ResourceRowsBox && FeedRowsBox)
		{
			return;
		}
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	USizeBox* ResourceSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ResourceSizeBox"));
	ResourceSizeBox->SetWidthOverride(280.0f);
	ResourceSizeBox->SetMinDesiredHeight(180.0f);

	UBorder* ResourceBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ResourceBorder"));
	ResourceBorder->SetPadding(FMargin(12.0f, 10.0f));
	ResourceBorder->SetBrushColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.72f));
	ResourceSizeBox->AddChild(ResourceBorder);

	UVerticalBox* ResourceRootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ResourceRoot"));
	ResourceBorder->SetContent(ResourceRootBox);

	UTextBlock* ResourceTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ResourceTitle"));
	ResourceTitle->SetText(FText::FromString(TEXT("Kaynaklar")));
	ConfigureTextBlock(ResourceTitle, 15, FLinearColor(0.88f, 0.96f, 1.0f, 1.0f));
	if (UVerticalBoxSlot* TitleSlot = ResourceRootBox->AddChildToVerticalBox(ResourceTitle))
	{
		TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	ResourceRowsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ResourceRows"));
	ResourceRootBox->AddChildToVerticalBox(ResourceRowsBox);

	if (UCanvasPanelSlot* ResourceCanvasSlot = RootCanvas->AddChildToCanvas(ResourceSizeBox))
	{
		ResourceCanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		ResourceCanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		ResourceCanvasSlot->SetPosition(FVector2D(24.0f, 116.0f));
		ResourceCanvasSlot->SetAutoSize(true);
	}

	USizeBox* FeedSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FeedSizeBox"));
	FeedSizeBox->SetWidthOverride(440.0f);
	FeedSizeBox->SetMinDesiredHeight(150.0f);

	UBorder* FeedBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FeedBorder"));
	FeedBorder->SetPadding(FMargin(12.0f, 10.0f));
	FeedBorder->SetBrushColor(FLinearColor(0.015f, 0.018f, 0.02f, 0.68f));
	FeedSizeBox->AddChild(FeedBorder);

	UVerticalBox* FeedRootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FeedRoot"));
	FeedBorder->SetContent(FeedRootBox);

	UTextBlock* FeedTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FeedTitle"));
	FeedTitle->SetText(FText::FromString(TEXT("Uretim")));
	ConfigureTextBlock(FeedTitle, 15, FLinearColor(1.0f, 0.84f, 0.34f, 1.0f));
	if (UVerticalBoxSlot* TitleSlot = FeedRootBox->AddChildToVerticalBox(FeedTitle))
	{
		TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	FeedRowsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FeedRows"));
	FeedRootBox->AddChildToVerticalBox(FeedRowsBox);

	if (UCanvasPanelSlot* FeedCanvasSlot = RootCanvas->AddChildToCanvas(FeedSizeBox))
	{
		FeedCanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
		FeedCanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		FeedCanvasSlot->SetPosition(FVector2D(24.0f, -36.0f));
		FeedCanvasSlot->SetAutoSize(true);
	}
}

void UBaseBuildingHUDWidget::BindToSubsystem()
{
	UBaseBuildingSubsystem* BaseSubsystem = ResolveBaseSubsystem();
	if (BoundSubsystem == BaseSubsystem)
	{
		return;
	}

	UnbindFromSubsystem();
	BoundSubsystem = BaseSubsystem;
	if (!BoundSubsystem)
	{
		return;
	}

	BoundSubsystem->OnResourceAmountChanged.AddUniqueDynamic(this, &UBaseBuildingHUDWidget::HandleResourceAmountChanged);
	BoundSubsystem->OnProductionResourceCompleted.AddUniqueDynamic(this, &UBaseBuildingHUDWidget::HandleProductionResourceCompleted);
}

void UBaseBuildingHUDWidget::UnbindFromSubsystem()
{
	if (!BoundSubsystem)
	{
		return;
	}

	BoundSubsystem->OnResourceAmountChanged.RemoveDynamic(this, &UBaseBuildingHUDWidget::HandleResourceAmountChanged);
	BoundSubsystem->OnProductionResourceCompleted.RemoveDynamic(this, &UBaseBuildingHUDWidget::HandleProductionResourceCompleted);
	BoundSubsystem = nullptr;
}

void UBaseBuildingHUDWidget::RefreshResourcePanel()
{
	if (!ResourceRowsBox)
	{
		return;
	}

	ResourceRowsBox->ClearChildren();

	UBaseBuildingSubsystem* BaseSubsystem = ResolveBaseSubsystem();
	TArray<FBaseResourceSnapshot> Snapshots;
	if (BaseSubsystem)
	{
		BaseSubsystem->GetResourceSnapshots(Snapshots);
	}

	if (Snapshots.IsEmpty())
	{
		UTextBlock* EmptyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		EmptyText->SetText(FText::FromString(TEXT("Kaynak yok")));
		ConfigureTextBlock(EmptyText, 12, FLinearColor(0.65f, 0.68f, 0.7f, 1.0f));
		ResourceRowsBox->AddChildToVerticalBox(EmptyText);
		return;
	}

	for (const FBaseResourceSnapshot& Snapshot : Snapshots)
	{
		UHorizontalBox* RowBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

		UTextBlock* NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		NameText->SetText(FText::FromName(Snapshot.ResourceId));
		ConfigureTextBlock(NameText, 12, FLinearColor(0.88f, 0.9f, 0.9f, 1.0f));
		if (UHorizontalBoxSlot* NameSlot = RowBox->AddChildToHorizontalBox(NameText))
		{
			NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		UTextBlock* AmountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		AmountText->SetText(FText::AsNumber(Snapshot.Amount));
		ConfigureTextBlock(AmountText, 12, FLinearColor(0.1f, 0.95f, 0.7f, 1.0f));
		RowBox->AddChildToHorizontalBox(AmountText);

		if (UVerticalBoxSlot* RowSlot = ResourceRowsBox->AddChildToVerticalBox(RowBox))
		{
			RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		}
	}
}

void UBaseBuildingHUDWidget::RefreshFeedPanel()
{
	if (!FeedRowsBox)
	{
		return;
	}

	FeedRowsBox->ClearChildren();

	if (FeedEntries.IsEmpty())
	{
		UTextBlock* EmptyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		EmptyText->SetText(FText::FromString(TEXT("Bildirim yok")));
		ConfigureTextBlock(EmptyText, 12, FLinearColor(0.65f, 0.68f, 0.7f, 1.0f));
		FeedRowsBox->AddChildToVerticalBox(EmptyText);
		return;
	}

	for (const FBaseBuildingHUDFeedEntry& Entry : FeedEntries)
	{
		UTextBlock* FeedText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FeedText->SetText(Entry.Message);
		FeedText->SetAutoWrapText(true);
		ConfigureTextBlock(FeedText, 12, FLinearColor(0.95f, 0.92f, 0.82f, 1.0f));
		if (UVerticalBoxSlot* RowSlot = FeedRowsBox->AddChildToVerticalBox(FeedText))
		{
			RowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
		}
	}
}

UBaseBuildingSubsystem* UBaseBuildingHUDWidget::ResolveBaseSubsystem() const
{
	UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UBaseBuildingSubsystem>() : nullptr;
}

void UBaseBuildingHUDWidget::HandleResourceAmountChanged(FName /*ResourceId*/, int32 /*NewAmount*/)
{
	RefreshResourcePanel();
}

void UBaseBuildingHUDWidget::HandleProductionResourceCompleted(const FName RecipeId, const FName ResourceId, const int32 Amount)
{
	FBaseBuildingHUDFeedEntry& Entry = FeedEntries.InsertDefaulted_GetRef(0);
	Entry.RemainingSeconds = FMath::Max(1.0f, FeedEntryLifetimeSeconds);
	Entry.Message = FText::FromString(FString::Printf(
		TEXT("Uretim tamamlandi: %s +%d (%s)"),
		*ResourceId.ToString(),
		Amount,
		*RecipeId.ToString()));

	while (FeedEntries.Num() > MaxFeedEntries)
	{
		FeedEntries.RemoveAt(FeedEntries.Num() - 1);
	}

	RefreshResourcePanel();
	RefreshFeedPanel();
}
