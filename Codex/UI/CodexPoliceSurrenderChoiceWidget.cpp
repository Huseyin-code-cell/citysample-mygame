#include "MyGame/Codex/UI/CodexPoliceSurrenderChoiceWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Styling/SlateBrush.h"
#include "UObject/SoftObjectPath.h"
#include "Widgets/SWidget.h"

namespace CodexPoliceSurrenderChoice
{
	static const TCHAR* PanelTexturePath = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/Textures/T_Codex_PoliceSurrender_Panel.T_Codex_PoliceSurrender_Panel");
	static const TCHAR* ChoiceGlowTexturePath = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/Textures/T_Codex_PoliceSurrender_ChoiceGlow.T_Codex_PoliceSurrender_ChoiceGlow");
	static const TCHAR* SurrenderIconTexturePath = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/Textures/T_Codex_PoliceSurrender_Cuffs.T_Codex_PoliceSurrender_Cuffs");
	static const TCHAR* ResistIconTexturePath = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/Textures/T_Codex_PoliceSurrender_Resist.T_Codex_PoliceSurrender_Resist");
	static const TCHAR* TimerRingTexturePath = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/Textures/T_Codex_PoliceSurrender_TimerRing.T_Codex_PoliceSurrender_TimerRing");

	UTexture2D* LoadOptionalTexture(const TCHAR* TexturePath)
	{
		return Cast<UTexture2D>(FSoftObjectPath(TexturePath).TryLoad());
	}

	void ConfigureCenteredCanvasSlot(UCanvasPanelSlot* Slot, const FVector2D& Position, const FVector2D& Size, const int32 ZOrder)
	{
		if (!Slot)
		{
			return;
		}

		Slot->SetAnchors(FAnchors(0.5f, 0.5f));
		Slot->SetAlignment(FVector2D(0.5f, 0.5f));
		Slot->SetPosition(Position);
		Slot->SetSize(Size);
		Slot->SetZOrder(ZOrder);
	}
}

UCodexPoliceSurrenderChoiceWidget::UCodexPoliceSurrenderChoiceWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);

	PanelTexture = CodexPoliceSurrenderChoice::LoadOptionalTexture(CodexPoliceSurrenderChoice::PanelTexturePath);
	ChoiceGlowTexture = CodexPoliceSurrenderChoice::LoadOptionalTexture(CodexPoliceSurrenderChoice::ChoiceGlowTexturePath);
	SurrenderIconTexture = CodexPoliceSurrenderChoice::LoadOptionalTexture(CodexPoliceSurrenderChoice::SurrenderIconTexturePath);
	ResistIconTexture = CodexPoliceSurrenderChoice::LoadOptionalTexture(CodexPoliceSurrenderChoice::ResistIconTexturePath);
	TimerRingTexture = CodexPoliceSurrenderChoice::LoadOptionalTexture(CodexPoliceSurrenderChoice::TimerRingTexturePath);
}

TSharedRef<SWidget> UCodexPoliceSurrenderChoiceWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexPoliceSurrenderChoiceWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Hidden);
	SetRenderOpacity(0.0f);
	LastTickRealSeconds = FPlatformTime::Seconds();
	UpdateVisualState(0.0f);
}

void UCodexPoliceSurrenderChoiceWidget::StartPrompt(const float DurationRealSeconds)
{
	PromptDurationRealSeconds = FMath::Max(0.25f, DurationRealSeconds);
	PromptStartRealSeconds = FPlatformTime::Seconds();
	LastTickRealSeconds = PromptStartRealSeconds;
	LastAnalogSelectionRealSeconds = -1000000.0;
	bPromptActive = true;
	SetRenderOpacity(1.0f);
	SetVisibility(ESlateVisibility::Visible);
	ApplyPromptInputMode();
	SetSelectedChoice(ECodexPoliceSurrenderChoice::Surrender, false);
	LastDisplayedCountdown = FMath::CeilToInt(PromptDurationRealSeconds);
	UpdateCountdownText();
	UpdateVisualState(0.0f);
	SetFocus();
	SetKeyboardFocus();
}

