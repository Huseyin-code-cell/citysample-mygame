#include "MyGame/Codex/UI/CodexDroneThreatIndicatorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateBrush.h"
#include "UObject/ConstructorHelpers.h"

namespace CodexDroneThreatIndicator
{
	static const TCHAR* DirectionPipTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_DirectionPip_512.T_DroneHUD_DirectionPip_512");
	static const TCHAR* DroneIconTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_DroneIcon_512.T_DroneHUD_DroneIcon_512");
	static const TCHAR* PulseAuraTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_PulseAura_512.T_DroneHUD_PulseAura_512");
	static const TCHAR* RingFillMaskTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_RingFillMask_512.T_DroneHUD_RingFillMask_512");
	static const TCHAR* RingTrackTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_RingTrack_512.T_DroneHUD_RingTrack_512");
	static const TCHAR* StateCalmTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_State_Calm_512.T_DroneHUD_State_Calm_512");
	static const TCHAR* StateChargeTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_State_Charge60_512.T_DroneHUD_State_Charge60_512");
	static const TCHAR* StateFireWarningTexturePath = TEXT("/Game/GAME/Codex/UI/Drone/Textures/T_DroneHUD_State_FireWarning_512.T_DroneHUD_State_FireWarning_512");
}

UCodexDroneThreatIndicatorWidget::UCodexDroneThreatIndicatorWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> DirectionPipTextureFinder(CodexDroneThreatIndicator::DirectionPipTexturePath);
	if (DirectionPipTextureFinder.Succeeded())
	{
		DirectionPipTexture = DirectionPipTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> DroneIconTextureFinder(CodexDroneThreatIndicator::DroneIconTexturePath);
	if (DroneIconTextureFinder.Succeeded())
	{
		DroneIconTexture = DroneIconTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> PulseAuraTextureFinder(CodexDroneThreatIndicator::PulseAuraTexturePath);
	if (PulseAuraTextureFinder.Succeeded())
	{
		PulseAuraTexture = PulseAuraTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> RingFillMaskTextureFinder(CodexDroneThreatIndicator::RingFillMaskTexturePath);
	if (RingFillMaskTextureFinder.Succeeded())
	{
		RingFillMaskTexture = RingFillMaskTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> RingTrackTextureFinder(CodexDroneThreatIndicator::RingTrackTexturePath);
	if (RingTrackTextureFinder.Succeeded())
	{
		RingTrackTexture = RingTrackTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> StateCalmTextureFinder(CodexDroneThreatIndicator::StateCalmTexturePath);
	if (StateCalmTextureFinder.Succeeded())
	{
		StateCalmTexture = StateCalmTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> StateChargeTextureFinder(CodexDroneThreatIndicator::StateChargeTexturePath);
	if (StateChargeTextureFinder.Succeeded())
	{
		StateChargeTexture = StateChargeTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> StateFireWarningTextureFinder(CodexDroneThreatIndicator::StateFireWarningTexturePath);
	if (StateFireWarningTextureFinder.Succeeded())
	{
		StateFireWarningTexture = StateFireWarningTextureFinder.Object;
	}
}

void UCodexDroneThreatIndicatorWidget::SetObservedDrone(AActor* InDrone)
{
	ManualObservedDrone = InDrone;
	CachedObservedDrone = InDrone;
}

AActor* UCodexDroneThreatIndicatorWidget::GetObservedDrone() const
{
	return CachedObservedDrone.Get();
}

TSharedRef<SWidget> UCodexDroneThreatIndicatorWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexDroneThreatIndicatorWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(0.0f);
}

void UCodexDroneThreatIndicatorWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float SafeDeltaTime = FMath::Max(0.0f, InDeltaTime);
	RunningTimeSeconds += SafeDeltaTime;

	AActor* DroneActor = ResolveObservedDrone();
	const bool bHasActiveDrone = IsValid(DroneActor);
	CachedObservedDrone = bHasActiveDrone ? DroneActor : nullptr;

	const FVector2D LocalSize = ResolveLocalSize(MyGeometry);
	const bool bHasLocalSize = LocalSize.X > 1.0f && LocalSize.Y > 1.0f;
	const float TargetAlpha = bHasActiveDrone && bHasLocalSize ? 1.0f : 0.0f;
	DisplayedAlpha = SafeDeltaTime > 0.0f
		? FMath::FInterpTo(DisplayedAlpha, TargetAlpha, SafeDeltaTime, VisibilityInterpSpeed)
		: TargetAlpha;

	if (DisplayedAlpha <= 0.01f && TargetAlpha <= 0.0f)
	{
		DisplayedAlpha = 0.0f;
		DisplayedChargeAlpha = 0.0f;
		SetRenderOpacity(0.0f);
		SetVisibility(ESlateVisibility::HitTestInvisible);
		return;
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetRenderOpacity(DisplayedAlpha);

	if (!bHasActiveDrone || !bHasLocalSize)
	{
		InvalidateLayoutAndVolatility();
		return;
	}

	FVector2D TargetAnchorPosition = ResolveAnchorPosition(LocalSize);
	FVector2D TargetDirection = DisplayedDirection;
	if (!ResolveDroneDirection(*DroneActor, TargetAnchorPosition, TargetDirection))
	{
		TargetDirection = DisplayedDirection;
	}
	if (TargetDirection.IsNearlyZero())
	{
		TargetDirection = FVector2D(0.0f, -1.0f);
	}
	TargetDirection.Normalize();

	const float EffectiveRadius = FMath::Min(
		FMath::Max(16.0f, IndicatorRadius),
		FMath::Min(LocalSize.X, LocalSize.Y) * FMath::Clamp(MaxViewportRadiusRatio, 0.05f, 0.95f));
	const FVector2D TargetIndicatorPosition = TargetAnchorPosition + TargetDirection * EffectiveRadius;

	if (!bHasResolvedLayout)
	{
		DisplayedAnchorPosition = TargetAnchorPosition;
		DisplayedDirection = TargetDirection;
		DisplayedIndicatorPosition = TargetIndicatorPosition;
		bHasResolvedLayout = true;
	}
	else if (SafeDeltaTime > 0.0f)
	{
		DisplayedAnchorPosition = FMath::Vector2DInterpTo(DisplayedAnchorPosition, TargetAnchorPosition, SafeDeltaTime, PositionInterpSpeed);
		DisplayedIndicatorPosition = FMath::Vector2DInterpTo(DisplayedIndicatorPosition, TargetIndicatorPosition, SafeDeltaTime, PositionInterpSpeed);
		DisplayedDirection = FMath::Vector2DInterpTo(DisplayedDirection, TargetDirection, SafeDeltaTime, DirectionInterpSpeed);
		if (!DisplayedDirection.IsNearlyZero())
		{
			DisplayedDirection.Normalize();
		}
	}
	else
	{
		DisplayedAnchorPosition = TargetAnchorPosition;
		DisplayedDirection = TargetDirection;
		DisplayedIndicatorPosition = TargetIndicatorPosition;
	}

	const float TargetChargeAlpha = 0.0f;
	DisplayedChargeAlpha = SafeDeltaTime > 0.0f
		? FMath::FInterpTo(DisplayedChargeAlpha, TargetChargeAlpha, SafeDeltaTime, ChargeInterpSpeed)
		: TargetChargeAlpha;

	BP_OnDroneThreatIndicatorUpdated(
		DroneActor,
		DisplayedChargeAlpha,
		DisplayedAnchorPosition,
		DisplayedIndicatorPosition);
	InvalidateLayoutAndVolatility();
}

void UCodexDroneThreatIndicatorWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CodexDroneThreatRoot"));
	WidgetTree->RootWidget = RootCanvas;
}

int32 UCodexDroneThreatIndicatorWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	const bool bParentEnabled) const
{
	int32 MaxLayerId = Super::NativePaint(
		Args,
		AllottedGeometry,
		MyCullingRect,
		OutDrawElements,
		LayerId,
		InWidgetStyle,
		bParentEnabled);

	if (DisplayedAlpha <= 0.01f || !bHasResolvedLayout)
	{
		return MaxLayerId;
	}

	const float ChargeAlpha = FMath::Clamp(DisplayedChargeAlpha, 0.0f, 1.0f);
	const FLinearColor StateColor = ResolveStateColor(ChargeAlpha);
	const float PulseWave = 0.5f + 0.5f * FMath::Sin(RunningTimeSeconds * PulseSpeed * UE_TWO_PI);
	const float WarningPulse = ChargeAlpha >= FireWarningChargeThreshold ? PulseWave : 0.0f;
	const float ChargePulse = FMath::Max(ChargeAlpha, WarningPulse);

	FLinearColor DrawTetherColor = TetherColor;
	DrawTetherColor.A *= DisplayedAlpha * (0.45f + ChargeAlpha * 0.55f);
	DrawLine(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		DisplayedAnchorPosition,
		DisplayedIndicatorPosition,
		DrawTetherColor,
		1.4f + ChargeAlpha * 1.2f);

	const FVector2D PulseSize(PulseTextureSize * (0.92f + ChargePulse * 0.18f + PulseWave * 0.06f));
	FLinearColor PulseColor = StateColor;
	PulseColor.A *= DisplayedAlpha * (0.15f + ChargeAlpha * 0.38f + WarningPulse * 0.22f);
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		PulseAuraTexture.Get(),
		DisplayedIndicatorPosition,
		PulseSize,
		PulseColor);

	FLinearColor StateTextureColor = FLinearColor::White;
	StateTextureColor.A = DisplayedAlpha * (0.42f + ChargeAlpha * 0.18f);
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		ResolveStateTexture(ChargeAlpha),
		DisplayedIndicatorPosition,
		FVector2D(StateTextureSize),
		StateTextureColor);

	FLinearColor TrackColor = FLinearColor(0.78f, 0.94f, 1.0f, DisplayedAlpha * 0.58f);
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		RingTrackTexture.Get(),
		DisplayedIndicatorPosition,
		FVector2D(RingTextureSize),
		TrackColor);

	FLinearColor FillColor = StateColor;
	FillColor.A *= DisplayedAlpha * FMath::Clamp(ChargeAlpha * 0.80f + WarningPulse * 0.20f, 0.0f, 1.0f);
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		RingFillMaskTexture.Get(),
		DisplayedIndicatorPosition,
		FVector2D(RingTextureSize * (1.0f + ChargeAlpha * 0.04f)),
		FillColor);

	FLinearColor ArcColor = StateColor;
	ArcColor.A = DisplayedAlpha * (0.58f + WarningPulse * 0.32f);
	DrawChargeArc(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		DisplayedIndicatorPosition,
		RingTextureSize * 0.48f,
		ChargeAlpha,
		ArcColor,
		2.4f + ChargeAlpha * 2.2f);

	FLinearColor IconColor = FLinearColor(0.93f, 0.99f, 1.0f, DisplayedAlpha * (0.78f + ChargeAlpha * 0.22f));
	if (ChargeAlpha >= FireWarningChargeThreshold)
	{
		IconColor = FLinearColor::LerpUsingHSV(IconColor, FireWarningColor, 0.45f + WarningPulse * 0.35f);
		IconColor.A = DisplayedAlpha;
	}
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		DroneIconTexture.Get(),
		DisplayedIndicatorPosition,
		FVector2D(IconTextureSize * (1.0f + WarningPulse * 0.08f)),
		IconColor);

	const FVector2D PipPosition = DisplayedIndicatorPosition + DisplayedDirection * DirectionPipOffset;
	FLinearColor PipColor = StateColor;
	PipColor.A *= DisplayedAlpha * (0.86f + WarningPulse * 0.14f);
	DrawTexture(
		AllottedGeometry,
		OutDrawElements,
		++MaxLayerId,
		DirectionPipTexture.Get(),
		PipPosition,
		FVector2D(DirectionPipTextureSize * (1.0f + WarningPulse * 0.12f)),
		PipColor,
		GetIndicatorAngleDegrees());

	return MaxLayerId;
}

