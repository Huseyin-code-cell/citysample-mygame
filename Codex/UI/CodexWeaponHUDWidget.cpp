#include "MyGame/Codex/UI/CodexWeaponHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "MyGame/Codex/UI/CodexRollingNumberWidget.h"
#include "MyGame/Codex/UI/CodexWeaponHUDDataAsset.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "Styling/SlateColor.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SWidget.h"

UCodexWeaponHUDWidget::UCodexWeaponHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> PanelTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Weapon/Panel/Textures/T_Codex_WeaponHUD_Panel.T_Codex_WeaponHUD_Panel"));
	if (PanelTextureFinder.Succeeded())
	{
		PanelBackgroundTexture = PanelTextureFinder.Object;
	}
}

void UCodexWeaponHUDWidget::SetWeaponHUDData(UCodexWeaponHUDDataAsset* InWeaponHUDData)
{
	WeaponHUDData = InWeaponHUDData;
	RefreshFromCurrentPawn(false);
}

void UCodexWeaponHUDWidget::RefreshFromCurrentPawn(const bool bAnimate)
{
	BindToInventory(ResolveCurrentInventory());
	RefreshFromInventory(bAnimate);
}

TSharedRef<SWidget> UCodexWeaponHUDWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexWeaponHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	RefreshFromCurrentPawn(false);
}

void UCodexWeaponHUDWidget::NativeDestruct()
{
	UnbindFromInventory();
	Super::NativeDestruct();
}

void UCodexWeaponHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UWeaponInventoryComponent* CurrentInventory = ResolveCurrentInventory();
	if (CurrentInventory != BoundInventory)
	{
		BindToInventory(CurrentInventory);
		RefreshFromInventory(false);
	}

	UpdateVisuals(InDeltaTime);
}

void UCodexWeaponHUDWidget::HandleActiveWeaponChanged(
	UWeaponDefinition* OldWeapon,
	UWeaponDefinition* NewWeapon,
	const int32 NewActiveSlotIndex)
{
	const int32 MagazineAmmo = BoundInventory ? BoundInventory->GetActiveMagazineAmmo() : 0;
	const int32 ReserveAmmo = BoundInventory ? BoundInventory->GetActiveReserveAmmo() : 0;
	ApplyWeaponEntry(NewWeapon, NewActiveSlotIndex, MagazineAmmo, ReserveAmmo, true);
}

void UCodexWeaponHUDWidget::HandleWeaponAmmoChanged(
	UWeaponDefinition* Weapon,
	const int32 CurrentMagazineAmmoValue,
	const int32 ReserveAmmoValue)
{
	if (!BoundInventory || Weapon != BoundInventory->GetActiveWeapon())
	{
		return;
	}

	const int32 PreviousMagazineAmmo = CurrentMagazineAmmo;
	CurrentMagazineAmmo = CurrentMagazineAmmoValue;
	CurrentReserveAmmo = ReserveAmmoValue;
	CurrentMagazineCapacity = Weapon ? FMath::Max(1, Weapon->MagazineCapacity) : CurrentMagazineCapacity;
	if (AmmoNumberWidget)
	{
		AmmoNumberWidget->SetAmmoValue(CurrentMagazineAmmo, CurrentReserveAmmo, bCurrentShowReserveAmmo, true);
	}
	SetTargetAmmoMeterFromCurrentAmmo(false);

	if (PreviousMagazineAmmo > 0 && CurrentMagazineAmmo <= 0)
	{
		AmmoMeterEmptyPulseAlpha = 1.0f;
	}
}

void UCodexWeaponHUDWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CodexWeaponRoot"));
	PanelSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponPanelSize"));
	PanelSizeBox->SetWidthOverride(PanelWidth);
	PanelSizeBox->SetHeightOverride(PanelHeight);
	WidgetTree->RootWidget = RootCanvas;

	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(PanelSizeBox);
	if (CanvasSlot)
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		CanvasSlot->SetAlignment(ScreenAlignment);
		CanvasSlot->SetPosition(ScreenPosition);
		CanvasSlot->SetSize(FVector2D(PanelWidth, PanelHeight));
	}

	UOverlay* PanelOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("WeaponPanelOverlay"));
	PanelSizeBox->SetContent(PanelOverlay);

	PanelBackgroundImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponPanelBackground"));
	ApplyPanelBrush(PanelBackgroundImage);
	UOverlaySlot* BackgroundSlot = PanelOverlay->AddChildToOverlay(PanelBackgroundImage);
	if (BackgroundSlot)
	{
		BackgroundSlot->SetHorizontalAlignment(HAlign_Fill);
		BackgroundSlot->SetVerticalAlignment(VAlign_Fill);
	}

	PanelFlashImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponPanelFlash"));
	ApplyPanelBrush(PanelFlashImage);
	UOverlaySlot* FlashSlot = PanelOverlay->AddChildToOverlay(PanelFlashImage);
	if (FlashSlot)
	{
		FlashSlot->SetHorizontalAlignment(HAlign_Fill);
		FlashSlot->SetVerticalAlignment(VAlign_Fill);
	}

	PanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WeaponPanelContent"));
	PanelBorder->SetBrushColor(FLinearColor::Transparent);
	PanelBorder->SetPadding(ContentPadding);
	UOverlaySlot* ContentBorderSlot = PanelOverlay->AddChildToOverlay(PanelBorder);
	if (ContentBorderSlot)
	{
		ContentBorderSlot->SetHorizontalAlignment(HAlign_Fill);
		ContentBorderSlot->SetVerticalAlignment(VAlign_Fill);
	}

	ContentSlideOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("WeaponContentSlideOverlay"));
	PanelBorder->SetContent(ContentSlideOverlay);

	OutgoingContentBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WeaponOutgoingContent"));
	OutgoingContentBox->SetVisibility(ESlateVisibility::Collapsed);
	UOverlaySlot* OutgoingContentSlot = ContentSlideOverlay->AddChildToOverlay(OutgoingContentBox);
	if (OutgoingContentSlot)
	{
		OutgoingContentSlot->SetHorizontalAlignment(HAlign_Fill);
		OutgoingContentSlot->SetVerticalAlignment(VAlign_Fill);
	}

	OutgoingIconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponOutgoingIconBox"));
	OutgoingIconBox->SetWidthOverride(IconSize);
	OutgoingIconBox->SetHeightOverride(IconSize);
	OutgoingIconBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	OutgoingWeaponIconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponOutgoingIcon"));
	USizeBoxSlot* OutgoingIconContentSlot = Cast<USizeBoxSlot>(OutgoingIconBox->SetContent(OutgoingWeaponIconImage));
	if (OutgoingIconContentSlot)
	{
		OutgoingIconContentSlot->SetHorizontalAlignment(HAlign_Fill);
		OutgoingIconContentSlot->SetVerticalAlignment(VAlign_Center);
	}

	OutgoingIconBoxSlot = OutgoingContentBox->AddChildToHorizontalBox(OutgoingIconBox);
	if (OutgoingIconBoxSlot)
	{
		OutgoingIconBoxSlot->SetHorizontalAlignment(HAlign_Center);
		OutgoingIconBoxSlot->SetVerticalAlignment(VAlign_Center);
		OutgoingIconBoxSlot->SetPadding(FMargin(0.0f, 0.0f, IconAmmoGap, 0.0f));
	}

	OutgoingAmmoBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WeaponOutgoingTextBox"));
	OutgoingAmmoBoxSlot = OutgoingContentBox->AddChildToHorizontalBox(OutgoingAmmoBox);
	if (OutgoingAmmoBoxSlot)
	{
		OutgoingAmmoBoxSlot->SetHorizontalAlignment(HAlign_Fill);
		OutgoingAmmoBoxSlot->SetVerticalAlignment(VAlign_Center);
		OutgoingAmmoBoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	OutgoingAmmoNumberWidget = WidgetTree->ConstructWidget<UCodexRollingNumberWidget>(
		UCodexRollingNumberWidget::StaticClass(),
		TEXT("OutgoingAmmoNumber"));
	ConfigureAmmoNumberWidget(OutgoingAmmoNumberWidget);

	ContentBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WeaponContent"));
	UOverlaySlot* CurrentContentSlot = ContentSlideOverlay->AddChildToOverlay(ContentBox);
	if (CurrentContentSlot)
	{
		CurrentContentSlot->SetHorizontalAlignment(HAlign_Fill);
		CurrentContentSlot->SetVerticalAlignment(VAlign_Fill);
	}

	IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponIconBox"));
	IconBox->SetWidthOverride(IconSize);
	IconBox->SetHeightOverride(IconSize);
	IconBox->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));

	WeaponIconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponIcon"));
	USizeBoxSlot* IconContentSlot = Cast<USizeBoxSlot>(IconBox->SetContent(WeaponIconImage));
	if (IconContentSlot)
	{
		IconContentSlot->SetHorizontalAlignment(HAlign_Fill);
		IconContentSlot->SetVerticalAlignment(VAlign_Center);
	}

	IconBoxSlot = ContentBox->AddChildToHorizontalBox(IconBox);
	if (IconBoxSlot)
	{
		IconBoxSlot->SetHorizontalAlignment(HAlign_Center);
		IconBoxSlot->SetVerticalAlignment(VAlign_Center);
		IconBoxSlot->SetPadding(FMargin(0.0f, 0.0f, IconAmmoGap, 0.0f));
	}

	AmmoBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WeaponTextBox"));
	AmmoBoxSlot = ContentBox->AddChildToHorizontalBox(AmmoBox);
	if (AmmoBoxSlot)
	{
		AmmoBoxSlot->SetHorizontalAlignment(HAlign_Fill);
		AmmoBoxSlot->SetVerticalAlignment(VAlign_Center);
		AmmoBoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	AmmoNumberWidget = WidgetTree->ConstructWidget<UCodexRollingNumberWidget>(
		UCodexRollingNumberWidget::StaticClass(),
		TEXT("AmmoNumber"));
	ConfigureAmmoNumberWidget(AmmoNumberWidget);

	UVerticalBoxSlot* AmmoSlot = AmmoBox->AddChildToVerticalBox(AmmoNumberWidget);
	ApplyAmmoNumberSlotLayout(AmmoSlot);

	UVerticalBoxSlot* OutgoingAmmoSlot = OutgoingAmmoBox->AddChildToVerticalBox(OutgoingAmmoNumberWidget);
	ApplyAmmoNumberSlotLayout(OutgoingAmmoSlot);

	USizeBox* AccentTrackBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponAccentTrackBox"));
	AccentTrackBox->SetHeightOverride(2.0f);
	AccentTrackLine = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponAccentTrackLine"));
	AccentTrackBox->SetContent(AccentTrackLine);
	UOverlaySlot* AccentTrackSlot = PanelOverlay->AddChildToOverlay(AccentTrackBox);
	if (AccentTrackSlot)
	{
		AccentTrackSlot->SetHorizontalAlignment(HAlign_Fill);
		AccentTrackSlot->SetVerticalAlignment(VAlign_Bottom);
		AccentTrackSlot->SetPadding(FMargin(50.0f, 0.0f, 50.0f, 20.0f));
	}

	USizeBox* AccentGlowBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponAccentGlowBox"));
	AccentGlowBox->SetHeightOverride(7.0f);
	AccentGlowLine = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponAccentGlowLine"));
	AccentGlowLine->SetRenderTransformPivot(FVector2D(0.0f, 0.5f));
	AccentGlowBox->SetContent(AccentGlowLine);
	UOverlaySlot* AccentGlowSlot = PanelOverlay->AddChildToOverlay(AccentGlowBox);
	if (AccentGlowSlot)
	{
		AccentGlowSlot->SetHorizontalAlignment(HAlign_Fill);
		AccentGlowSlot->SetVerticalAlignment(VAlign_Bottom);
		AccentGlowSlot->SetPadding(FMargin(44.0f, 0.0f, 44.0f, 18.0f));
	}

	USizeBox* AccentBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeaponAccentBox"));
	AccentBox->SetHeightOverride(2.0f);
	AccentLine = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("WeaponAccentLine"));
	AccentLine->SetRenderTransformPivot(FVector2D(0.0f, 0.5f));
	AccentBox->SetContent(AccentLine);
	UOverlaySlot* AccentSlot = PanelOverlay->AddChildToOverlay(AccentBox);
	if (AccentSlot)
	{
		AccentSlot->SetHorizontalAlignment(HAlign_Fill);
		AccentSlot->SetVerticalAlignment(VAlign_Bottom);
		AccentSlot->SetPadding(FMargin(50.0f, 0.0f, 50.0f, 20.0f));
	}

	UpdateVisuals(0.0f);
}

