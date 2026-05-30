#include "MyGame/Codex/UI/CodexRollingNumberWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SWidget.h"

UCodexRollingNumberWidget::UCodexRollingNumberWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> DigitAtlasFinder(
		TEXT("/Game/GAME/Codex/UI/Common/Textures/T_Codex_UI_DigitAtlas.T_Codex_UI_DigitAtlas"));
	if (DigitAtlasFinder.Succeeded())
	{
		DigitAtlasTexture = DigitAtlasFinder.Object;
	}
}

void UCodexRollingNumberWidget::SetNumberText(
	const FString& MainText,
	const FString& SuffixText,
	const bool bAnimate)
{
	PendingAmmoSteps.Reset();
	ApplyNumberText(MainText, SuffixText, bAnimate, 1);
}

void UCodexRollingNumberWidget::SetAmmoValue(
	const int32 MagazineAmmo,
	const int32 ReserveAmmo,
	const bool bShowReserveAmmo,
	const bool bAnimate)
{
	const int32 ClampedMagazineAmmo = FMath::Max(0, MagazineAmmo);
	const int32 ClampedReserveAmmo = FMath::Max(0, ReserveAmmo);
	if (bAnimate && bHasMagazineValue && ClampedMagazineAmmo != LastMagazineValue)
	{
		const int32 Delta = ClampedMagazineAmmo - LastMagazineValue;
		const int32 StepCount = FMath::Abs(Delta);
		if (StepCount > 1 && StepCount <= MaxQueuedAmmoSteps)
		{
			PendingAmmoSteps.Reset();
			PendingReserveAmmo = ClampedReserveAmmo;
			bPendingShowReserveAmmo = bShowReserveAmmo;

			const int32 StepDirection = Delta > 0 ? 1 : -1;
			for (int32 Value = LastMagazineValue + StepDirection; Value != ClampedMagazineAmmo + StepDirection; Value += StepDirection)
			{
				PendingAmmoSteps.Add(Value);
			}

			PumpQueuedAmmoStep();
			return;
		}
	}

	PendingAmmoSteps.Reset();
	ApplyQueuedAmmoValue(ClampedMagazineAmmo, ClampedReserveAmmo, bShowReserveAmmo, bAnimate);
}

void UCodexRollingNumberWidget::SetNumberTint(const FLinearColor InMainTint)
{
	MainTint = InMainTint;
	SuffixTint = InMainTint;
	SuffixTint.A *= 0.68f;

	for (FCodexRollingGlyphSlot& GlyphSlot : GlyphSlots)
	{
		if (GlyphSlot.CurrentImage)
		{
			GlyphSlot.CurrentImage->SetColorAndOpacity(GlyphSlot.bSuffixGlyph ? SuffixTint : MainTint);
		}
		if (GlyphSlot.OutgoingImage)
		{
			GlyphSlot.OutgoingImage->SetColorAndOpacity(GlyphSlot.bSuffixGlyph ? SuffixTint : MainTint);
		}
	}
}

void UCodexRollingNumberWidget::ConfigureNumberLayout(
	const FVector2D InMainGlyphSize,
	const FVector2D InSuffixGlyphSize,
	const float InGlyphSpacing,
	const float InSpaceGlyphWidth,
	const float InRollDistance,
	const float InGlyphVerticalPadding)
{
	MainGlyphSize = FVector2D(FMath::Max(1.0f, InMainGlyphSize.X), FMath::Max(1.0f, InMainGlyphSize.Y));
	SuffixGlyphSize = FVector2D(FMath::Max(1.0f, InSuffixGlyphSize.X), FMath::Max(1.0f, InSuffixGlyphSize.Y));
	GlyphSpacing = InGlyphSpacing;
	SpaceGlyphWidth = FMath::Max(0.0f, InSpaceGlyphWidth);
	RollDistance = FMath::Max(0.0f, InRollDistance);
	GlyphVerticalPadding = FMath::Max(0.0f, InGlyphVerticalPadding);

	for (FCodexRollingGlyphSlot& GlyphSlot : GlyphSlots)
	{
		UpdateGlyphSlotStyle(GlyphSlot, GlyphSlot.bSuffixGlyph);
		SetGlyphBrush(GlyphSlot.CurrentImage, GlyphSlot.CurrentCharacter, GlyphSlot.bSuffixGlyph);
		SetGlyphBrush(GlyphSlot.OutgoingImage, GlyphSlot.OutgoingCharacter, GlyphSlot.bSuffixGlyph);
	}
}