void UCodexPoliceSurrenderChoiceWidget::StopPrompt()
{
	bPromptActive = false;
	SetRenderOpacity(0.0f);
	SetVisibility(ESlateVisibility::Hidden);
	RestorePromptInputMode();
}

void UCodexPoliceSurrenderChoiceWidget::SetSelectedChoice(const ECodexPoliceSurrenderChoice NewChoice, const bool bPlayPop)
{
	if (SelectedChoice == NewChoice)
	{
		return;
	}

	SelectedChoice = NewChoice;
	if (bPlayPop)
	{
		if (SelectedChoice == ECodexPoliceSurrenderChoice::Surrender)
		{
			LeftPopAlpha = 1.0f;
		}
		else
		{
			RightPopAlpha = 1.0f;
		}
	}
	UpdateVisualState(0.0f);
}

void UCodexPoliceSurrenderChoiceWidget::ConfirmSelectedChoice()
{
	if (!bPromptActive)
	{
		return;
	}

	const ECodexPoliceSurrenderChoice ResolvedChoice = SelectedChoice;
	bPromptActive = false;
	OnChoiceResolved.Broadcast(ResolvedChoice, false);
	StopPrompt();
}

void UCodexPoliceSurrenderChoiceWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const double CurrentRealSeconds = FPlatformTime::Seconds();
	const float RealDeltaSeconds = FMath::Max(0.0, CurrentRealSeconds - LastTickRealSeconds);
	LastTickRealSeconds = CurrentRealSeconds;

	if (bPromptActive)
	{
		ApplyPromptInputMode();
		SetKeyboardFocus();

		const float RemainingSeconds = GetRemainingRealSeconds();
		if (RemainingSeconds <= 0.0f)
		{
			bPromptActive = false;
			OnChoiceResolved.Broadcast(ECodexPoliceSurrenderChoice::Resist, true);
			StopPrompt();
			return;
		}

		const int32 DisplayedCountdown = FMath::Clamp(FMath::CeilToInt(RemainingSeconds), 1, 99);
		if (DisplayedCountdown != LastDisplayedCountdown)
		{
			LastDisplayedCountdown = DisplayedCountdown;
			UpdateCountdownText();
			LeftPopAlpha = FMath::Max(LeftPopAlpha, SelectedChoice == ECodexPoliceSurrenderChoice::Surrender ? 0.35f : 0.0f);
			RightPopAlpha = FMath::Max(RightPopAlpha, SelectedChoice == ECodexPoliceSurrenderChoice::Resist ? 0.35f : 0.0f);
		}
	}

	UpdateVisualState(RealDeltaSeconds);
}

FReply UCodexPoliceSurrenderChoiceWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!bPromptActive)
	{
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::A)
	{
		SetSelectedChoice(ECodexPoliceSurrenderChoice::Surrender);
		return FReply::Handled();
	}

	if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::D)
	{
		SetSelectedChoice(ECodexPoliceSurrenderChoice::Resist);
		return FReply::Handled();
	}

	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		ConfirmSelectedChoice();
		return FReply::Handled();
	}

	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		SetSelectedChoice(ECodexPoliceSurrenderChoice::Resist);
		ConfirmSelectedChoice();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UCodexPoliceSurrenderChoiceWidget::NativeOnAnalogValueChanged(
	const FGeometry& InGeometry,
	const FAnalogInputEvent& InAnalogInputEvent)
{
	if (!bPromptActive)
	{
		return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogInputEvent);
	}

	const FKey Key = InAnalogInputEvent.GetKey();
	if (Key != EKeys::Gamepad_LeftX && Key != EKeys::Gamepad_RightX)
	{
		return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogInputEvent);
	}

	const float AnalogValue = InAnalogInputEvent.GetAnalogValue();
	if (FMath::Abs(AnalogValue) < AnalogSelectionThreshold)
	{
		return FReply::Handled();
	}

	const double CurrentRealSeconds = FPlatformTime::Seconds();
	if (CurrentRealSeconds - LastAnalogSelectionRealSeconds < AnalogSelectionRepeatRealSeconds)
	{
		return FReply::Handled();
	}

	LastAnalogSelectionRealSeconds = CurrentRealSeconds;
	SetSelectedChoice(AnalogValue < 0.0f
		? ECodexPoliceSurrenderChoice::Surrender
		: ECodexPoliceSurrenderChoice::Resist);
	return FReply::Handled();
}

FReply UCodexPoliceSurrenderChoiceWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bPromptActive)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	ECodexPoliceSurrenderChoice PointerChoice = SelectedChoice;
	if (ResolvePointerChoice(InGeometry, InMouseEvent, PointerChoice))
	{
		SetSelectedChoice(PointerChoice);
		ConfirmSelectedChoice();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UCodexPoliceSurrenderChoiceWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bPromptActive)
	{
		return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
	}

	ECodexPoliceSurrenderChoice PointerChoice = SelectedChoice;
	if (ResolvePointerChoice(InGeometry, InMouseEvent, PointerChoice))
	{
		SetSelectedChoice(PointerChoice);
		return FReply::Handled();
	}

	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UCodexPoliceSurrenderChoiceWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PoliceSurrenderRoot"));
	WidgetTree->RootWidget = RootCanvas;

	PanelImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderPanel"));
	ApplyTextureBrush(PanelImage, PanelTexture, PanelSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(PanelImage), PanelPosition, PanelSize, 0);

	LeftGlowImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderLeftGlow"));
	ApplyTextureBrush(LeftGlowImage, ChoiceGlowTexture, ChoiceGlowSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(LeftGlowImage), SurrenderGlowPosition, ChoiceGlowSize, 1);

	RightGlowImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderRightGlow"));
	ApplyTextureBrush(RightGlowImage, ChoiceGlowTexture, ChoiceGlowSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(RightGlowImage), ResistGlowPosition, ChoiceGlowSize, 1);

	SurrenderIconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderCuffedHands"));
	ApplyTextureBrush(SurrenderIconImage, SurrenderIconTexture, IconSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(SurrenderIconImage), SurrenderIconPosition, IconSize, 2);

	ResistIconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderResist"));
	ApplyTextureBrush(ResistIconImage, ResistIconTexture, IconSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(ResistIconImage), ResistIconPosition, IconSize, 2);

	TimerRingImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PoliceSurrenderTimerRing"));
	ApplyTextureBrush(TimerRingImage, TimerRingTexture, TimerSize);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(TimerRingImage), TimerPosition, TimerSize, 3);

	CountdownText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PoliceSurrenderCountdown"));
	CountdownText->SetJustification(ETextJustify::Center);
	CountdownText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.98f, 1.0f, 0.94f)));
	FSlateFontInfo FontInfo = CountdownText->GetFont();
	FontInfo.Size = 42;
	CountdownText->SetFont(FontInfo);
	CodexPoliceSurrenderChoice::ConfigureCenteredCanvasSlot(RootCanvas->AddChildToCanvas(CountdownText), CountdownPosition, FVector2D(86.0f, 64.0f), 4);

	UpdateCountdownText();
	UpdateVisualState(0.0f);
}

void UCodexPoliceSurrenderChoiceWidget::ApplyTextureBrush(UImage* Image, UTexture2D* Texture, const FVector2D& ImageSize) const
{
	if (!Image)
	{
		return;
	}

	FSlateBrush Brush;
	Brush.ImageSize = ImageSize;
	Brush.DrawAs = ESlateBrushDrawType::Image;
	Brush.SetResourceObject(Texture);
	Image->SetBrush(Brush);
	Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	Image->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
}

void UCodexPoliceSurrenderChoiceWidget::ApplyPromptInputMode()
{
	APlayerController* const PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		return;
	}

	if (!bPromptInputModeApplied)
	{
		bPreviousShowMouseCursor = PlayerController->bShowMouseCursor;
		bPreviousEnableClickEvents = PlayerController->bEnableClickEvents;
		bPreviousEnableMouseOverEvents = PlayerController->bEnableMouseOverEvents;
		PromptInputOwner = PlayerController;
		bPromptInputModeApplied = true;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->bEnableClickEvents = true;
	PlayerController->bEnableMouseOverEvents = true;
}