AActor* UCodexDroneThreatIndicatorWidget::ResolveObservedDrone() const
{
	if (ManualObservedDrone.IsValid())
	{
		return ManualObservedDrone.Get();
	}

	return nullptr;
}

FVector2D UCodexDroneThreatIndicatorWidget::ResolveLocalSize(const FGeometry& MyGeometry) const
{
	FVector2D LocalSize = MyGeometry.GetLocalSize();
	if (LocalSize.X > 1.0f && LocalSize.Y > 1.0f)
	{
		return LocalSize;
	}

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(PlayerController);
		const float ViewportScale = FMath::Max(KINDA_SMALL_NUMBER, UWidgetLayoutLibrary::GetViewportScale(PlayerController));
		if (ViewportSize.X > 0.0f && ViewportSize.Y > 0.0f)
		{
			return ViewportSize / ViewportScale;
		}
	}

	return FVector2D::ZeroVector;
}

FVector2D UCodexDroneThreatIndicatorWidget::ResolveAnchorPosition(const FVector2D& LocalSize) const
{
	FVector2D AnchorPosition = LocalSize * 0.5f;
	APlayerController* PlayerController = GetOwningPlayer();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (PlayerController && Pawn)
	{
		FVector2D ProjectedPosition = FVector2D::ZeroVector;
		if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
			PlayerController,
			Pawn->GetActorLocation() + PawnAnchorWorldOffset,
			ProjectedPosition,
			true))
		{
			AnchorPosition = ProjectedPosition;
		}
	}

	const float ClampPadding = FMath::Max(0.0f, AnchorScreenClampPadding);
	if (LocalSize.X > ClampPadding * 2.0f)
	{
		AnchorPosition.X = FMath::Clamp(AnchorPosition.X, ClampPadding, LocalSize.X - ClampPadding);
	}
	if (LocalSize.Y > ClampPadding * 2.0f)
	{
		AnchorPosition.Y = FMath::Clamp(AnchorPosition.Y, ClampPadding, LocalSize.Y - ClampPadding);
	}

	return AnchorPosition;
}