void UCodexRollingNumberWidget::ResetNumberAnimation()
{
	PendingAmmoSteps.Reset();
	for (FCodexRollingGlyphSlot& GlyphSlot : GlyphSlots)
	{
		GlyphSlot.bRolling = false;
		GlyphSlot.RollAlpha = 1.0f;
		GlyphSlot.RollDirection = 0;
		UpdateGlyphAnimation(GlyphSlot, 0.0f);
	}
}

TSharedRef<SWidget> UCodexRollingNumberWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexRollingNumberWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	bool bAnyRolling = false;
	for (FCodexRollingGlyphSlot& GlyphSlot : GlyphSlots)
	{
		UpdateGlyphAnimation(GlyphSlot, InDeltaTime);
		bAnyRolling |= GlyphSlot.bRolling;
	}

	if (!bAnyRolling && PendingAmmoSteps.Num() > 0)
	{
		PumpQueuedAmmoStep();
	}
}

void UCodexRollingNumberWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CodexRollingNumberRoot"));
	WidgetTree->RootWidget = RootBox;
}

void UCodexRollingNumberWidget::ApplyNumberText(
	const FString& MainText,
	const FString& SuffixText,
	const bool bAnimate,
	const int32 RollDirection)
{
	const FString FullText = MainText + SuffixText;
	EnsureGlyphSlotCount(FullText.Len());

	for (int32 Index = 0; Index < GlyphSlots.Num(); ++Index)
	{
		FCodexRollingGlyphSlot& GlyphSlot = GlyphSlots[Index];
		const bool bSuffixGlyph = Index >= MainText.Len();
		GlyphSlot.bSuffixGlyph = bSuffixGlyph;
		UpdateGlyphSlotStyle(GlyphSlot, bSuffixGlyph);

		const TCHAR NewCharacter = FullText.IsValidIndex(Index) ? FullText[Index] : TEXT(' ');
		SetGlyphCharacter(GlyphSlot, NewCharacter, bAnimate, RollDirection);
	}
}

void UCodexRollingNumberWidget::ApplyQueuedAmmoValue(
	const int32 MagazineAmmo,
	const int32 ReserveAmmo,
	const bool bShowReserveAmmo,
	const bool bAnimate)
{
	const int32 RollDirection = bHasMagazineValue && MagazineAmmo < LastMagazineValue ? 1 : -1;
	const FString MainText = FString::FromInt(FMath::Max(0, MagazineAmmo));
	const FString SuffixText = bShowReserveAmmo ? FString::Printf(TEXT("/%d"), FMath::Max(0, ReserveAmmo)) : FString();
	ApplyNumberText(MainText, SuffixText, bAnimate, RollDirection);

	LastMagazineValue = FMath::Max(0, MagazineAmmo);
	LastReserveValue = FMath::Max(0, ReserveAmmo);
	bLastShowReserveAmmo = bShowReserveAmmo;
	bHasMagazineValue = true;
}

void UCodexRollingNumberWidget::PumpQueuedAmmoStep()
{
	if (PendingAmmoSteps.Num() <= 0)
	{
		return;
	}

	const int32 NextMagazineAmmo = PendingAmmoSteps[0];
	PendingAmmoSteps.RemoveAt(0);
	ApplyQueuedAmmoValue(NextMagazineAmmo, PendingReserveAmmo, bPendingShowReserveAmmo, true);
}

void UCodexRollingNumberWidget::EnsureGlyphSlotCount(const int32 RequiredCount)
{
	if (GlyphSlots.Num() == RequiredCount)
	{
		return;
	}

	RebuildGlyphSlots(RequiredCount);
}