void UCodexPoliceSurrenderChoiceWidget::RestorePromptInputMode()
{
	if (!bPromptInputModeApplied)
	{
		return;
	}

	if (APlayerController* const PlayerController = PromptInputOwner.Get())
	{
		FInputModeGameOnly InputMode;
		InputMode.SetConsumeCaptureMouseDown(false);
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = bPreviousShowMouseCursor;
		PlayerController->bEnableClickEvents = bPreviousEnableClickEvents;
		PlayerController->bEnableMouseOverEvents = bPreviousEnableMouseOverEvents;
	}

	PromptInputOwner.Reset();
	bPromptInputModeApplied = false;
}

void UCodexPoliceSurrenderChoiceWidget::UpdateVisualState(const float RealDeltaSeconds)
{
	const float SafeDeltaSeconds = FMath::Max(0.0f, RealDeltaSeconds);
	const float TargetLeftAlpha = SelectedChoice == ECodexPoliceSurrenderChoice::Surrender ? 1.0f : 0.0f;
	const float TargetRightAlpha = SelectedChoice == ECodexPoliceSurrenderChoice::Resist ? 1.0f : 0.0f;
	LeftSelectionAlpha = SafeDeltaSeconds > 0.0f ? FMath::FInterpTo(LeftSelectionAlpha, TargetLeftAlpha, SafeDeltaSeconds, SelectionInterpSpeed) : TargetLeftAlpha;
	RightSelectionAlpha = SafeDeltaSeconds > 0.0f ? FMath::FInterpTo(RightSelectionAlpha, TargetRightAlpha, SafeDeltaSeconds, SelectionInterpSpeed) : TargetRightAlpha;
	LeftPopAlpha = FMath::Max(0.0f, LeftPopAlpha - SafeDeltaSeconds * PopDecaySpeed);
	RightPopAlpha = FMath::Max(0.0f, RightPopAlpha - SafeDeltaSeconds * PopDecaySpeed);

	const float LeftGlowAlpha = FMath::Lerp(IdleGlowAlpha, SelectedGlowAlpha, LeftSelectionAlpha);
	const float RightGlowAlpha = FMath::Lerp(IdleGlowAlpha, SelectedGlowAlpha, RightSelectionAlpha);
	const float LeftIconAlpha = FMath::Lerp(IdleIconAlpha, SelectedIconAlpha, LeftSelectionAlpha);
	const float RightIconAlpha = FMath::Lerp(IdleIconAlpha, SelectedIconAlpha, RightSelectionAlpha);
	const float LeftScale = FMath::Lerp(1.0f, SelectedIconScale, LeftSelectionAlpha) + LeftPopAlpha * 0.08f;
	const float RightScale = FMath::Lerp(1.0f, SelectedIconScale, RightSelectionAlpha) + RightPopAlpha * 0.08f;

	if (LeftGlowImage)
	{
		FLinearColor GlowColor = SurrenderGlowColor;
		GlowColor.A = LeftGlowAlpha;
		LeftGlowImage->SetColorAndOpacity(GlowColor);
		FWidgetTransform Transform;
		Transform.Scale = FVector2D(1.0f + LeftPopAlpha * 0.08f);
		LeftGlowImage->SetRenderTransform(Transform);
	}

	if (RightGlowImage)
	{
		FLinearColor GlowColor = ResistGlowColor;
		GlowColor.A = RightGlowAlpha;
		RightGlowImage->SetColorAndOpacity(GlowColor);
		FWidgetTransform Transform;
		Transform.Scale = FVector2D(1.0f + RightPopAlpha * 0.08f);
		RightGlowImage->SetRenderTransform(Transform);
	}

	if (SurrenderIconImage)
	{
		SurrenderIconImage->SetColorAndOpacity(FLinearColor(0.86f, 0.96f, 1.0f, LeftIconAlpha));
		FWidgetTransform Transform;
		Transform.Scale = FVector2D(LeftScale);
		SurrenderIconImage->SetRenderTransform(Transform);
	}

	if (ResistIconImage)
	{
		ResistIconImage->SetColorAndOpacity(FLinearColor(1.0f, 0.64f, 0.52f, RightIconAlpha));
		FWidgetTransform Transform;
		Transform.Scale = FVector2D(RightScale);
		ResistIconImage->SetRenderTransform(Transform);
	}

	if (TimerRingImage)
	{
		const float RemainingAlpha = bPromptActive
			? FMath::Clamp(GetRemainingRealSeconds() / FMath::Max(0.01f, PromptDurationRealSeconds), 0.0f, 1.0f)
			: 1.0f;
		TimerRingImage->SetColorAndOpacity(FLinearColor(0.88f, 0.94f, 1.0f, FMath::Lerp(0.42f, 0.95f, RemainingAlpha)));
	}
}

