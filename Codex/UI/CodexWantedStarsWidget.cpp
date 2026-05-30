#include "MyGame/Codex/UI/CodexWantedStarsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Engine/Texture2D.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SWidget.h"

namespace CodexWantedStars
{
	static const TCHAR* FilledTexturePath = TEXT("/Game/GAME/Codex/UI/Wanted/Textures/T_Codex_WantedStar_Filled.T_Codex_WantedStar_Filled");
	static const TCHAR* OutlineTexturePath = TEXT("/Game/GAME/Codex/UI/Wanted/Textures/T_Codex_WantedStar_Outline.T_Codex_WantedStar_Outline");
}

UCodexWantedStarsWidget::UCodexWantedStarsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> FilledTextureFinder(CodexWantedStars::FilledTexturePath);
	if (FilledTextureFinder.Succeeded())
	{
		FilledStarTexture = FilledTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> OutlineTextureFinder(CodexWantedStars::OutlineTexturePath);
	if (OutlineTextureFinder.Succeeded())
	{
		OutlineStarTexture = OutlineTextureFinder.Object;
	}
}

TSharedRef<SWidget> UCodexWantedStarsWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexWantedStarsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Hidden);
	SetRenderOpacity(0.0f);

	if (UWorld* World = GetWorld())
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			CrimeSubsystem->OnWantedLevelChanged.AddUniqueDynamic(this, &UCodexWantedStarsWidget::HandleWantedLevelChanged);
			SetWantedLevel(CrimeSubsystem->GetWantedLevel(), false);
		}
	}
}

void UCodexWantedStarsWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			CrimeSubsystem->OnWantedLevelChanged.RemoveDynamic(this, &UCodexWantedStarsWidget::HandleWantedLevelChanged);
		}
	}

	Super::NativeDestruct();
}

void UCodexWantedStarsWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshStars(InDeltaTime);
}

void UCodexWantedStarsWidget::SetWantedLevel(const int32 NewWantedLevel, const bool bAnimate)
{
	EnsureAnimationArrays();

	const int32 PreviousWantedLevel = WantedLevel;
	WantedLevel = FMath::Clamp(NewWantedLevel, 0, MaxWantedStars);
	TargetRootAlpha = WantedLevel > 0 ? 1.0f : 0.0f;

	if (WantedLevel > 0)
	{
		SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (!bAnimate)
	{
		ApplyImmediateState();
		return;
	}

	if (WantedLevel > PreviousWantedLevel)
	{
		for (int32 StarIndex = PreviousWantedLevel; StarIndex < WantedLevel && StarIndex < MaxWantedStars; ++StarIndex)
		{
			StarScales[StarIndex] = 1.34f;
			FlashAlphas[StarIndex] = 1.0f;
		}
	}
	else if (WantedLevel < PreviousWantedLevel)
	{
		for (int32 StarIndex = WantedLevel; StarIndex < PreviousWantedLevel && StarIndex < MaxWantedStars; ++StarIndex)
		{
			StarScales[StarIndex] = 0.84f;
			FlashAlphas[StarIndex] = 0.0f;
		}
	}

	RefreshStars(0.0f);
}

void UCodexWantedStarsWidget::HandleWantedLevelChanged(const int32 NewWantedLevel, const int32 PreviousWantedLevel)
{
	SetWantedLevel(NewWantedLevel, true);
}

void UCodexWantedStarsWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	StarContainers.Reset();
	StarOutlineImages.Reset();
	StarFilledImages.Reset();

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CodexWantedRoot"));
	StarsBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WantedStarsBox"));
	WidgetTree->RootWidget = RootCanvas;

	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(StarsBox);
	if (CanvasSlot)
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		CanvasSlot->SetAlignment(ScreenAlignment);
		CanvasSlot->SetPosition(ScreenPosition);
		CanvasSlot->SetAutoSize(true);
	}

	for (int32 StarIndex = 0; StarIndex < MaxWantedStars; ++StarIndex)
	{
		USizeBox* StarContainer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("WantedStar_%d"), StarIndex));
		StarContainer->SetWidthOverride(StarPixelSize);
		StarContainer->SetHeightOverride(StarPixelSize);
		StarContainer->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

		UOverlay* StarOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), *FString::Printf(TEXT("WantedStarOverlay_%d"), StarIndex));
		USizeBoxSlot* SizeSlot = Cast<USizeBoxSlot>(StarContainer->SetContent(StarOverlay));
		if (SizeSlot)
		{
			SizeSlot->SetHorizontalAlignment(HAlign_Fill);
			SizeSlot->SetVerticalAlignment(VAlign_Fill);
		}

		UImage* OutlineImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("WantedStarOutline_%d"), StarIndex));
		if (OutlineStarTexture)
		{
			FSlateBrush OutlineBrush;
			OutlineBrush.SetResourceObject(OutlineStarTexture);
			OutlineBrush.ImageSize = FVector2D(StarPixelSize);
			OutlineImage->SetBrush(OutlineBrush);
		}

		UOverlaySlot* OutlineSlot = StarOverlay->AddChildToOverlay(OutlineImage);
		if (OutlineSlot)
		{
			OutlineSlot->SetHorizontalAlignment(HAlign_Fill);
			OutlineSlot->SetVerticalAlignment(VAlign_Fill);
		}

		UImage* FilledImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("WantedStarFilled_%d"), StarIndex));
		if (FilledStarTexture)
		{
			FSlateBrush FilledBrush;
			FilledBrush.SetResourceObject(FilledStarTexture);
			FilledBrush.ImageSize = FVector2D(StarPixelSize);
			FilledImage->SetBrush(FilledBrush);
		}

		UOverlaySlot* FilledSlot = StarOverlay->AddChildToOverlay(FilledImage);
		if (FilledSlot)
		{
			FilledSlot->SetHorizontalAlignment(HAlign_Fill);
			FilledSlot->SetVerticalAlignment(VAlign_Fill);
		}

		UHorizontalBoxSlot* BoxSlot = StarsBox->AddChildToHorizontalBox(StarContainer);
		if (BoxSlot)
		{
			BoxSlot->SetPadding(FMargin(StarSpacing, 0.0f));
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetVerticalAlignment(VAlign_Center);
		}

		StarContainers.Add(StarContainer);
		StarOutlineImages.Add(OutlineImage);
		StarFilledImages.Add(FilledImage);
	}

	EnsureAnimationArrays();
	ApplyImmediateState();
}