bool UCodexDroneThreatIndicatorWidget::ResolveDroneDirection(
	AActor& DroneActor,
	const FVector2D& AnchorPosition,
	FVector2D& OutDirection) const
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		return false;
	}

	FVector2D DroneWidgetPosition = FVector2D::ZeroVector;
	if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		PlayerController,
		DroneActor.GetActorLocation() + DroneAnchorWorldOffset,
		DroneWidgetPosition,
		true))
	{
		FVector2D ScreenDelta = DroneWidgetPosition - AnchorPosition;
		if (!ScreenDelta.IsNearlyZero())
		{
			OutDirection = ScreenDelta.GetSafeNormal();
			return true;
		}
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const APawn* Pawn = PlayerController->GetPawn();
	const FVector OriginLocation = Pawn ? Pawn->GetActorLocation() : ViewLocation;
	FVector DirectionToDrone = DroneActor.GetActorLocation() - OriginLocation;
	DirectionToDrone.Z = 0.0f;
	if (DirectionToDrone.IsNearlyZero())
	{
		return false;
	}
	DirectionToDrone.Normalize();

	const FRotator PlanarViewRotation(0.0f, ViewRotation.Yaw, 0.0f);
	const FVector ViewForward = FRotationMatrix(PlanarViewRotation).GetUnitAxis(EAxis::X);
	const FVector ViewRight = FRotationMatrix(PlanarViewRotation).GetUnitAxis(EAxis::Y);
	OutDirection = FVector2D(
		FVector::DotProduct(DirectionToDrone, ViewRight),
		-FVector::DotProduct(DirectionToDrone, ViewForward));
	return !OutDirection.IsNearlyZero();
}