void UCodexWeaponHUDWidget::BindToInventory(UWeaponInventoryComponent* NewInventory)
{
	if (NewInventory == BoundInventory)
	{
		return;
	}

	UnbindFromInventory();
	BoundInventory = NewInventory;

	if (BoundInventory)
	{
		BoundInventory->OnActiveWeaponChanged.AddUniqueDynamic(this, &UCodexWeaponHUDWidget::HandleActiveWeaponChanged);
		BoundInventory->OnWeaponAmmoChanged.AddUniqueDynamic(this, &UCodexWeaponHUDWidget::HandleWeaponAmmoChanged);
	}
}

void UCodexWeaponHUDWidget::UnbindFromInventory()
{
	if (BoundInventory)
	{
		BoundInventory->OnActiveWeaponChanged.RemoveDynamic(this, &UCodexWeaponHUDWidget::HandleActiveWeaponChanged);
		BoundInventory->OnWeaponAmmoChanged.RemoveDynamic(this, &UCodexWeaponHUDWidget::HandleWeaponAmmoChanged);
	}

	BoundInventory = nullptr;
}

void UCodexWeaponHUDWidget::RefreshFromInventory(const bool bAnimate)
{
	if (!BoundInventory)
	{
		ApplyWeaponEntry(nullptr, INDEX_NONE, 0, 0, bAnimate);
		return;
	}

	ApplyWeaponEntry(
		BoundInventory->GetActiveWeapon(),
		BoundInventory->ActiveSlotIndex,
		BoundInventory->GetActiveMagazineAmmo(),
		BoundInventory->GetActiveReserveAmmo(),
		bAnimate);
}