void UCodexRollingNumberWidget::RebuildGlyphSlots(const int32 RequiredCount)
{
	if (!RootBox || !WidgetTree)
	{
		return;
	}

	RootBox->ClearChildren();
	GlyphSlots.Reset();
	GlyphSlots.SetNum(FMath::Max(0, RequiredCount));

	for (int32 Index = 0; Index < GlyphSlots.Num(); ++Index)
	{
		FCodexRollingGlyphSlot& GlyphSlot = GlyphSlots[Index];
		GlyphSlot.SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("RollingGlyph_%02d_Size"), Index));
		GlyphSlot.Overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), *FString::Printf(TEXT("RollingGlyph_%02d_Overlay"), Index));
		GlyphSlot.OutgoingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("RollingGlyph_%02d_Outgoing"), Index));
		GlyphSlot.CurrentImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), *FString::Printf(TEXT("RollingGlyph_%02d_Current"), Index));

		GlyphSlot.SizeBox->SetContent(GlyphSlot.Overlay);

		UOverlaySlot* OutgoingSlot = GlyphSlot.Overlay->AddChildToOverlay(GlyphSlot.OutgoingImage);
		if (OutgoingSlot)
		{
			OutgoingSlot->SetHorizontalAlignment(HAlign_Fill);
			OutgoingSlot->SetVerticalAlignment(VAlign_Center);
		}

		UOverlaySlot* CurrentSlot = GlyphSlot.Overlay->AddChildToOverlay(GlyphSlot.CurrentImage);
		if (CurrentSlot)
		{
			CurrentSlot->SetHorizontalAlignment(HAlign_Fill);
			CurrentSlot->SetVerticalAlignment(VAlign_Center);
		}

		UHorizontalBoxSlot* RootSlot = RootBox->AddChildToHorizontalBox(GlyphSlot.SizeBox);
		if (RootSlot)
		{
			RootSlot->SetHorizontalAlignment(HAlign_Center);
			RootSlot->SetVerticalAlignment(VAlign_Center);
			RootSlot->SetPadding(FMargin(0.0f, 0.0f, Index < GlyphSlots.Num() - 1 ? GlyphSpacing : 0.0f, 0.0f));
		}

		GlyphSlot.CurrentCharacter = TEXT('\0');
		GlyphSlot.OutgoingCharacter = TEXT('\0');
		GlyphSlot.RollAlpha = 1.0f;
	}
}

void UCodexRollingNumberWidget::UpdateGlyphSlotStyle(FCodexRollingGlyphSlot& GlyphSlot, const bool bSuffixGlyph)
{
	if (!GlyphSlot.SizeBox)
	{
		return;
	}

	const FVector2D GlyphSize = bSuffixGlyph ? SuffixGlyphSize : MainGlyphSize;
	const float Width = GetGlyphSlotWidth(GlyphSlot.CurrentCharacter, bSuffixGlyph);
	GlyphSlot.SizeBox->SetWidthOverride(Width);
	GlyphSlot.SizeBox->SetHeightOverride(GlyphSize.Y + GlyphVerticalPadding * 2.0f);
}

void UCodexRollingNumberWidget::SetGlyphCharacter(
	FCodexRollingGlyphSlot& GlyphSlot,
	const TCHAR NewCharacter,
	const bool bAnimate,
	const int32 RollDirection)
{
	const TCHAR SanitizedCharacter = IsGlyphSupported(NewCharacter) ? NewCharacter : TEXT(' ');
	if (GlyphSlot.CurrentCharacter == SanitizedCharacter)
	{
		return;
	}

	GlyphSlot.OutgoingCharacter = GlyphSlot.CurrentCharacter;
	GlyphSlot.CurrentCharacter = SanitizedCharacter;
	UpdateGlyphSlotStyle(GlyphSlot, GlyphSlot.bSuffixGlyph);
	SetGlyphBrush(GlyphSlot.CurrentImage, GlyphSlot.CurrentCharacter, GlyphSlot.bSuffixGlyph);
	SetGlyphBrush(GlyphSlot.OutgoingImage, GlyphSlot.OutgoingCharacter, GlyphSlot.bSuffixGlyph);

	const bool bCanRoll = bAnimate && GlyphSlot.OutgoingCharacter != TEXT('\0') && GlyphSlot.OutgoingCharacter != TEXT(' ') && GlyphSlot.CurrentCharacter != TEXT(' ');
	GlyphSlot.bRolling = bCanRoll;
	GlyphSlot.RollAlpha = bCanRoll ? 0.0f : 1.0f;
	GlyphSlot.RollDirection = RollDirection == 0 ? 1 : RollDirection;
	UpdateGlyphAnimation(GlyphSlot, 0.0f);
}