float UCodexDroneThreatIndicatorWidget::GetIndicatorAngleDegrees() const
{
	if (DisplayedDirection.IsNearlyZero())
	{
		return 0.0f;
	}

	return FMath::RadiansToDegrees(FMath::Atan2(DisplayedDirection.X, -DisplayedDirection.Y));
}

FLinearColor UCodexDroneThreatIndicatorWidget::ResolveStateColor(const float ChargeAlpha) const
{
	const float ClampedChargeAlpha = FMath::Clamp(ChargeAlpha, 0.0f, 1.0f);
	if (ClampedChargeAlpha >= FireWarningChargeThreshold)
	{
		const float FireAlpha = FMath::Clamp(
			(ClampedChargeAlpha - FireWarningChargeThreshold) / FMath::Max(0.01f, 1.0f - FireWarningChargeThreshold),
			0.0f,
			1.0f);
		return FLinearColor::LerpUsingHSV(ChargeColor, FireWarningColor, FireAlpha);
	}

	return FLinearColor::LerpUsingHSV(CalmColor, ChargeColor, ClampedChargeAlpha / FMath::Max(0.01f, FireWarningChargeThreshold));
}

UTexture2D* UCodexDroneThreatIndicatorWidget::ResolveStateTexture(const float ChargeAlpha) const
{
	if (ChargeAlpha >= FireWarningChargeThreshold && StateFireWarningTexture)
	{
		return StateFireWarningTexture.Get();
	}

	if (ChargeAlpha > 0.08f && StateChargeTexture)
	{
		return StateChargeTexture.Get();
	}

	return StateCalmTexture.Get();
}