void UCodexWeaponHUDWidget::ApplyWeaponEntry(
	UWeaponDefinition* ActiveWeapon,
	const int32 ActiveSlotIndex,
	const int32 MagazineAmmo,
	const int32 ReserveAmmo,
	const bool bAnimate)
{
	const FCodexWeaponHUDEntry* Entry = nullptr;
	if (WeaponHUDData)
	{
		Entry = &WeaponHUDData->ResolveEntry(ActiveSlotIndex, ActiveWeapon);
	}

	const UTexture2D* NewIcon = Entry ? Entry->Icon.Get() : nullptr;
	const bool bChangedWeapon = CurrentSlotIndex != ActiveSlotIndex || CurrentIcon != NewIcon;
	const int32 PreviousSlotIndex = CurrentSlotIndex;
	UTexture2D* PreviousIcon = CurrentIcon;
	const FLinearColor PreviousIconTint = CurrentIconTint;
	const FLinearColor PreviousAmmoTint = CurrentAmmoTint;
	const bool bPreviousShowAmmo = bCurrentShowAmmo;
	const bool bPreviousShowReserveAmmo = bCurrentShowReserveAmmo;
	const int32 PreviousMagazineAmmo = CurrentMagazineAmmo;
	const int32 PreviousReserveAmmo = CurrentReserveAmmo;
	const int32 SlideDirection = DetermineWeaponSlideDirection(PreviousSlotIndex, ActiveSlotIndex);

	CurrentSlotIndex = ActiveSlotIndex;
	CurrentMagazineAmmo = MagazineAmmo;
	CurrentReserveAmmo = ReserveAmmo;
	CurrentMagazineCapacity = ActiveWeapon ? FMath::Max(1, ActiveWeapon->MagazineCapacity) : 0;
	bCurrentShowAmmo = Entry && Entry->bShowAmmo && ActiveWeapon != nullptr;
	bCurrentShowReserveAmmo = !Entry || Entry->bShowReserveAmmo;
	CurrentIconTint = Entry ? Entry->IconTint : FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);
	CurrentAmmoTint = Entry ? Entry->AmmoTint : FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);
	CurrentIcon = const_cast<UTexture2D*>(NewIcon);

	ApplyContentRow(
		WeaponIconImage,
		AmmoBox,
		AmmoNumberWidget,
		CurrentIcon,
		CurrentIconTint,
		CurrentAmmoTint,
		CurrentMagazineAmmo,
		CurrentReserveAmmo,
		bCurrentShowAmmo,
		bCurrentShowReserveAmmo,
		bAnimate && !bChangedWeapon);
	ConfigureContentRow(IconBoxSlot, bCurrentShowAmmo);
	SetTargetAmmoMeterFromCurrentAmmo(!bAnimate || bChangedWeapon);

	const float TargetPanelWidth = bCurrentShowAmmo ? PanelWidth : UnarmedPanelWidth;
	if (PanelSizeBox)
	{
		PanelSizeBox->SetWidthOverride(TargetPanelWidth);
		PanelSizeBox->SetHeightOverride(PanelHeight);
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(PanelSizeBox->Slot))
		{
			CanvasSlot->SetSize(FVector2D(TargetPanelWidth, PanelHeight));
		}
	}

	if (IconBoxSlot)
	{
		ConfigureContentRow(IconBoxSlot, bCurrentShowAmmo);
	}

	if (bAnimate && bChangedWeapon)
	{
		StartContentSlide(
			SlideDirection,
			PreviousIcon,
			PreviousIconTint,
			PreviousAmmoTint,
			PreviousMagazineAmmo,
			PreviousReserveAmmo,
			bPreviousShowAmmo,
			bPreviousShowReserveAmmo);
		IconAlpha = 1.0f;
		IconScale = 1.0f;
		FlashAlpha = 1.0f;
	}
	else if (!bAnimate)
	{
		IconAlpha = 1.0f;
		IconScale = 1.0f;
		FlashAlpha = 0.0f;
	}

	UpdateVisuals(0.0f);
}