void UCodexRollingNumberWidget::SetGlyphBrush(UImage* TargetImage, const TCHAR Character, const bool bSuffixGlyph) const
{
	if (!TargetImage)
	{
		return;
	}

	if (Character == TEXT('\0') || Character == TEXT(' ') || !DigitAtlasTexture)
	{
		FSlateBrush EmptyBrush;
		TargetImage->SetBrush(EmptyBrush);
		TargetImage->SetColorAndOpacity(FLinearColor::Transparent);
		return;
	}

	const int32 GlyphIndex = GetGlyphIndex(Character);
	if (GlyphIndex == INDEX_NONE || GlyphCharacters.Len() <= 0)
	{
		FSlateBrush EmptyBrush;
		TargetImage->SetBrush(EmptyBrush);
		TargetImage->SetColorAndOpacity(FLinearColor::Transparent);
		return;
	}

	const float GlyphCount = static_cast<float>(GlyphCharacters.Len());
	const float MinU = static_cast<float>(GlyphIndex) / GlyphCount;
	const float MaxU = static_cast<float>(GlyphIndex + 1) / GlyphCount;
	const FVector2D GlyphSize = bSuffixGlyph ? SuffixGlyphSize : MainGlyphSize;

	FSlateBrush GlyphBrush;
	GlyphBrush.SetResourceObject(DigitAtlasTexture);
	GlyphBrush.SetImageSize(GlyphSize);
	GlyphBrush.SetUVRegion(FBox2f(FVector2f(MinU, 0.0f), FVector2f(MaxU, 1.0f)));
	TargetImage->SetBrush(GlyphBrush);
	TargetImage->SetColorAndOpacity(bSuffixGlyph ? SuffixTint : MainTint);
}

void UCodexRollingNumberWidget::UpdateGlyphAnimation(FCodexRollingGlyphSlot& GlyphSlot, const float DeltaTime)
{
	if (DeltaTime > 0.0f && GlyphSlot.bRolling)
	{
		GlyphSlot.RollAlpha = FMath::FInterpTo(GlyphSlot.RollAlpha, 1.0f, DeltaTime, RollInterpSpeed);
		if (FMath::IsNearlyEqual(GlyphSlot.RollAlpha, 1.0f, 0.01f))
		{
			GlyphSlot.RollAlpha = 1.0f;
		}
	}

	const float Alpha = FMath::Clamp(GlyphSlot.RollAlpha, 0.0f, 1.0f);
	if (GlyphSlot.CurrentImage)
	{
		FWidgetTransform CurrentTransform;
		CurrentTransform.Translation = FVector2D(0.0f, -static_cast<float>(GlyphSlot.RollDirection) * RollDistance * (1.0f - Alpha));
		GlyphSlot.CurrentImage->SetRenderTransform(CurrentTransform);
		GlyphSlot.CurrentImage->SetRenderOpacity(0.58f + Alpha * 0.42f);
	}

	if (GlyphSlot.OutgoingImage)
	{
		FWidgetTransform OutgoingTransform;
		OutgoingTransform.Translation = FVector2D(0.0f, static_cast<float>(GlyphSlot.RollDirection) * RollDistance * Alpha);
		GlyphSlot.OutgoingImage->SetRenderTransform(OutgoingTransform);
		GlyphSlot.OutgoingImage->SetRenderOpacity(GlyphSlot.bRolling ? 1.0f - Alpha : 0.0f);
	}

	if (Alpha >= 1.0f)
	{
		GlyphSlot.bRolling = false;
	}
}

bool UCodexRollingNumberWidget::IsGlyphSupported(const TCHAR Character) const
{
	return Character == TEXT(' ') || GetGlyphIndex(Character) != INDEX_NONE;
}

int32 UCodexRollingNumberWidget::GetGlyphIndex(const TCHAR Character) const
{
	for (int32 Index = 0; Index < GlyphCharacters.Len(); ++Index)
	{
		if (GlyphCharacters[Index] == Character)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}

float UCodexRollingNumberWidget::GetGlyphSlotWidth(const TCHAR Character, const bool bSuffixGlyph) const
{
	if (Character == TEXT(' '))
	{
		return SpaceGlyphWidth;
	}

	const FVector2D GlyphSize = bSuffixGlyph ? SuffixGlyphSize : MainGlyphSize;
	if (Character == TEXT('/'))
	{
		return bSuffixGlyph ? GlyphSize.X * 0.74f : GlyphSize.X * 0.68f;
	}
	if (Character == TEXT(',') || Character == TEXT('.'))
	{
		return bSuffixGlyph ? GlyphSize.X * 0.50f : GlyphSize.X * 0.46f;
	}
	if (Character == TEXT('1'))
	{
		return bSuffixGlyph ? GlyphSize.X * 0.72f : GlyphSize.X * 0.70f;
	}
	if (Character == TEXT('$'))
	{
		return GlyphSize.X * 0.92f;
	}

	return GlyphSize.X;
}