void UCodexDroneThreatIndicatorWidget::DrawTexture(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	UTexture2D* Texture,
	const FVector2D& Center,
	const FVector2D& Size,
	const FLinearColor& Tint,
	const float RotationDegrees) const
{
	if (!Texture || Size.X <= 0.0f || Size.Y <= 0.0f || Tint.A <= 0.0f)
	{
		return;
	}

	FSlateBrush TextureBrush;
	TextureBrush.SetResourceObject(Texture);
	TextureBrush.ImageSize = Size;
	TextureBrush.DrawAs = ESlateBrushDrawType::Image;

	const FVector2D Position = Center - Size * 0.5f;
	FSlateDrawElement::MakeRotatedBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)),
		&TextureBrush,
		ESlateDrawEffect::None,
		FMath::DegreesToRadians(RotationDegrees),
		FVector2f(static_cast<float>(Size.X * 0.5f), static_cast<float>(Size.Y * 0.5f)),
		FSlateDrawElement::RelativeToElement,
		Tint);
}

void UCodexDroneThreatIndicatorWidget::DrawLine(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Start,
	const FVector2D& End,
	const FLinearColor& Color,
	const float Thickness) const
{
	if (Color.A <= 0.0f || Thickness <= 0.0f)
	{
		return;
	}

	TArray<FVector2f> Points;
	Points.Reserve(2);
	Points.Add(FVector2f(static_cast<float>(Start.X), static_cast<float>(Start.Y)));
	Points.Add(FVector2f(static_cast<float>(End.X), static_cast<float>(End.Y)));

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		Points,
		ESlateDrawEffect::None,
		Color,
		true,
		Thickness);
}

void UCodexDroneThreatIndicatorWidget::DrawChargeArc(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float Radius,
	const float ChargeAlpha,
	const FLinearColor& Color,
	const float Thickness) const
{
	const float ClampedChargeAlpha = FMath::Clamp(ChargeAlpha, 0.0f, 1.0f);
	if (ClampedChargeAlpha <= KINDA_SMALL_NUMBER || Color.A <= 0.0f || Radius <= 1.0f || Thickness <= 0.0f)
	{
		return;
	}

	constexpr float ArcStartDegrees = -136.0f;
	constexpr float ArcRangeDegrees = 272.0f;
	const int32 SegmentCount = FMath::Clamp(FMath::CeilToInt(28.0f * ClampedChargeAlpha), 4, 28);
	TArray<FVector2f> Points;
	Points.Reserve(SegmentCount + 1);

	for (int32 SegmentIndex = 0; SegmentIndex <= SegmentCount; ++SegmentIndex)
	{
		const float SegmentAlpha = static_cast<float>(SegmentIndex) / static_cast<float>(SegmentCount);
		const float AngleRadians = FMath::DegreesToRadians(ArcStartDegrees + ArcRangeDegrees * ClampedChargeAlpha * SegmentAlpha);
		const FVector2D Point(
			Center.X + FMath::Sin(AngleRadians) * Radius,
			Center.Y - FMath::Cos(AngleRadians) * Radius);
		Points.Add(FVector2f(static_cast<float>(Point.X), static_cast<float>(Point.Y)));
	}

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		Points,
		ESlateDrawEffect::None,
		Color,
		true,
		Thickness);
}