void UCodexWeaponHUDWidget::ApplyContentRow(
	UImage* InIconImage,
	UVerticalBox* InAmmoBox,
	UCodexRollingNumberWidget* InAmmoNumberWidget,
	UTexture2D* InIcon,
	const FLinearColor& InIconTint,
	const FLinearColor& InAmmoTint,
	const int32 MagazineAmmo,
	const int32 ReserveAmmo,
	const bool bShowAmmo,
	const bool bShowReserveAmmo,
	const bool bAnimateNumber) const
{
	if (InIconImage)
	{
		FSlateBrush IconBrush;
		IconBrush.SetResourceObject(InIcon);
		IconBrush.ImageSize = FVector2D(IconSize);
		InIconImage->SetBrush(IconBrush);
		InIconImage->SetColorAndOpacity(InIconTint);
	}

	if (InAmmoNumberWidget)
	{
		ConfigureAmmoNumberWidget(InAmmoNumberWidget);
		InAmmoNumberWidget->SetVisibility(bShowAmmo ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		InAmmoNumberWidget->SetNumberTint(InAmmoTint);
		InAmmoNumberWidget->SetAmmoValue(MagazineAmmo, ReserveAmmo, bShowReserveAmmo, bAnimateNumber);
	}

	if (InAmmoBox)
	{
		InAmmoBox->SetVisibility(bShowAmmo ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCodexWeaponHUDWidget::ConfigureAmmoNumberWidget(UCodexRollingNumberWidget* InAmmoNumberWidget) const
{
	if (!InAmmoNumberWidget)
	{
		return;
	}

	InAmmoNumberWidget->ConfigureNumberLayout(
		AmmoMainGlyphSize,
		AmmoSuffixGlyphSize,
		AmmoGlyphSpacing,
		AmmoSpaceGlyphWidth,
		AmmoRollDistance,
		AmmoGlyphVerticalPadding);

	FWidgetTransform NumberTransform;
	NumberTransform.Translation = AmmoNumberRenderOffset;
	NumberTransform.Scale = AmmoNumberRenderScale;
	InAmmoNumberWidget->SetRenderTransformPivot(FVector2D(1.0f, 0.5f));
	InAmmoNumberWidget->SetRenderTransform(NumberTransform);
}

void UCodexWeaponHUDWidget::ApplyAmmoNumberSlotLayout(UVerticalBoxSlot* InAmmoSlot) const
{
	if (!InAmmoSlot)
	{
		return;
	}

	InAmmoSlot->SetHorizontalAlignment(HAlign_Right);
	InAmmoSlot->SetVerticalAlignment(VAlign_Center);
	FMargin AdjustedPadding = AmmoNumberPadding;
	AdjustedPadding.Right += AmmoNumberRightInset;
	InAmmoSlot->SetPadding(AdjustedPadding);
}

void UCodexWeaponHUDWidget::ConfigureContentRow(UHorizontalBoxSlot* InIconBoxSlot, const bool bShowAmmo) const
{
	if (!InIconBoxSlot)
	{
		return;
	}

	InIconBoxSlot->SetPadding(bShowAmmo ? FMargin(0.0f, 0.0f, IconAmmoGap, 0.0f) : FMargin(0.0f));
	InIconBoxSlot->SetSize(bShowAmmo ? FSlateChildSize(ESlateSizeRule::Automatic) : FSlateChildSize(ESlateSizeRule::Fill));
	InIconBoxSlot->SetHorizontalAlignment(HAlign_Center);
	InIconBoxSlot->SetVerticalAlignment(VAlign_Center);
}

void UCodexWeaponHUDWidget::StartContentSlide(
	const int32 InSlideDirection,
	UTexture2D* PreviousIcon,
	const FLinearColor& PreviousIconTint,
	const FLinearColor& PreviousAmmoTint,
	const int32 PreviousMagazineAmmo,
	const int32 PreviousReserveAmmo,
	const bool bPreviousShowAmmo,
	const bool bPreviousShowReserveAmmo)
{
	if (!ContentBox || !OutgoingContentBox || InSlideDirection == 0)
	{
		bContentSlideActive = false;
		ContentSlideAlpha = 1.0f;
		ContentSlideDirection = 0;
		if (OutgoingContentBox)
		{
			OutgoingContentBox->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	ApplyContentRow(
		OutgoingWeaponIconImage,
		OutgoingAmmoBox,
		OutgoingAmmoNumberWidget,
		PreviousIcon,
		PreviousIconTint,
		PreviousAmmoTint,
		PreviousMagazineAmmo,
		PreviousReserveAmmo,
		bPreviousShowAmmo,
		bPreviousShowReserveAmmo,
		false);
	ConfigureContentRow(OutgoingIconBoxSlot, bPreviousShowAmmo);

	OutgoingContentBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	ContentSlideDirection = InSlideDirection;
	ContentSlideAlpha = 0.0f;
	bContentSlideActive = true;
	UpdateContentSlide(0.0f);
}

void UCodexWeaponHUDWidget::UpdateContentSlide(const float DeltaTime)
{
	if (!ContentBox)
	{
		return;
	}

	if (!bContentSlideActive || ContentSlideDirection == 0)
	{
		FWidgetTransform IdentityTransform;
		ContentBox->SetRenderTransform(IdentityTransform);
		ContentBox->SetRenderOpacity(1.0f);
		if (OutgoingContentBox)
		{
			OutgoingContentBox->SetRenderTransform(IdentityTransform);
			OutgoingContentBox->SetRenderOpacity(0.0f);
			OutgoingContentBox->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	if (DeltaTime > 0.0f)
	{
		ContentSlideAlpha = FMath::FInterpTo(ContentSlideAlpha, 1.0f, DeltaTime, ContentSlideInterpSpeed);
	}

	if (FMath::IsNearlyEqual(ContentSlideAlpha, 1.0f, 0.01f))
	{
		ContentSlideAlpha = 1.0f;
	}

	const float SlideProgress = FMath::Clamp(ContentSlideAlpha, 0.0f, 1.0f);
	FWidgetTransform CurrentTransform;
	CurrentTransform.Translation = FVector2D(
		static_cast<float>(-ContentSlideDirection) * ContentSlideDistance * (1.0f - SlideProgress),
		0.0f);
	ContentBox->SetRenderTransform(CurrentTransform);
	ContentBox->SetRenderOpacity(0.68f + SlideProgress * 0.32f);

	if (OutgoingContentBox)
	{
		FWidgetTransform OutgoingTransform;
		OutgoingTransform.Translation = FVector2D(
			static_cast<float>(ContentSlideDirection) * ContentSlideDistance * SlideProgress,
			0.0f);
		OutgoingContentBox->SetRenderTransform(OutgoingTransform);
		OutgoingContentBox->SetRenderOpacity(1.0f - SlideProgress);
	}

	if (SlideProgress >= 1.0f)
	{
		bContentSlideActive = false;
		ContentSlideDirection = 0;
		if (OutgoingContentBox)
		{
			OutgoingContentBox->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UCodexWeaponHUDWidget::ApplyPanelBrush(UImage* TargetImage) const
{
	if (!TargetImage)
	{
		return;
	}

	FSlateBrush PanelBrush;
	if (PanelBackgroundTexture)
	{
		PanelBrush.SetResourceObject(PanelBackgroundTexture);
		PanelBrush.ImageSize = FVector2D(PanelWidth, PanelHeight);
	}
	TargetImage->SetBrush(PanelBrush);
}

void UCodexWeaponHUDWidget::SetTargetAmmoMeterFromCurrentAmmo(const bool bSnapToTarget)
{
	if (!bCurrentShowAmmo || CurrentMagazineCapacity <= 0)
	{
		TargetAmmoMeterRatio = 0.0f;
	}
	else
	{
		TargetAmmoMeterRatio = FMath::Clamp(
			static_cast<float>(FMath::Max(0, CurrentMagazineAmmo)) / static_cast<float>(CurrentMagazineCapacity),
			0.0f,
			1.0f);
	}

	if (bSnapToTarget)
	{
		DisplayedAmmoMeterRatio = TargetAmmoMeterRatio;
	}
}

void UCodexWeaponHUDWidget::UpdateVisuals(const float DeltaTime)
{
	const float SafeDeltaTime = FMath::Max(0.0f, DeltaTime);
	if (SafeDeltaTime > 0.0f)
	{
		IconAlpha = FMath::FInterpTo(IconAlpha, 1.0f, SafeDeltaTime, IconFadeSpeed);
		IconScale = FMath::FInterpTo(IconScale, 1.0f, SafeDeltaTime, IconScaleSpeed);
		DisplayedAmmoMeterRatio = FMath::FInterpTo(
			DisplayedAmmoMeterRatio,
			TargetAmmoMeterRatio,
			SafeDeltaTime,
			AmmoMeterInterpSpeed);
		FlashAlpha = FMath::Max(0.0f, FlashAlpha - SafeDeltaTime * FlashFadeSpeed);
		AmmoMeterEmptyPulseAlpha = FMath::Max(0.0f, AmmoMeterEmptyPulseAlpha - SafeDeltaTime * AmmoMeterEmptyPulseFadeSpeed);
	}

	if (FMath::IsNearlyEqual(DisplayedAmmoMeterRatio, TargetAmmoMeterRatio, 0.002f))
	{
		DisplayedAmmoMeterRatio = TargetAmmoMeterRatio;
	}
	UpdateContentSlide(SafeDeltaTime);

	if (WeaponIconImage)
	{
		FWidgetTransform IconTransform;
		IconTransform.Scale = FVector2D(IconScale);
		WeaponIconImage->SetRenderTransform(IconTransform);

		FLinearColor Tint = CurrentIconTint;
		Tint.R = FMath::Clamp(Tint.R + FlashAlpha * 0.08f, 0.0f, 1.0f);
		Tint.G = FMath::Clamp(Tint.G + FlashAlpha * 0.08f, 0.0f, 1.0f);
		Tint.B = FMath::Clamp(Tint.B + FlashAlpha * 0.08f, 0.0f, 1.0f);
		Tint.A *= IconAlpha;
		WeaponIconImage->SetColorAndOpacity(Tint);
	}

	if (PanelBackgroundImage)
	{
		PanelBackgroundImage->SetColorAndOpacity(PanelBackgroundTexture ? FLinearColor::White : PanelColor);
	}

	if (PanelFlashImage)
	{
		PanelFlashImage->SetColorAndOpacity(FLinearColor(1.0f, 0.86f, 0.56f, FlashAlpha * 0.18f));
	}

	const bool bShowAmmoMeter = bCurrentShowAmmo && CurrentMagazineCapacity > 0;
	const ESlateVisibility AmmoMeterVisibility = bShowAmmoMeter ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (AccentTrackLine)
	{
		AccentTrackLine->SetVisibility(AmmoMeterVisibility);
		AccentTrackLine->SetColorAndOpacity(FLinearColor(0.72f, 0.69f, 0.62f, bShowAmmoMeter ? 0.28f : 0.0f));
	}

	const FLinearColor MeterColor = GetAmmoMeterColor(DisplayedAmmoMeterRatio);
	FWidgetTransform MeterTransform;
	MeterTransform.Scale = FVector2D(FMath::Clamp(DisplayedAmmoMeterRatio, 0.0f, 1.0f), 1.0f);
	if (AccentLine)
	{
		AccentLine->SetVisibility(AmmoMeterVisibility);
		AccentLine->SetRenderTransform(MeterTransform);
		FLinearColor DrawAccent = MeterColor;
		DrawAccent.A *= 0.76f + FlashAlpha * 0.18f + AmmoMeterEmptyPulseAlpha * 0.30f;
		AccentLine->SetColorAndOpacity(DrawAccent);
	}

	if (AccentGlowLine)
	{
		AccentGlowLine->SetVisibility(AmmoMeterVisibility);
		AccentGlowLine->SetRenderTransform(MeterTransform);
		FLinearColor DrawAccentGlow = MeterColor;
		DrawAccentGlow.A *= 0.14f + FlashAlpha * 0.16f + AmmoMeterEmptyPulseAlpha * 0.34f;
		AccentGlowLine->SetColorAndOpacity(DrawAccentGlow);
	}
}

int32 UCodexWeaponHUDWidget::DetermineWeaponSlideDirection(
	const int32 PreviousSlotIndex,
	const int32 NewSlotIndex) const
{
	if (PreviousSlotIndex == INDEX_NONE || NewSlotIndex == INDEX_NONE || PreviousSlotIndex == NewSlotIndex)
	{
		return 0;
	}

	if (BoundInventory && BoundInventory->NumSlots > 1)
	{
		const int32 SlotCount = BoundInventory->NumSlots;
		if (PreviousSlotIndex >= 0 && PreviousSlotIndex < SlotCount && NewSlotIndex >= 0 && NewSlotIndex < SlotCount)
		{
			const int32 ForwardSteps = (NewSlotIndex - PreviousSlotIndex + SlotCount) % SlotCount;
			const int32 BackwardSteps = (PreviousSlotIndex - NewSlotIndex + SlotCount) % SlotCount;
			if (ForwardSteps != 0 || BackwardSteps != 0)
			{
				return ForwardSteps <= BackwardSteps ? -1 : 1;
			}
		}
	}

	return NewSlotIndex > PreviousSlotIndex ? -1 : 1;
}

FLinearColor UCodexWeaponHUDWidget::GetAmmoMeterColor(const float AmmoRatio) const
{
	const FLinearColor HealthyColor = AccentColor;
	const FLinearColor LowColor = FLinearColor(1.0f, 0.49f, 0.15f, 0.96f);
	const FLinearColor EmptyColor = FLinearColor(1.0f, 0.12f, 0.04f, 1.0f);
	const float ClampedRatio = FMath::Clamp(AmmoRatio, 0.0f, 1.0f);

	if (ClampedRatio <= 0.15f)
	{
		return FLinearColor::LerpUsingHSV(EmptyColor, LowColor, ClampedRatio / 0.15f);
	}

	if (ClampedRatio <= 0.35f)
	{
		return FLinearColor::LerpUsingHSV(LowColor, HealthyColor, (ClampedRatio - 0.15f) / 0.20f);
	}

	return HealthyColor;
}

UWeaponInventoryComponent* UCodexWeaponHUDWidget::ResolveCurrentInventory() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	return Pawn ? Pawn->FindComponentByClass<UWeaponInventoryComponent>() : nullptr;
}