void UCodexPoliceSurrenderChoiceWidget::UpdateCountdownText()
{
	if (CountdownText)
	{
		CountdownText->SetText(FText::AsNumber(LastDisplayedCountdown));
	}
}

float UCodexPoliceSurrenderChoiceWidget::GetRemainingRealSeconds() const
{
	if (!bPromptActive)
	{
		return PromptDurationRealSeconds;
	}

	const double ElapsedRealSeconds = FPlatformTime::Seconds() - PromptStartRealSeconds;
	return FMath::Max(0.0f, PromptDurationRealSeconds - static_cast<float>(ElapsedRealSeconds));
}

bool UCodexPoliceSurrenderChoiceWidget::ResolvePointerChoice(
	const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent,
	ECodexPoliceSurrenderChoice& OutChoice) const
{
	const FVector2D LocalPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D Center = InGeometry.GetLocalSize() * 0.5f;
	const FVector2D Delta = LocalPosition - Center;

	const auto IsInsideBox = [](const FVector2D& TestPosition, const FVector2D& BoxCenter, const FVector2D& BoxSize)
	{
		const FVector2D HalfSize = BoxSize * 0.5f;
		return FMath::Abs(TestPosition.X - BoxCenter.X) <= HalfSize.X
			&& FMath::Abs(TestPosition.Y - BoxCenter.Y) <= HalfSize.Y;
	};

	const FVector2D PaddedIconSize = IconSize + FVector2D(ChoiceHitPadding * 2.0f);
	const FVector2D PaddedGlowSize = ChoiceGlowSize + FVector2D(ChoiceHitPadding * 2.0f);
	const bool bInsideSurrender = IsInsideBox(Delta, SurrenderIconPosition, PaddedIconSize)
		|| IsInsideBox(Delta, SurrenderGlowPosition, PaddedGlowSize);
	const bool bInsideResist = IsInsideBox(Delta, ResistIconPosition, PaddedIconSize)
		|| IsInsideBox(Delta, ResistGlowPosition, PaddedGlowSize);

	if (bInsideSurrender || bInsideResist)
	{
		if (bInsideSurrender && bInsideResist)
		{
			const float SurrenderDistance = FVector2D::DistSquared(Delta, SurrenderIconPosition);
			const float ResistDistance = FVector2D::DistSquared(Delta, ResistIconPosition);
			OutChoice = SurrenderDistance <= ResistDistance
				? ECodexPoliceSurrenderChoice::Surrender
				: ECodexPoliceSurrenderChoice::Resist;
			return true;
		}

		OutChoice = bInsideSurrender
			? ECodexPoliceSurrenderChoice::Surrender
			: ECodexPoliceSurrenderChoice::Resist;
		return true;
	}

	if (!IsInsideBox(Delta, PanelPosition, PanelSize))
	{
		return false;
	}

	OutChoice = Delta.X < PanelPosition.X ? ECodexPoliceSurrenderChoice::Surrender : ECodexPoliceSurrenderChoice::Resist;
	return true;
}