void UCodexWantedStarsWidget::RefreshStars(const float DeltaTime)
{
	EnsureAnimationArrays();

	const float SafeDeltaTime = FMath::Max(0.0f, DeltaTime);
	RootAlpha = SafeDeltaTime > 0.0f
		? FMath::FInterpTo(RootAlpha, TargetRootAlpha, SafeDeltaTime, RootInterpSpeed)
		: RootAlpha;

	if (FMath::IsNearlyEqual(RootAlpha, TargetRootAlpha, 0.01f))
	{
		RootAlpha = TargetRootAlpha;
	}

	SetRenderOpacity(RootAlpha);

	for (int32 StarIndex = 0; StarIndex < MaxWantedStars; ++StarIndex)
	{
		const float TargetFillAlpha = StarIndex < WantedLevel ? 1.0f : 0.0f;
		FilledAlphas[StarIndex] = SafeDeltaTime > 0.0f
			? FMath::FInterpTo(FilledAlphas[StarIndex], TargetFillAlpha, SafeDeltaTime, FillInterpSpeed)
			: FilledAlphas[StarIndex];

		StarScales[StarIndex] = SafeDeltaTime > 0.0f
			? FMath::FInterpTo(StarScales[StarIndex], 1.0f, SafeDeltaTime, ScaleInterpSpeed)
			: StarScales[StarIndex];

		FlashAlphas[StarIndex] = FMath::Max(0.0f, FlashAlphas[StarIndex] - SafeDeltaTime * FlashFadeSpeed);

		if (USizeBox* StarContainer = StarContainers.IsValidIndex(StarIndex) ? StarContainers[StarIndex] : nullptr)
		{
			FWidgetTransform Transform;
			Transform.Scale = FVector2D(StarScales[StarIndex]);
			StarContainer->SetRenderTransform(Transform);
		}

		const float OutlineAlpha = WantedLevel > 0 ? 0.72f : 0.0f;
		if (UImage* OutlineImage = StarOutlineImages.IsValidIndex(StarIndex) ? StarOutlineImages[StarIndex] : nullptr)
		{
			OutlineImage->SetColorAndOpacity(FLinearColor(1.0f, 1.0f, 1.0f, OutlineAlpha));
		}

		if (UImage* FilledImage = StarFilledImages.IsValidIndex(StarIndex) ? StarFilledImages[StarIndex] : nullptr)
		{
			const float Flash = FlashAlphas[StarIndex];
			FilledImage->SetColorAndOpacity(FLinearColor(1.0f, FMath::Clamp(0.94f + Flash * 0.06f, 0.0f, 1.0f), FMath::Clamp(0.74f + Flash * 0.18f, 0.0f, 1.0f), FilledAlphas[StarIndex]));
		}
	}

	if (WantedLevel <= 0 && RootAlpha <= 0.01f)
	{
		SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCodexWantedStarsWidget::ApplyImmediateState()
{
	EnsureAnimationArrays();

	RootAlpha = TargetRootAlpha;
	SetRenderOpacity(RootAlpha);

	for (int32 StarIndex = 0; StarIndex < MaxWantedStars; ++StarIndex)
	{
		FilledAlphas[StarIndex] = StarIndex < WantedLevel ? 1.0f : 0.0f;
		StarScales[StarIndex] = 1.0f;
		FlashAlphas[StarIndex] = 0.0f;
	}

	RefreshStars(0.0f);

	if (WantedLevel <= 0)
	{
		SetVisibility(ESlateVisibility::Hidden);
	}
}

void UCodexWantedStarsWidget::EnsureAnimationArrays()
{
	FilledAlphas.SetNum(MaxWantedStars);
	StarScales.SetNum(MaxWantedStars);
	FlashAlphas.SetNum(MaxWantedStars);

	for (int32 StarIndex = 0; StarIndex < MaxWantedStars; ++StarIndex)
	{
		if (StarScales[StarIndex] <= KINDA_SMALL_NUMBER)
		{
			StarScales[StarIndex] = 1.0f;
		}
	}
}
