#include "MyGame/Codex/UI/CodexMinimapHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraTypes.h"
#include "Components/BoxComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/CitySampleWorldInfo.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MyGame/Codex/UI/CodexMinimapMapDataAsset.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "SceneView.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/SWidget.h"

UCodexMinimapHUDWidget::UCodexMinimapHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CompassFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);

	static ConstructorHelpers::FObjectFinder<UTexture2D> CompassRingTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_StatusHUD_CompassRing.T_Codex_StatusHUD_CompassRing"));
	if (CompassRingTextureFinder.Succeeded())
	{
		CompassRingTexture = CompassRingTextureFinder.Object;
		CompassRingTextureSizeOffset = 0.0f;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> PlayerArrowTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_Minimap_PlayerArrow.T_Codex_Minimap_PlayerArrow"));
	if (PlayerArrowTextureFinder.Succeeded())
	{
		PlayerArrowTexture = PlayerArrowTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> IntegratedBackplateTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_StatusHUD_Backplate.T_Codex_StatusHUD_Backplate"));
	if (IntegratedBackplateTextureFinder.Succeeded())
	{
		IntegratedHudBackplateTexture = IntegratedBackplateTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> EmptySegmentTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_StatusHUD_HealthEmptySegment.T_Codex_StatusHUD_HealthEmptySegment"));
	if (EmptySegmentTextureFinder.Succeeded())
	{
		IntegratedHudHealthEmptySegmentTexture = EmptySegmentTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> EmptyOverlayTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_StatusHUD_HealthEmptyOverlay.T_Codex_StatusHUD_HealthEmptyOverlay"));
	if (EmptyOverlayTextureFinder.Succeeded())
	{
		IntegratedHudHealthEmptyOverlayTexture = EmptyOverlayTextureFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UTexture2D> PulseOverlayTextureFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Textures/T_Codex_StatusHUD_HealthPulseOverlay.T_Codex_StatusHUD_HealthPulseOverlay"));
	if (PulseOverlayTextureFinder.Succeeded())
	{
		IntegratedHudHealthPulseOverlayTexture = PulseOverlayTextureFinder.Object;
	}
}

void UCodexMinimapHUDWidget::SetMinimapMapData(UCodexMinimapMapDataAsset* InMapData)
{
	MinimapMapData = InMapData;
}

bool UCodexMinimapHUDWidget::HasMinimapMapData() const
{
	return MinimapMapData != nullptr;
}

TSharedRef<SWidget> UCodexMinimapHUDWidget::RebuildWidget()
{
	BuildWidgetTree();
	return Super::RebuildWidget();
}

void UCodexMinimapHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::HitTestInvisible);
	BindToHealthSource(ResolveHealthSource());
	SnapHealthVisualsToTarget();
}

void UCodexMinimapHUDWidget::NativeDestruct()
{
	UnbindFromHealthSource();
	Super::NativeDestruct();
}

void UCodexMinimapHUDWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	BindToHealthSource(ResolveHealthSource());
	HealthRunningTime += InDeltaTime;
	UpdateHealthVisuals(InDeltaTime);
	UpdateHealthHudAlpha(InDeltaTime);

	const APlayerController* PlayerController = GetOwningPlayer();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	CachedPlayerWorldLocation = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
	CachedPawnYaw = Pawn ? Pawn->GetActorRotation().Yaw : 0.0f;

	const APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	CachedCameraYaw = CameraManager ? CameraManager->GetCameraRotation().Yaw : CachedPawnYaw;

	RefreshCitySampleWorldInfoProjection();
	RefreshMinimapSurfaceMaterial();
	WriteDebugLogIfNeeded(InDeltaTime);
}

int32 UCodexMinimapHUDWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	const bool bParentEnabled) const
{
	int32 MaxLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	const FIntegratedHudLayout HudLayout = CalculateIntegratedLayout(AllottedGeometry.GetLocalSize());
	const float HealthPercent = bHasValidHealthSample && TargetMaxHealth > 0.0f
		? FMath::Clamp(TargetHealth / TargetMaxHealth, 0.0f, 1.0f)
		: 1.0f;
	const bool bCritical = bHasValidHealthSample && HealthPercent <= CriticalHealthThreshold;
	const float CriticalPulse = bCritical
		? 0.5f + 0.5f * FMath::Sin(HealthRunningTime * CriticalPulseSpeed * UE_TWO_PI)
		: 0.0f;
	const float HealthHudAlpha = FMath::Clamp(CurrentHealthHudAlpha, 0.0f, 1.0f);

	const int32 MapLayer = MaxLayer + 1;
	if (bEnableDebugMinimapView)
	{
		DrawDebugMinimap(AllottedGeometry, OutDrawElements, MapLayer);
		return MapLayer + 8;
	}

	DrawMapDisc(AllottedGeometry, OutDrawElements, MapLayer, HudLayout.MinimapCenter, HudLayout.Scale);
	const int32 FrameLayer = MapLayer + 4;
	if (IntegratedHudBackplateTexture)
	{
		DrawIntegratedHudTextureFrame(AllottedGeometry, OutDrawElements, FrameLayer, HudLayout, HealthHudAlpha);
	}
	else
	{
		DrawIntegratedHealthPanel(AllottedGeometry, OutDrawElements, FrameLayer, HudLayout, bCritical, CriticalPulse, HealthHudAlpha);
	}

	const int32 CompassLayer = FrameLayer + 6;
	const int32 PlayerLayer = CompassLayer + 6;
	DrawCompass(AllottedGeometry, OutDrawElements, CompassLayer, HudLayout.MinimapCenter, HudLayout.Scale);
	DrawPlayerArrow(AllottedGeometry, OutDrawElements, PlayerLayer, HudLayout.MinimapCenter, HudLayout.Scale);
	DrawHealthDepletionOverlay(AllottedGeometry, OutDrawElements, PlayerLayer + 4, HudLayout, bCritical, CriticalPulse, HealthHudAlpha);
	MaxLayer = PlayerLayer + 12;

	return MaxLayer;
}

void UCodexMinimapHUDWidget::BuildWidgetTree()
{
	if (!WidgetTree)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CodexMinimapRoot"));
	WidgetTree->RootWidget = RootCanvas;
}

void UCodexMinimapHUDWidget::BindToHealthSource(AMyGASPCharacter* NewHealthSource)
{
	if (BoundHealthSource == NewHealthSource)
	{
		return;
	}

	UnbindFromHealthSource();
	BoundHealthSource = NewHealthSource;
	if (!BoundHealthSource)
	{
		bHasValidHealthSample = false;
		return;
	}

	BoundHealthSource->OnHealthChanged.AddUniqueDynamic(this, &ThisClass::HandleHealthChanged);
	ApplyHealthSample(BoundHealthSource->GetCurrentHealth(), BoundHealthSource->GetMaxHealth());
}

void UCodexMinimapHUDWidget::UnbindFromHealthSource()
{
	if (BoundHealthSource)
	{
		BoundHealthSource->OnHealthChanged.RemoveDynamic(this, &ThisClass::HandleHealthChanged);
		BoundHealthSource = nullptr;
	}
}

void UCodexMinimapHUDWidget::HandleHealthChanged(const float NewHealth, const float NewMaxHealth)
{
	ApplyHealthSample(NewHealth, NewMaxHealth);
}

void UCodexMinimapHUDWidget::ApplyHealthSample(const float NewHealth, const float NewMaxHealth)
{
	const float SanitizedMaxHealth = FMath::Max(1.0f, NewMaxHealth);
	const float SanitizedHealth = FMath::Clamp(NewHealth, 0.0f, SanitizedMaxHealth);

	if (!bHasValidHealthSample)
	{
		TargetMaxHealth = SanitizedMaxHealth;
		TargetHealth = SanitizedHealth;
		bHasValidHealthSample = true;
		SecondsSinceLastHealthDamage = 0.0f;
		CurrentHealthHudAlpha = FMath::Clamp(FullHealthHudAlpha, 0.0f, 1.0f);
		SnapHealthVisualsToTarget();
		return;
	}

	TargetMaxHealth = SanitizedMaxHealth;
	const float OldTargetHealth = TargetHealth;
	TargetHealth = SanitizedHealth;
	if (TargetHealth < OldTargetHealth)
	{
		DelayedHealth = FMath::Max(DelayedHealth, OldTargetHealth);
		DelayedHealthHoldRemaining = DelayedHealthHoldSeconds;
		SecondsSinceLastHealthDamage = 0.0f;
		CurrentHealthHudAlpha = FMath::Clamp(FullHealthHudAlpha, 0.0f, 1.0f);
	}
	else if (TargetHealth > OldTargetHealth)
	{
		DelayedHealth = DisplayedHealth;
		DelayedHealthHoldRemaining = 0.0f;
	}
}

void UCodexMinimapHUDWidget::UpdateHealthVisuals(const float DeltaTime)
{
	if (DeltaTime <= 0.0f || !bHasValidHealthSample)
	{
		return;
	}

	DisplayedHealth = FMath::FInterpTo(DisplayedHealth, TargetHealth, DeltaTime, HealthInterpSpeed);
	if (FMath::IsNearlyEqual(DisplayedHealth, TargetHealth, 0.01f))
	{
		DisplayedHealth = TargetHealth;
	}

	if (DelayedHealth > DisplayedHealth)
	{
		if (DelayedHealthHoldRemaining > 0.0f)
		{
			DelayedHealthHoldRemaining = FMath::Max(0.0f, DelayedHealthHoldRemaining - DeltaTime);
		}
		else
		{
			DelayedHealth = FMath::FInterpTo(DelayedHealth, DisplayedHealth, DeltaTime, DelayedHealthInterpSpeed);
		}
	}
	else
	{
		DelayedHealth = DisplayedHealth;
		DelayedHealthHoldRemaining = 0.0f;
	}

	NumericHealth = FMath::FInterpTo(NumericHealth, TargetHealth, DeltaTime, NumericHealthInterpSpeed);
	if (FMath::IsNearlyEqual(NumericHealth, TargetHealth, 0.01f))
	{
		NumericHealth = TargetHealth;
	}
}

void UCodexMinimapHUDWidget::UpdateHealthHudAlpha(const float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	SecondsSinceLastHealthDamage += DeltaTime;

	const bool bCanFadeForIdle = SecondsSinceLastHealthDamage >= HealthHudIdleDelaySeconds
		&& GetHealthPercentForHudFade() > HealthHudFadeHealthThreshold;
	const float ClampedFullAlpha = FMath::Clamp(FullHealthHudAlpha, 0.0f, 1.0f);
	const float ClampedIdleAlpha = FMath::Min(FMath::Clamp(IdleHealthHudAlpha, 0.0f, 1.0f), ClampedFullAlpha);
	const float TargetAlpha = bCanFadeForIdle ? ClampedIdleAlpha : ClampedFullAlpha;

	CurrentHealthHudAlpha = FMath::FInterpTo(
		CurrentHealthHudAlpha,
		TargetAlpha,
		DeltaTime,
		FMath::Max(0.01f, HealthHudFadeInterpSpeed));

	if (FMath::IsNearlyEqual(CurrentHealthHudAlpha, TargetAlpha, 0.002f))
	{
		CurrentHealthHudAlpha = TargetAlpha;
	}
}

void UCodexMinimapHUDWidget::SnapHealthVisualsToTarget()
{
	DisplayedHealth = TargetHealth;
	DelayedHealth = TargetHealth;
	NumericHealth = TargetHealth;
	DelayedHealthHoldRemaining = 0.0f;
}

AMyGASPCharacter* UCodexMinimapHUDWidget::ResolveHealthSource() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? Cast<AMyGASPCharacter>(PlayerController->GetPawn()) : nullptr;
}

float UCodexMinimapHUDWidget::GetHealthPercentForHudFade() const
{
	return bHasValidHealthSample && TargetMaxHealth > 0.0f
		? FMath::Clamp(TargetHealth / TargetMaxHealth, 0.0f, 1.0f)
		: 1.0f;
}

FLinearColor UCodexMinimapHUDWidget::ApplyHealthHudAlpha(const FLinearColor& Color, const float AlphaMultiplier) const
{
	FLinearColor Result = Color;
	Result.A *= FMath::Clamp(AlphaMultiplier, 0.0f, 1.0f);
	return Result;
}

UCodexMinimapHUDWidget::FIntegratedHudLayout UCodexMinimapHUDWidget::CalculateIntegratedLayout(const FVector2D& ViewportSize) const
{
	FIntegratedHudLayout Layout;
	Layout.TextureScale = CalculateIntegratedScale(ViewportSize);
	const float DesiredTextureScale = CompassDiameter / FMath::Max(1.0f, IntegratedHudCompassReferenceDiameter);
	Layout.Scale = DesiredTextureScale > 0.0f ? Layout.TextureScale / DesiredTextureScale : 1.0f;
	Layout.HudTextureSize = IntegratedHudTextureReferenceSize * Layout.TextureScale;
	Layout.HealthPanelSize = HealthPanelReferenceSize * Layout.Scale;

	Layout.HudTexturePosition = FVector2D(
		ScreenOffsetFromBottomLeft.X,
		FMath::Max(8.0f, ViewportSize.Y - ScreenOffsetFromBottomLeft.Y - Layout.HudTextureSize.Y));
	Layout.MinimapCenter = Layout.HudTexturePosition + IntegratedHudCompassCenter * Layout.TextureScale;
	Layout.MinimapTopLeft = Layout.MinimapCenter - FVector2D(CompassDiameter * 0.5f * Layout.Scale);
	Layout.HealthPanelPosition = Layout.HudTexturePosition + HealthPanelOffsetFromMinimapTopLeft * Layout.Scale;
	return Layout;
}

float UCodexMinimapHUDWidget::CalculateIntegratedScale(const FVector2D& ViewportSize) const
{
	const float DesiredTextureScale = CompassDiameter / FMath::Max(1.0f, IntegratedHudCompassReferenceDiameter);
	const float AvailableWidth = FMath::Max(1.0f, ViewportSize.X - ScreenOffsetFromBottomLeft.X - RightSafePadding);
	const float AvailableHeight = FMath::Max(1.0f, ViewportSize.Y - ScreenOffsetFromBottomLeft.Y - 8.0f);
	const float FitScale = FMath::Min(
		AvailableWidth / FMath::Max(1.0f, IntegratedHudTextureReferenceSize.X),
		AvailableHeight / FMath::Max(1.0f, IntegratedHudTextureReferenceSize.Y));
	return FMath::Max(0.08f, FMath::Min(DesiredTextureScale, FitScale));
}

void UCodexMinimapHUDWidget::DrawIntegratedHudTextureFrame(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FIntegratedHudLayout& Layout,
	const float HealthHudAlpha) const
{
	if (!IntegratedHudBackplateTexture)
	{
		return;
	}

	const float ReferenceWidth = FMath::Max(1.0f, IntegratedHudTextureReferenceSize.X);
	const float ReferenceHeight = FMath::Max(1.0f, IntegratedHudTextureReferenceSize.Y);
	const float HealthStartX = FMath::Clamp(IntegratedHudHealthFrameFadeStartX, 0.0f, ReferenceWidth);

	if (HealthStartX > 0.5f)
	{
		DrawTextureRegion(
			AllottedGeometry,
			OutDrawElements,
			LayerId,
			IntegratedHudBackplateTexture.Get(),
			Layout.HudTexturePosition,
			FVector2D(HealthStartX, ReferenceHeight) * Layout.TextureScale,
			FVector2D::ZeroVector,
			FVector2D(HealthStartX / ReferenceWidth, 1.0f),
			FLinearColor::White);
	}

	if (HealthStartX < ReferenceWidth - 0.5f)
	{
		const FVector2D HealthPosition = Layout.HudTexturePosition + FVector2D(HealthStartX, 0.0f) * Layout.TextureScale;
		const FVector2D HealthSize = FVector2D(ReferenceWidth - HealthStartX, ReferenceHeight) * Layout.TextureScale;
		DrawTextureRegion(
			AllottedGeometry,
			OutDrawElements,
			LayerId,
			IntegratedHudBackplateTexture.Get(),
			HealthPosition,
			HealthSize,
			FVector2D(HealthStartX / ReferenceWidth, 0.0f),
			FVector2D(1.0f, 1.0f),
			ApplyHealthHudAlpha(FLinearColor::White, HealthHudAlpha));
	}
}

void UCodexMinimapHUDWidget::DrawIntegratedHealthPanel(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FIntegratedHudLayout& Layout,
	const bool bCritical,
	const float CriticalPulse,
	const float HealthHudAlpha) const
{
	const float Scale = Layout.Scale;
	const FVector2D PanelPosition = Layout.HealthPanelPosition;
	const FVector2D PanelSize = Layout.HealthPanelSize;
	const float Width = PanelSize.X;
	const float Height = PanelSize.Y;
	const float Bevel = 18.0f * Scale;
	const float ConnectorRadius = 48.0f * Scale;

	TArray<FVector2D> PanelPoints;
	PanelPoints.Reserve(9);
	PanelPoints.Add(PanelPosition + FVector2D(38.0f, 10.0f) * Scale);
	PanelPoints.Add(PanelPosition + FVector2D(172.0f, 10.0f) * Scale);
	PanelPoints.Add(PanelPosition + FVector2D(188.0f, 20.0f) * Scale);
	PanelPoints.Add(PanelPosition + FVector2D(Width - Bevel, 20.0f * Scale));
	PanelPoints.Add(PanelPosition + FVector2D(Width, 37.0f * Scale));
	PanelPoints.Add(PanelPosition + FVector2D(Width, Height - 20.0f * Scale));
	PanelPoints.Add(PanelPosition + FVector2D(Width - Bevel, Height - 3.0f * Scale));
	PanelPoints.Add(PanelPosition + FVector2D(38.0f * Scale, Height - 3.0f * Scale));
	PanelPoints.Add(PanelPosition + FVector2D(20.0f * Scale, Height * 0.5f));
	DrawSolidPolygon(AllottedGeometry, OutDrawElements, LayerId, PanelPoints, ApplyHealthHudAlpha(HealthPanelColor, HealthHudAlpha));

	for (int32 Index = 0; Index < PanelPoints.Num(); ++Index)
	{
		DrawLine(AllottedGeometry, OutDrawElements, LayerId + 1, PanelPoints[Index], PanelPoints[(Index + 1) % PanelPoints.Num()], ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 1.5f * Scale);
	}

	const FVector2D ConnectorCenter = PanelPosition + FVector2D(62.0f * Scale, Height * 0.5f);
	DrawRingBand(AllottedGeometry, OutDrawElements, LayerId + 2, ConnectorCenter, 2.0f * Scale, ConnectorRadius - 11.0f * Scale, ApplyHealthHudAlpha(FLinearColor(0.015f, 0.015f, 0.013f, 0.88f), HealthHudAlpha), ApplyHealthHudAlpha(FLinearColor(0.032f, 0.031f, 0.026f, 0.96f), HealthHudAlpha), 80);
	DrawRingBand(AllottedGeometry, OutDrawElements, LayerId + 3, ConnectorCenter, ConnectorRadius - 11.0f * Scale, ConnectorRadius - 3.0f * Scale, ApplyHealthHudAlpha(FLinearColor(0.0f, 0.0f, 0.0f, 0.46f), HealthHudAlpha), ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 80);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 4, ConnectorCenter, ConnectorRadius, ApplyHealthHudAlpha(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), HealthHudAlpha), 3.0f * Scale, 80);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 5, ConnectorCenter, ConnectorRadius - 15.0f * Scale, ApplyHealthHudAlpha(FLinearColor(1.0f, 0.86f, 0.52f, 0.16f), HealthHudAlpha), 1.0f * Scale, 80);

	const FVector2D TrackPosition = PanelPosition + FVector2D(126.0f, 31.0f) * Scale;
	const FVector2D TrackSize(FMath::Max(32.0f, Width - 158.0f * Scale), 24.0f * Scale);
	DrawBox(AllottedGeometry, OutDrawElements, LayerId + 5, TrackPosition - FVector2D(5.0f, 5.0f) * Scale, TrackSize + FVector2D(10.0f, 10.0f) * Scale, ApplyHealthHudAlpha(FLinearColor(0.0f, 0.0f, 0.0f, 0.48f), HealthHudAlpha));
	DrawBox(AllottedGeometry, OutDrawElements, LayerId + 6, TrackPosition, TrackSize, ApplyHealthHudAlpha(FLinearColor(0.065f, 0.055f, 0.041f, 0.82f), HealthHudAlpha));

	const float DisplayedPercent = bHasValidHealthSample && TargetMaxHealth > 0.0f ? FMath::Clamp(DisplayedHealth / TargetMaxHealth, 0.0f, 1.0f) : 1.0f;
	const float DelayedPercent = bHasValidHealthSample && TargetMaxHealth > 0.0f ? FMath::Clamp(DelayedHealth / TargetMaxHealth, 0.0f, 1.0f) : DisplayedPercent;
	constexpr int32 SegmentCount = 10;
	const float SegmentGap = 4.0f * Scale;
	const float SegmentWidth = (TrackSize.X - SegmentGap * static_cast<float>(SegmentCount - 1)) / static_cast<float>(SegmentCount);
	const FLinearColor FillColor = ApplyHealthHudAlpha(
		bCritical ? FLinearColor::LerpUsingHSV(HealthFillColor, HealthCriticalColor, 0.65f + CriticalPulse * 0.35f) : HealthFillColor,
		HealthHudAlpha);

	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		const float SegmentStart = static_cast<float>(SegmentIndex) / static_cast<float>(SegmentCount);
		const float SegmentEnd = static_cast<float>(SegmentIndex + 1) / static_cast<float>(SegmentCount);
		const float SegmentRange = SegmentEnd - SegmentStart;
		const FVector2D SegmentPosition = TrackPosition + FVector2D((SegmentWidth + SegmentGap) * SegmentIndex, 0.0f);
		const FVector2D SegmentSize(SegmentWidth, TrackSize.Y);

		DrawHealthSegment(AllottedGeometry, OutDrawElements, LayerId + 7, SegmentPosition, SegmentSize, 1.0f, ApplyHealthHudAlpha(FLinearColor(0.16f, 0.14f, 0.11f, 0.58f), HealthHudAlpha));

		const float DelayedFill = FMath::Clamp((DelayedPercent - SegmentStart) / SegmentRange, 0.0f, 1.0f);
		const float MainFill = FMath::Clamp((DisplayedPercent - SegmentStart) / SegmentRange, 0.0f, 1.0f);
		if (DelayedFill > MainFill + 0.01f)
		{
			DrawHealthSegment(AllottedGeometry, OutDrawElements, LayerId + 8, SegmentPosition, SegmentSize, DelayedFill, ApplyHealthHudAlpha(HealthDelayedDamageColor, HealthHudAlpha));
		}
		if (MainFill > 0.01f)
		{
			DrawHealthSegment(AllottedGeometry, OutDrawElements, LayerId + 9, SegmentPosition, SegmentSize, MainFill, FillColor);
		}
	}

	const int32 RoundedMaxHealth = FMath::Max(1, FMath::RoundToInt(TargetMaxHealth));
	const int32 RoundedHealth = bHasValidHealthSample ? FMath::Clamp(FMath::RoundToInt(NumericHealth), 0, RoundedMaxHealth) : RoundedMaxHealth;
	const FString HealthText = FString::FromInt(RoundedHealth);
	const FSlateFontInfo NumberFont = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(HealthNumberFontSize * Scale)));
	const float EstimatedTextWidth = FMath::Max(20.0f * Scale, static_cast<float>(HealthText.Len()) * 12.0f * Scale);
	const FVector2D TextSize(FMath::Max(42.0f * Scale, EstimatedTextWidth + 6.0f * Scale), 28.0f * Scale);
	const FVector2D TextPosition = ConnectorCenter - FVector2D(EstimatedTextWidth * 0.5f, TextSize.Y * 0.5f + 1.0f * Scale);
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 10,
		AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition + FVector2D(1.0f, 1.0f) * Scale)),
		HealthText,
		NumberFont,
		ESlateDrawEffect::None,
		ApplyHealthHudAlpha(FLinearColor(0.0f, 0.0f, 0.0f, 0.70f), HealthHudAlpha));
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 11,
		AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition)),
		HealthText,
		NumberFont,
		ESlateDrawEffect::None,
		ApplyHealthHudAlpha(bCritical ? FLinearColor::LerpUsingHSV(HealthTextColor, HealthCriticalColor, 0.25f + CriticalPulse * 0.25f) : HealthTextColor, HealthHudAlpha));

	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 12, PanelPosition + FVector2D(204.0f, 18.0f) * Scale, PanelPosition + FVector2D(Width - 36.0f * Scale, 18.0f * Scale), ApplyHealthHudAlpha(FLinearColor(1.0f, 0.88f, 0.58f, 0.24f), HealthHudAlpha), 1.0f * Scale);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 12, PanelPosition + FVector2D(122.0f * Scale, Height - 17.0f * Scale), PanelPosition + FVector2D(Width - 42.0f * Scale, Height - 17.0f * Scale), ApplyHealthHudAlpha(FLinearColor(1.0f, 0.88f, 0.58f, 0.20f), HealthHudAlpha), 1.0f * Scale);
	DrawBox(AllottedGeometry, OutDrawElements, LayerId + 13, PanelPosition + FVector2D(Width - 34.0f * Scale, 31.0f * Scale), FVector2D(2.0f * Scale, Height - 45.0f * Scale), ApplyHealthHudAlpha(FLinearColor(1.0f, 0.86f, 0.50f, 0.36f), HealthHudAlpha));
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 13, PanelPosition + FVector2D(22.0f * Scale, 24.0f * Scale), 2.4f * Scale, ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 1.2f * Scale, 16);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 13, PanelPosition + FVector2D(96.0f * Scale, Height - 16.0f * Scale), 2.4f * Scale, ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 1.2f * Scale, 16);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 13, PanelPosition + FVector2D(Width - 23.0f * Scale, 27.0f * Scale), 2.4f * Scale, ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 1.2f * Scale, 16);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 13, PanelPosition + FVector2D(Width - 24.0f * Scale, Height - 18.0f * Scale), 2.4f * Scale, ApplyHealthHudAlpha(HealthPanelBorderColor, HealthHudAlpha), 1.2f * Scale, 16);
}

void UCodexMinimapHUDWidget::DrawHealthDepletionOverlay(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FIntegratedHudLayout& Layout,
	const bool bCritical,
	const float CriticalPulse,
	const float HealthHudAlpha) const
{
	const float DisplayedPercent = bHasValidHealthSample && TargetMaxHealth > 0.0f
		? FMath::Clamp(DisplayedHealth / TargetMaxHealth, 0.0f, 1.0f)
		: 1.0f;
	const float DelayedPercent = bHasValidHealthSample && TargetMaxHealth > 0.0f
		? FMath::Clamp(DelayedHealth / TargetMaxHealth, 0.0f, 1.0f)
		: DisplayedPercent;

	struct FSegmentRect
	{
		float X;
		float Y;
		float W;
		float H;
	};

	const FSegmentRect SegmentRects[] = {
		{ 934.0f, 427.0f, 106.0f, 66.0f },
		{ 1024.0f, 427.0f, 103.0f, 66.0f },
		{ 1113.0f, 427.0f, 104.0f, 66.0f },
		{ 1202.0f, 427.0f, 104.0f, 66.0f },
		{ 1291.0f, 427.0f, 103.0f, 66.0f },
		{ 1379.0f, 427.0f, 101.0f, 66.0f },
		{ 1464.0f, 427.0f, 102.0f, 66.0f },
		{ 1550.0f, 427.0f, 102.0f, 66.0f },
		{ 1637.0f, 427.0f, 102.0f, 66.0f },
		{ 1724.0f, 427.0f, 102.0f, 66.0f },
	};

	if (IntegratedHudHealthEmptyOverlayTexture)
	{
		constexpr float HealthFillStartX = 922.0f;
		constexpr float HealthFillEndX = 1838.0f;
		const float ReferenceWidth = FMath::Max(1.0f, IntegratedHudTextureReferenceSize.X);
		const bool bDrawDelayedTrail = IntegratedHudHealthPulseOverlayTexture && DelayedPercent > DisplayedPercent + 0.005f;
		const float EmptyStartPercent = bDrawDelayedTrail ? DelayedPercent : DisplayedPercent;
		const float MissingStartX = FMath::Lerp(HealthFillStartX, HealthFillEndX, EmptyStartPercent);
		if (MissingStartX < HealthFillEndX - 0.5f)
		{
			const FVector2D OverlayPosition = Layout.HudTexturePosition + FVector2D(MissingStartX, 0.0f) * Layout.TextureScale;
			const FVector2D OverlaySize = FVector2D(ReferenceWidth - MissingStartX, IntegratedHudTextureReferenceSize.Y) * Layout.TextureScale;
			DrawTextureRegion(
				AllottedGeometry,
				OutDrawElements,
				LayerId,
				IntegratedHudHealthEmptyOverlayTexture.Get(),
				OverlayPosition,
				OverlaySize,
				FVector2D(MissingStartX / ReferenceWidth, 0.0f),
				FVector2D(1.0f, 1.0f),
				ApplyHealthHudAlpha(FLinearColor::White, HealthHudAlpha));
		}

		if (bCritical && IntegratedHudHealthPulseOverlayTexture && DisplayedPercent > 0.005f && CriticalBarPulseAlpha > 0.0f)
		{
			const float PulseEndX = FMath::Lerp(HealthFillStartX, HealthFillEndX, DisplayedPercent);
			const float PulseWidth = PulseEndX - HealthFillStartX;
			if (PulseWidth > 1.0f)
			{
				FLinearColor PulseColor = CriticalBarPulseColor;
				PulseColor.A = CriticalBarPulseAlpha * (0.25f + 0.75f * CriticalPulse) * FMath::Clamp(HealthHudAlpha, 0.0f, 1.0f);
				DrawTextureRegion(
					AllottedGeometry,
					OutDrawElements,
					LayerId + 1,
					IntegratedHudHealthPulseOverlayTexture.Get(),
					Layout.HudTexturePosition + FVector2D(HealthFillStartX, 0.0f) * Layout.TextureScale,
					FVector2D(PulseWidth, IntegratedHudTextureReferenceSize.Y) * Layout.TextureScale,
					FVector2D(HealthFillStartX / ReferenceWidth, 0.0f),
					FVector2D(PulseEndX / ReferenceWidth, 1.0f),
					PulseColor);
			}
		}

		if (bDrawDelayedTrail)
		{
			const float TrailStartX = FMath::Lerp(HealthFillStartX, HealthFillEndX, DisplayedPercent);
			const float TrailEndX = FMath::Lerp(HealthFillStartX, HealthFillEndX, DelayedPercent);
			const float TrailWidth = TrailEndX - TrailStartX;
			if (TrailWidth > 1.0f)
			{
				DrawTextureRegion(
					AllottedGeometry,
					OutDrawElements,
					LayerId + 2,
					IntegratedHudHealthPulseOverlayTexture.Get(),
					Layout.HudTexturePosition + FVector2D(TrailStartX, 0.0f) * Layout.TextureScale,
					FVector2D(TrailWidth, IntegratedHudTextureReferenceSize.Y) * Layout.TextureScale,
					FVector2D(TrailStartX / ReferenceWidth, 0.0f),
					FVector2D(TrailEndX / ReferenceWidth, 1.0f),
					ApplyHealthHudAlpha(HealthDelayedDamageColor, HealthHudAlpha));
			}
		}
	}
	else
	{
		const int32 SegmentCount = UE_ARRAY_COUNT(SegmentRects);
		for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
		{
			const float SegmentStart = static_cast<float>(SegmentIndex) / static_cast<float>(SegmentCount);
			const float SegmentEnd = static_cast<float>(SegmentIndex + 1) / static_cast<float>(SegmentCount);
			const float MissingFraction = 1.0f - FMath::Clamp((DisplayedPercent - SegmentStart) / (SegmentEnd - SegmentStart), 0.0f, 1.0f);
			if (MissingFraction <= 0.01f)
			{
				continue;
			}

			const FSegmentRect& Segment = SegmentRects[SegmentIndex];
			const float VisibleFraction = 1.0f - MissingFraction;
			const FVector2D SegmentPosition = Layout.HudTexturePosition + FVector2D(Segment.X + Segment.W * VisibleFraction, Segment.Y) * Layout.TextureScale;
			const FVector2D SegmentSize = FVector2D(Segment.W * MissingFraction, Segment.H) * Layout.TextureScale;
			if (IntegratedHudHealthEmptySegmentTexture)
			{
				DrawTextureRegion(
					AllottedGeometry,
					OutDrawElements,
					LayerId,
					IntegratedHudHealthEmptySegmentTexture.Get(),
					SegmentPosition,
					SegmentSize,
					FVector2D(VisibleFraction, 0.0f),
					FVector2D(1.0f, 1.0f),
					ApplyHealthHudAlpha(FLinearColor::White, HealthHudAlpha));
			}
			else
			{
				DrawBox(AllottedGeometry, OutDrawElements, LayerId, SegmentPosition, SegmentSize, ApplyHealthHudAlpha(FLinearColor(0.018f, 0.016f, 0.013f, 0.92f), HealthHudAlpha));
			}
		}
	}

	const int32 RoundedMaxHealth = FMath::Max(1, FMath::RoundToInt(TargetMaxHealth));
	const int32 RoundedHealth = bHasValidHealthSample ? FMath::Clamp(FMath::RoundToInt(NumericHealth), 0, RoundedMaxHealth) : RoundedMaxHealth;
	const FString HealthText = FString::FromInt(RoundedHealth);
	const float FontScale = FMath::Max(0.55f, Layout.Scale);
	const float DigitFitScale = HealthText.Len() >= 4 ? 0.72f : (HealthText.Len() >= 3 ? 0.82f : 1.0f);
	const FSlateFontInfo NumberFont = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(8, FMath::RoundToInt(HealthNumberFontSize * FontScale * DigitFitScale)));
	const float EstimatedTextWidth = FMath::Max(20.0f * FontScale, static_cast<float>(HealthText.Len()) * 14.0f * FontScale * DigitFitScale);
	const FVector2D TextSize(FMath::Max(48.0f * FontScale, EstimatedTextWidth + 8.0f * FontScale), 34.0f * FontScale);
	const FVector2D TextCenter = Layout.HudTexturePosition + IntegratedHudHealthNumberCenter * Layout.TextureScale;
	const FVector2D TextPosition = TextCenter - FVector2D(EstimatedTextWidth * 0.5f, TextSize.Y * 0.5f);
	const FLinearColor NumberColor = bCritical
		? FLinearColor::LerpUsingHSV(HealthTextColor, HealthCriticalColor, 0.25f + CriticalPulse * 0.25f)
		: HealthTextColor;

	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 2,
		AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition + FVector2D(1.2f, 1.2f) * FontScale)),
		HealthText,
		NumberFont,
		ESlateDrawEffect::None,
		ApplyHealthHudAlpha(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f), HealthHudAlpha));
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 3,
		AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition)),
		HealthText,
		NumberFont,
		ESlateDrawEffect::None,
		ApplyHealthHudAlpha(NumberColor, HealthHudAlpha));
}

void UCodexMinimapHUDWidget::DrawHealthSegment(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Position,
	const FVector2D& Size,
	const float FillAlpha,
	const FLinearColor& Color) const
{
	if (FillAlpha <= 0.0f || Color.A <= 0.0f || Size.X <= 0.0f || Size.Y <= 0.0f)
	{
		return;
	}

	const float DrawWidth = Size.X * FMath::Clamp(FillAlpha, 0.0f, 1.0f);
	const float Slant = FMath::Min(5.0f * (Size.Y / 22.0f), DrawWidth * 0.45f);
	TArray<FVector2D> Points;
	Points.Reserve(4);
	Points.Add(Position + FVector2D(Slant, 0.0f));
	Points.Add(Position + FVector2D(DrawWidth, 0.0f));
	Points.Add(Position + FVector2D(DrawWidth - Slant, Size.Y));
	Points.Add(Position + FVector2D(0.0f, Size.Y));
	DrawSolidPolygon(AllottedGeometry, OutDrawElements, LayerId, Points, Color);
}

void UCodexMinimapHUDWidget::DrawMapDisc(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float LayoutScale) const
{
	const UTexture* MapTexture = GetActiveMapTexture();
	UObject* MapResource = GetActiveMapResourceObject();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush)
	{
		return;
	}

	FSlateBrush MapBrush;
	const FSlateBrush* BrushForHandle = WhiteBrush;
	if (MapResource)
	{
		MapBrush.SetResourceObject(MapResource);
		MapBrush.ImageSize = GetTextureResourceSize(MapTexture);
		BrushForHandle = &MapBrush;
	}

	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*BrushForHandle);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	const int32 SegmentCount = FMath::Clamp(CircleSegments, 24, 160);
	const float Radius = GetEffectiveMapDiameter(LayoutScale) * 0.5f;
	const FVector2D CenterUV = GetPlayerMapUV();
	const float DefaultViewWorldSize = MinimapMapData ? MinimapMapData->DefaultViewWorldSize : 8500.0f;
	const float MinViewWorldSize = MinimapMapData ? MinimapMapData->MinViewWorldSize : 3000.0f;
	const float MaxViewWorldSize = MinimapMapData ? MinimapMapData->MaxViewWorldSize : 18000.0f;
	const float ViewWorldSize = FMath::Clamp(DefaultViewWorldSize * FMath::Max(0.1f, ViewWorldSizeScale), MinViewWorldSize, MaxViewWorldSize);
	const float HalfViewWorldSize = ViewWorldSize * 0.5f;
	const float ViewYaw = bRotateMinimapWithCamera ? CachedCameraYaw : 0.0f;
	const float ViewYawRadians = FMath::DegreesToRadians(ViewYaw);
	const FVector2D ViewForward(FMath::Cos(ViewYawRadians), FMath::Sin(ViewYawRadians));
	const FVector2D ViewRight(-FMath::Sin(ViewYawRadians), FMath::Cos(ViewYawRadians));
	const bool bHasMapResource = MapResource != nullptr;
	const FSlateRenderTransform& AccumulatedRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	const float EdgeFadeFraction = MinimapMapData ? FMath::Clamp(MinimapMapData->MapEdgeFadeFraction, 0.0f, 0.45f) : 0.0f;
	const float InnerNormalizedRadius = EdgeFadeFraction > KINDA_SMALL_NUMBER ? FMath::Clamp(1.0f - EdgeFadeFraction, 0.05f, 1.0f) : 1.0f;

	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	Vertices.Reserve(1 + (SegmentCount + 1) * 2);
	Indices.Reserve(SegmentCount * 9);

	Vertices.Add(FSlateVertex::Make(
		AccumulatedRenderTransform,
		FVector2f(static_cast<float>(Center.X), static_cast<float>(Center.Y)),
		FVector2f(static_cast<float>(CenterUV.X), static_cast<float>(CenterUV.Y)),
		BuildMapVertexColor(0.0f, bHasMapResource)));

	const auto AddRingVertex = [this, &Vertices, &AccumulatedRenderTransform, &Center, &ViewRight, &ViewForward, Radius, HalfViewWorldSize, bHasMapResource](const float Angle, const float NormalizedRadius)
	{
		const FVector2D LocalOffset(FMath::Cos(Angle) * Radius * NormalizedRadius, FMath::Sin(Angle) * Radius * NormalizedRadius);
		const FVector2D VisualOffset(LocalOffset.X * MapDiscVisualScale.X, LocalOffset.Y * MapDiscVisualScale.Y);
		const FVector2D NormalizedOffset = LocalOffset / FMath::Max(1.0f, Radius);
		const FVector2D WorldOffset =
			ViewRight * (NormalizedOffset.X * HalfViewWorldSize) +
			ViewForward * (-NormalizedOffset.Y * HalfViewWorldSize);
		const FVector2D SampleWorldLocation(
			CachedPlayerWorldLocation.X + WorldOffset.X,
			CachedPlayerWorldLocation.Y + WorldOffset.Y);
		const FVector2D UV = BuildMapCoordinateSampleForWorldLocation(SampleWorldLocation).ClampedUV;

		const FVector2D Position = Center + VisualOffset;
		Vertices.Add(FSlateVertex::Make(
			AccumulatedRenderTransform,
			FVector2f(static_cast<float>(Position.X), static_cast<float>(Position.Y)),
			FVector2f(static_cast<float>(UV.X), static_cast<float>(UV.Y)),
			BuildMapVertexColor(NormalizedRadius, bHasMapResource)));
	};

	for (int32 Index = 0; Index <= SegmentCount; ++Index)
	{
		const float Angle = static_cast<float>(Index) / static_cast<float>(SegmentCount) * 2.0f * PI;
		AddRingVertex(Angle, InnerNormalizedRadius);
	}

	const int32 OuterRingStartIndex = Vertices.Num();
	for (int32 Index = 0; Index <= SegmentCount; ++Index)
	{
		const float Angle = static_cast<float>(Index) / static_cast<float>(SegmentCount) * 2.0f * PI;
		AddRingVertex(Angle, 1.0f);
	}

	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		const SlateIndex InnerA = static_cast<SlateIndex>(1 + Index);
		const SlateIndex InnerB = static_cast<SlateIndex>(1 + Index + 1);
		const SlateIndex OuterA = static_cast<SlateIndex>(OuterRingStartIndex + Index);
		const SlateIndex OuterB = static_cast<SlateIndex>(OuterRingStartIndex + Index + 1);

		Indices.Add(0);
		Indices.Add(InnerA);
		Indices.Add(InnerB);

		Indices.Add(InnerA);
		Indices.Add(OuterA);
		Indices.Add(OuterB);

		Indices.Add(InnerA);
		Indices.Add(OuterB);
		Indices.Add(InnerB);
	}

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);

	if (FMath::IsNearlyEqual(MapDiscVisualScale.X, 1.0f, 0.01f) && FMath::IsNearlyEqual(MapDiscVisualScale.Y, 1.0f, 0.01f))
	{
		DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 1, Center, Radius + 1.0f * LayoutScale, RingSoftColor, 1.0f * LayoutScale, SegmentCount);
	}
}

void UCodexMinimapHUDWidget::DrawDebugMinimap(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId) const
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush)
	{
		return;
	}

	const UTexture* MapTexture = GetActiveMapTexture();
	UObject* MapResource = GetActiveMapResourceObject();
	FSlateBrush MapBrush;
	const FSlateBrush* BrushForHandle = WhiteBrush;
	if (MapResource)
	{
		MapBrush.SetResourceObject(MapResource);
		MapBrush.ImageSize = GetTextureResourceSize(MapTexture);
		BrushForHandle = &MapBrush;
	}

	const FMapCoordinateSample Sample = BuildMapCoordinateSample();
	const float Size = FMath::Max(96.0f, DebugMapSize);
	const FVector2D ViewportSize = AllottedGeometry.GetLocalSize();
	const FVector2D TopLeft(ScreenOffsetFromBottomLeft.X, ViewportSize.Y - ScreenOffsetFromBottomLeft.Y - Size);
	const FVector2D PlayerPosition(
		TopLeft.X + Sample.ClampedUV.X * Size,
		TopLeft.Y + Sample.ClampedUV.Y * Size);

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size, Size), FSlateLayoutTransform(TopLeft)),
		WhiteBrush,
		ESlateDrawEffect::None,
		FLinearColor(0.0f, 0.0f, 0.0f, 0.82f));

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId + 1,
		AllottedGeometry.ToPaintGeometry(FVector2D(Size, Size), FSlateLayoutTransform(TopLeft)),
		BrushForHandle,
		ESlateDrawEffect::None,
		MapResource ? FLinearColor(1.0f, 1.0f, 1.0f, MapOpacity) : BackplateColor);

	const FLinearColor BorderColor(1.0f, 0.92f, 0.55f, 0.9f);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 2, TopLeft, TopLeft + FVector2D(Size, 0.0f), BorderColor, 2.0f);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 2, TopLeft + FVector2D(Size, 0.0f), TopLeft + FVector2D(Size, Size), BorderColor, 2.0f);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 2, TopLeft + FVector2D(Size, Size), TopLeft + FVector2D(0.0f, Size), BorderColor, 2.0f);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 2, TopLeft + FVector2D(0.0f, Size), TopLeft, BorderColor, 2.0f);

	const float DotRadius = FMath::Max(2.0f, DebugPlayerDotRadius);
	const FVector2D DotSize(DotRadius * 2.0f, DotRadius * 2.0f);
	const FVector2D DotTopLeft = PlayerPosition - DotSize * 0.5f;
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId + 3,
		AllottedGeometry.ToPaintGeometry(DotSize, FSlateLayoutTransform(DotTopLeft)),
		WhiteBrush,
		ESlateDrawEffect::None,
		FLinearColor(1.0f, 0.0f, 0.0f, 1.0f));
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 4, PlayerPosition - FVector2D(DotRadius + 5.0f, 0.0f), PlayerPosition + FVector2D(DotRadius + 5.0f, 0.0f), FLinearColor(1.0f, 0.0f, 0.0f, 0.95f), 1.2f);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 4, PlayerPosition - FVector2D(0.0f, DotRadius + 5.0f), PlayerPosition + FVector2D(0.0f, DotRadius + 5.0f), FLinearColor(1.0f, 0.0f, 0.0f, 0.95f), 1.2f);
	DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 5, PlayerPosition, DotRadius + 3.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.95f), 1.5f, 32);

	if (bDrawDebugTextOverlay)
	{
		const FVector2D TextPosition = TopLeft + FVector2D(8.0f, 8.0f);
		const FVector2D TextSize(Size - 16.0f, 70.0f);
		const FString DebugText = FString::Printf(
			TEXT("UV %.3f %.3f | Raw %.3f %.3f | Source %s\nWorld %.0f %.0f | Center %.0f %.0f\nSize %.0f %.0f | Rot %.1f InvY %s"),
			Sample.ClampedUV.X,
			Sample.ClampedUV.Y,
			Sample.RawUV.X,
			Sample.RawUV.Y,
			Sample.bUsedCitySampleWorldInfoProjection ? TEXT("CitySample") : TEXT("Manual"),
			CachedPlayerWorldLocation.X,
			CachedPlayerWorldLocation.Y,
			Sample.WorldCenter.X,
			Sample.WorldCenter.Y,
			Sample.WorldSize.X,
			Sample.WorldSize.Y,
			MinimapMapData ? MinimapMapData->MapRotationDegrees : 0.0f,
			MinimapMapData && MinimapMapData->bInvertMapY ? TEXT("true") : TEXT("false"));

		FSlateDrawElement::MakeText(
			OutDrawElements,
			LayerId + 5,
			AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition)),
			DebugText,
			FCoreStyle::GetDefaultFontStyle("Regular", 11),
			ESlateDrawEffect::None,
			FLinearColor(1.0f, 1.0f, 1.0f, 0.92f));
	}
}

void UCodexMinimapHUDWidget::DrawCompass(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float LayoutScale) const
{
	const int32 SegmentCount = FMath::Clamp(CircleSegments, 24, 160);
	const float OuterRadius = CompassDiameter * LayoutScale * 0.5f;
	const float InnerRadius = GetEffectiveMapDiameter(LayoutScale) * 0.5f + 7.0f * LayoutScale;

	const float CompassRotation = GetCompassDrawRotation();
	if (CompassRingTexture)
	{
		const float TextureSize = (CompassDiameter + CompassRingTextureSizeOffset) * LayoutScale;
		DrawRotatedTexture(
			AllottedGeometry,
			OutDrawElements,
			LayerId,
			CompassRingTexture,
			Center + CompassRingTextureOffset * LayoutScale,
			FVector2D(TextureSize * CompassRingTextureVisualScale.X, TextureSize * CompassRingTextureVisualScale.Y),
			CompassRotation,
			FLinearColor::White);
	}
	else
	{
		DrawRingBand(AllottedGeometry, OutDrawElements, LayerId, Center, InnerRadius - 2.0f * LayoutScale, OuterRadius + 2.0f * LayoutScale, CompassBandColor, CompassBandOuterColor, SegmentCount);
		DrawRingBand(AllottedGeometry, OutDrawElements, LayerId + 1, Center, OuterRadius - 12.0f * LayoutScale, OuterRadius - 6.0f * LayoutScale, FLinearColor(1.0f, 0.96f, 0.78f, 0.05f), FLinearColor(1.0f, 0.96f, 0.78f, 0.16f), SegmentCount);
		DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 1, Center, OuterRadius + 2.0f * LayoutScale, FLinearColor(0.0f, 0.0f, 0.0f, 0.32f), 2.6f * LayoutScale, SegmentCount);
		DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 2, Center, OuterRadius, RingColor, 2.0f * LayoutScale, SegmentCount);
		DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 2, Center, InnerRadius, FLinearColor(RingColor.R, RingColor.G, RingColor.B, 0.52f), 1.4f * LayoutScale, SegmentCount);
		DrawCircleLine(AllottedGeometry, OutDrawElements, LayerId + 2, Center, OuterRadius - 7.0f * LayoutScale, FLinearColor(RingColor.R, RingColor.G, RingColor.B, 0.20f), 1.0f * LayoutScale, SegmentCount);

		for (int32 TickIndex = 0; TickIndex < 24; ++TickIndex)
		{
			const bool bCardinalTick = TickIndex % 6 == 0;
			const float AngleDegrees = static_cast<float>(TickIndex) * 15.0f - 90.0f + CompassRotation;
			const float AngleRadians = FMath::DegreesToRadians(AngleDegrees);
			const FVector2D Direction(FMath::Cos(AngleRadians), FMath::Sin(AngleRadians));
			const float Inner = (bCardinalTick ? TickInnerRadius - 7.0f : TickInnerRadius) * LayoutScale;
			const float Outer = (bCardinalTick ? TickOuterRadius : TickOuterRadius - 5.0f) * LayoutScale;
			DrawLine(
				AllottedGeometry,
				OutDrawElements,
				LayerId + 3,
				Center + Direction * Inner,
				Center + Direction * Outer,
				bCardinalTick ? RingColor : RingSoftColor,
				(bCardinalTick ? 1.6f : 1.0f) * LayoutScale);
		}
	}

	if (CompassRingTexture && !bDrawCompassTextLabels)
	{
		return;
	}

	struct FCompassLabel
	{
		const TCHAR* Text;
		float AngleDegrees;
		bool bNorth;
	};

	const FCompassLabel Labels[] = {
		{ TEXT("N"), -90.0f, true },
		{ TEXT("E"), 0.0f, false },
		{ TEXT("S"), 90.0f, false },
		{ TEXT("W"), 180.0f, false },
	};

	for (const FCompassLabel& Label : Labels)
	{
		const float AngleRadians = FMath::DegreesToRadians(Label.AngleDegrees + CompassRotation);
		const FVector2D Direction(FMath::Cos(AngleRadians), FMath::Sin(AngleRadians));
		const FVector2D TextSize = FVector2D(Label.bNorth ? 24.0f : 20.0f, 22.0f) * LayoutScale;
		const FVector2D TextPosition = Center + Direction * (CompassTextRadius * LayoutScale) - TextSize * 0.5f;
		const FLinearColor TextColor = Label.bNorth ? NorthTextColor : CompassTextColor;
		const FLinearColor GlowColor(TextColor.R, TextColor.G, TextColor.B, TextColor.A * 0.25f);
		const FVector2D GlowOffsets[] = {
			FVector2D(-1.0f, 0.0f),
			FVector2D(1.0f, 0.0f),
			FVector2D(0.0f, -1.0f),
			FVector2D(0.0f, 1.0f),
		};
		for (const FVector2D& GlowOffset : GlowOffsets)
		{
			FSlateDrawElement::MakeText(
				OutDrawElements,
				LayerId + 4,
				AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition + GlowOffset)),
				FString(Label.Text),
				CompassFont,
				ESlateDrawEffect::None,
				GlowColor);
		}
		FSlateDrawElement::MakeText(
			OutDrawElements,
			LayerId + 5,
			AllottedGeometry.ToPaintGeometry(TextSize, FSlateLayoutTransform(TextPosition)),
			FString(Label.Text),
			CompassFont,
			ESlateDrawEffect::None,
			TextColor);
	}
}

void UCodexMinimapHUDWidget::DrawPlayerArrow(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float LayoutScale) const
{
	const float Size = FMath::Max(4.0f * LayoutScale, PlayerArrowSize * LayoutScale);
	const float Rotation = GetPlayerArrowDrawRotation();

	if (PlayerArrowTexture)
	{
		const float TextureSize = Size * PlayerArrowTextureScale;
		DrawRotatedTexture(
			AllottedGeometry,
			OutDrawElements,
			LayerId,
			PlayerArrowTexture,
			Center,
			FVector2D(TextureSize, TextureSize),
			Rotation,
			FLinearColor::White);
		return;
	}

	TArray<FVector2D> ArrowPoints;
	ArrowPoints.Reserve(6);
	const FVector2D LocalPoints[] = {
		FVector2D(0.0f, -Size * 1.10f),
		FVector2D(Size * 0.58f, Size * 0.48f),
		FVector2D(Size * 0.18f, Size * 0.28f),
		FVector2D(0.0f, Size * 0.82f),
		FVector2D(-Size * 0.18f, Size * 0.28f),
		FVector2D(-Size * 0.58f, Size * 0.48f),
	};

	for (const FVector2D& LocalPoint : LocalPoints)
	{
		ArrowPoints.Add(Center + RotateVector(LocalPoint, Rotation));
	}

	DrawSolidPolygon(AllottedGeometry, OutDrawElements, LayerId, ArrowPoints, PlayerArrowColor);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 1, ArrowPoints[0], ArrowPoints[1], FLinearColor(0.96f, 1.0f, 1.0f, 0.72f), 1.2f * LayoutScale);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 1, ArrowPoints[0], ArrowPoints[5], FLinearColor(0.96f, 1.0f, 1.0f, 0.72f), 1.2f * LayoutScale);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 1, ArrowPoints[3], ArrowPoints[2], FLinearColor(0.08f, 0.16f, 0.18f, 0.55f), 1.0f * LayoutScale);
	DrawLine(AllottedGeometry, OutDrawElements, LayerId + 1, ArrowPoints[3], ArrowPoints[4], FLinearColor(0.08f, 0.16f, 0.18f, 0.55f), 1.0f * LayoutScale);
}

void UCodexMinimapHUDWidget::DrawRotatedTexture(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	UTexture2D* Texture,
	const FVector2D& Center,
	const FVector2D& Size,
	const float RotationDegrees,
	const FLinearColor& Tint) const
{
	if (!Texture || Size.X <= 0.0f || Size.Y <= 0.0f)
	{
		return;
	}

	FSlateBrush TextureBrush;
	TextureBrush.SetResourceObject(Texture);
	TextureBrush.ImageSize = FVector2D(Texture->GetSizeX(), Texture->GetSizeY());

	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(TextureBrush);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	const FVector2D HalfSize = Size * 0.5f;
	const FVector2D LocalCorners[] = {
		FVector2D(-HalfSize.X, -HalfSize.Y),
		FVector2D(HalfSize.X, -HalfSize.Y),
		FVector2D(HalfSize.X, HalfSize.Y),
		FVector2D(-HalfSize.X, HalfSize.Y),
	};
	const FVector2f UVs[] = {
		FVector2f(0.0f, 0.0f),
		FVector2f(1.0f, 0.0f),
		FVector2f(1.0f, 1.0f),
		FVector2f(0.0f, 1.0f),
	};

	const FSlateRenderTransform& AccumulatedRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	const FColor VertexColor = Tint.ToFColor(true);
	TArray<FSlateVertex> Vertices;
	Vertices.Reserve(4);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector2D Position = Center + RotateVector(LocalCorners[Index], RotationDegrees);
		Vertices.Add(FSlateVertex::Make(
			AccumulatedRenderTransform,
			FVector2f(static_cast<float>(Position.X), static_cast<float>(Position.Y)),
			UVs[Index],
			VertexColor));
	}

	TArray<SlateIndex> Indices;
	Indices.Add(0);
	Indices.Add(1);
	Indices.Add(2);
	Indices.Add(0);
	Indices.Add(2);
	Indices.Add(3);

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);
}

void UCodexMinimapHUDWidget::DrawRingBand(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float InnerRadius,
	const float OuterRadius,
	const FLinearColor& InnerColor,
	const FLinearColor& OuterColor,
	const int32 SegmentCount) const
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush || InnerRadius <= 0.0f || OuterRadius <= InnerRadius || SegmentCount < 3)
	{
		return;
	}

	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WhiteBrush);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	const FSlateRenderTransform& AccumulatedRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	Vertices.Reserve((SegmentCount + 1) * 2);
	Indices.Reserve(SegmentCount * 6);

	const FColor InnerVertexColor = InnerColor.ToFColor(true);
	const FColor OuterVertexColor = OuterColor.ToFColor(true);
	for (int32 Index = 0; Index <= SegmentCount; ++Index)
	{
		const float Angle = static_cast<float>(Index) / static_cast<float>(SegmentCount) * 2.0f * PI;
		const FVector2D Direction(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D InnerPoint = Center + Direction * InnerRadius;
		const FVector2D OuterPoint = Center + Direction * OuterRadius;
		Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(InnerPoint.X), static_cast<float>(InnerPoint.Y)), FVector2f(0.0f, 0.0f), InnerVertexColor));
		Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(OuterPoint.X), static_cast<float>(OuterPoint.Y)), FVector2f(1.0f, 1.0f), OuterVertexColor));
	}

	for (int32 Index = 0; Index < SegmentCount; ++Index)
	{
		const SlateIndex InnerA = static_cast<SlateIndex>(Index * 2);
		const SlateIndex OuterA = static_cast<SlateIndex>(Index * 2 + 1);
		const SlateIndex InnerB = static_cast<SlateIndex>((Index + 1) * 2);
		const SlateIndex OuterB = static_cast<SlateIndex>((Index + 1) * 2 + 1);
		Indices.Add(InnerA);
		Indices.Add(OuterA);
		Indices.Add(OuterB);
		Indices.Add(InnerA);
		Indices.Add(OuterB);
		Indices.Add(InnerB);
	}

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);
}

void UCodexMinimapHUDWidget::DrawCircleLine(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Center,
	const float Radius,
	const FLinearColor& Color,
	const float Thickness,
	const int32 SegmentCount) const
{
	if (Radius <= 0.0f || SegmentCount < 3)
	{
		return;
	}

	TArray<FVector2f> Points;
	Points.Reserve(SegmentCount + 1);
	for (int32 Index = 0; Index <= SegmentCount; ++Index)
	{
		const float Angle = static_cast<float>(Index) / static_cast<float>(SegmentCount) * 2.0f * PI;
		const FVector2D Point = Center + FVector2D(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius);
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

void UCodexMinimapHUDWidget::DrawLine(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Start,
	const FVector2D& End,
	const FLinearColor& Color,
	const float Thickness) const
{
	TArray<FVector2f> Points;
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

void UCodexMinimapHUDWidget::DrawBox(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& Position,
	const FVector2D& Size,
	const FLinearColor& Color) const
{
	if (Size.X <= 0.0f || Size.Y <= 0.0f || Color.A <= 0.0f)
	{
		return;
	}

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush)
	{
		return;
	}

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)),
		WhiteBrush,
		ESlateDrawEffect::None,
		Color);
}

void UCodexMinimapHUDWidget::DrawTexture(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	UTexture2D* Texture,
	const FVector2D& Position,
	const FVector2D& Size,
	const FLinearColor& Tint) const
{
	if (!Texture || Size.X <= 0.0f || Size.Y <= 0.0f || Tint.A <= 0.0f)
	{
		return;
	}

	FSlateBrush TextureBrush;
	TextureBrush.SetResourceObject(Texture);
	TextureBrush.ImageSize = Size;
	TextureBrush.DrawAs = ESlateBrushDrawType::Image;

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)),
		&TextureBrush,
		ESlateDrawEffect::None,
		Tint);
}

void UCodexMinimapHUDWidget::DrawTextureRegion(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	UTexture2D* Texture,
	const FVector2D& Position,
	const FVector2D& Size,
	const FVector2D& UVMin,
	const FVector2D& UVMax,
	const FLinearColor& Tint) const
{
	if (!Texture || Size.X <= 0.0f || Size.Y <= 0.0f || Tint.A <= 0.0f)
	{
		return;
	}

	FSlateBrush TextureBrush;
	TextureBrush.SetResourceObject(Texture);
	TextureBrush.ImageSize = Size;
	TextureBrush.DrawAs = ESlateBrushDrawType::Image;
	TextureBrush.SetUVRegion(FBox2f(
		FVector2f(static_cast<float>(UVMin.X), static_cast<float>(UVMin.Y)),
		FVector2f(static_cast<float>(UVMax.X), static_cast<float>(UVMax.Y))));

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(Size, FSlateLayoutTransform(Position)),
		&TextureBrush,
		ESlateDrawEffect::None,
		Tint);
}

void UCodexMinimapHUDWidget::DrawSolidTriangle(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const FVector2D& A,
	const FVector2D& B,
	const FVector2D& C,
	const FLinearColor& Color) const
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush)
	{
		return;
	}

	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WhiteBrush);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	const FSlateRenderTransform& AccumulatedRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	const FColor VertexColor = Color.ToFColor(true);
	TArray<FSlateVertex> Vertices;
	Vertices.Reserve(3);
	Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(A.X), static_cast<float>(A.Y)), FVector2f(0.5f, 0.0f), VertexColor));
	Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(B.X), static_cast<float>(B.Y)), FVector2f(1.0f, 1.0f), VertexColor));
	Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(C.X), static_cast<float>(C.Y)), FVector2f(0.0f, 1.0f), VertexColor));

	TArray<SlateIndex> Indices;
	Indices.Add(0);
	Indices.Add(1);
	Indices.Add(2);

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);
}

void UCodexMinimapHUDWidget::DrawSolidPolygon(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	const int32 LayerId,
	const TArray<FVector2D>& Points,
	const FLinearColor& Color) const
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	if (!WhiteBrush || Points.Num() < 3)
	{
		return;
	}

	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WhiteBrush);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	FVector2D Center = FVector2D::ZeroVector;
	for (const FVector2D& Point : Points)
	{
		Center += Point;
	}
	Center /= static_cast<float>(Points.Num());

	const FSlateRenderTransform& AccumulatedRenderTransform = AllottedGeometry.GetAccumulatedRenderTransform();
	const FColor VertexColor = Color.ToFColor(true);
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	Vertices.Reserve(Points.Num() + 1);
	Indices.Reserve(Points.Num() * 3);

	Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(Center.X), static_cast<float>(Center.Y)), FVector2f(0.5f, 0.5f), VertexColor));
	for (const FVector2D& Point : Points)
	{
		Vertices.Add(FSlateVertex::Make(AccumulatedRenderTransform, FVector2f(static_cast<float>(Point.X), static_cast<float>(Point.Y)), FVector2f(1.0f, 1.0f), VertexColor));
	}

	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		Indices.Add(0);
		Indices.Add(static_cast<SlateIndex>(Index + 1));
		Indices.Add(static_cast<SlateIndex>(((Index + 1) % Points.Num()) + 1));
	}

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);
}

FVector2D UCodexMinimapHUDWidget::GetHudCenter(const FVector2D& ViewportSize) const
{
	const float Radius = CompassDiameter * 0.5f;
	return FVector2D(
		ScreenOffsetFromBottomLeft.X + Radius,
		ViewportSize.Y - ScreenOffsetFromBottomLeft.Y - Radius);
}

FVector2D UCodexMinimapHUDWidget::GetPlayerMapUV() const
{
	return BuildMapCoordinateSample().ClampedUV;
}

UCodexMinimapHUDWidget::FMapCoordinateSample UCodexMinimapHUDWidget::BuildMapCoordinateSample() const
{
	return BuildMapCoordinateSampleForWorldLocation(FVector2D(CachedPlayerWorldLocation.X, CachedPlayerWorldLocation.Y));
}

UCodexMinimapHUDWidget::FMapCoordinateSample UCodexMinimapHUDWidget::BuildMapCoordinateSampleForWorldLocation(const FVector2D& WorldLocation) const
{
	FMapCoordinateSample Sample;
	if (!MinimapMapData)
	{
		return Sample;
	}

	if (MinimapMapData->bUseCitySampleWorldInfoProjection && TryBuildCitySampleWorldInfoMapCoordinateSample(WorldLocation, Sample))
	{
		return Sample;
	}

	Sample.WorldCenter = MinimapMapData->GetResolvedWorldCenter();
	Sample.WorldSize = MinimapMapData->GetResolvedWorldSize();
	Sample.WorldDelta = WorldLocation - Sample.WorldCenter;
	Sample.RotatedWorldDelta = RotateVector(Sample.WorldDelta, MinimapMapData->MapRotationDegrees);

	Sample.RawUV = FVector2D(
		0.5f + Sample.RotatedWorldDelta.X / Sample.WorldSize.X,
		0.5f + Sample.RotatedWorldDelta.Y / Sample.WorldSize.Y);
	if (MinimapMapData->bInvertMapY)
	{
		Sample.RawUV.Y = 1.0f - Sample.RawUV.Y;
	}

	Sample.ClampedUV = FVector2D(
		FMath::Clamp(Sample.RawUV.X, 0.0f, 1.0f),
		FMath::Clamp(Sample.RawUV.Y, 0.0f, 1.0f));
	return Sample;
}

bool UCodexMinimapHUDWidget::TryBuildCitySampleWorldInfoMapCoordinateSample(const FVector2D& WorldLocation, FMapCoordinateSample& OutSample) const
{
	if (!CachedCitySampleWorldMapProjection.bIsValid)
	{
		return false;
	}

	const FIntPoint MapSize = CachedCitySampleWorldMapProjection.MapRect.Size();
	if (MapSize.X <= 0 || MapSize.Y <= 0)
	{
		return false;
	}

	FVector2D MapPosition = FVector2D::ZeroVector;
	const FVector ProjectedWorldLocation(WorldLocation.X, WorldLocation.Y, CachedPlayerWorldLocation.Z);
	FSceneView::ProjectWorldToScreen(
		ProjectedWorldLocation,
		CachedCitySampleWorldMapProjection.MapRect,
		CachedCitySampleWorldMapProjection.ViewProjectionMatrix,
		MapPosition);

	const FVector2D MapRectMin(CachedCitySampleWorldMapProjection.MapRect.Min);
	OutSample.WorldCenter = CachedCitySampleWorldMapProjection.WorldCenter;
	OutSample.WorldSize = FVector2D(
		FMath::Max(1.0f, CachedCitySampleWorldMapProjection.WorldSize.X),
		FMath::Max(1.0f, CachedCitySampleWorldMapProjection.WorldSize.Y));
	OutSample.WorldDelta = WorldLocation - OutSample.WorldCenter;
	OutSample.RotatedWorldDelta = OutSample.WorldDelta;
	OutSample.RawUV = FVector2D(
		(MapPosition.X - MapRectMin.X) / static_cast<float>(MapSize.X),
		(MapPosition.Y - MapRectMin.Y) / static_cast<float>(MapSize.Y));
	OutSample.ClampedUV = FVector2D(
		FMath::Clamp(OutSample.RawUV.X, 0.0f, 1.0f),
		FMath::Clamp(OutSample.RawUV.Y, 0.0f, 1.0f));
	OutSample.bUsedCitySampleWorldInfoProjection = true;
	return true;
}

void UCodexMinimapHUDWidget::RefreshCitySampleWorldInfoProjection()
{
	CachedCitySampleWorldMapProjection = FCitySampleWorldMapProjection();

	if (!MinimapMapData || !MinimapMapData->bUseCitySampleWorldInfoProjection || !GetWorld())
	{
		return;
	}

	const ACitySampleWorldInfo* WorldInfo = CachedCitySampleWorldInfo.Get();
	if (!WorldInfo)
	{
		WorldInfo = Cast<ACitySampleWorldInfo>(UGameplayStatics::GetActorOfClass(GetWorld(), ACitySampleWorldInfo::StaticClass()));
		CachedCitySampleWorldInfo = WorldInfo;
	}

	if (!WorldInfo)
	{
		return;
	}

	UBoxComponent* WorldMapBounds = WorldInfo->GetWorldMapBounds();
	USceneCaptureComponent2D* SceneCapture = WorldInfo->GetWorldMapSceneCapture();
	UTextureRenderTarget2D* TextureTarget = SceneCapture ? SceneCapture->TextureTarget : nullptr;
	if (!WorldMapBounds || !SceneCapture || !TextureTarget)
	{
		return;
	}

	const FVector BoundsCenter = WorldMapBounds->GetComponentLocation();
	const FVector BoundsExtent = WorldMapBounds->GetScaledBoxExtent();
	const FVector2D WorldSize(BoundsExtent.X * 2.0f, BoundsExtent.Y * 2.0f);
	const float MinimumBoundsSize = FMath::Max(0.0f, MinimapMapData->MinimumCitySampleWorldInfoBoundsSize);
	if (WorldSize.X < MinimumBoundsSize || WorldSize.Y < MinimumBoundsSize)
	{
		return;
	}

	const FIntPoint MapBaseSize(TextureTarget->SizeX / 2, TextureTarget->SizeY / 2);
	if (MapBaseSize.X <= 0 || MapBaseSize.Y <= 0)
	{
		return;
	}

	FMinimalViewInfo MapViewInfo;
	SceneCapture->GetCameraView(0.0f, MapViewInfo);

	TOptional<FMatrix> CustomProjectionMatrix;
	if (SceneCapture->bUseCustomProjectionMatrix)
	{
		CustomProjectionMatrix = SceneCapture->CustomProjectionMatrix;
	}

	FMatrix ViewMatrix;
	FMatrix ProjectionMatrix;
	FMatrix ViewProjectionMatrix;
	UGameplayStatics::CalculateViewProjectionMatricesFromMinimalView(
		MapViewInfo,
		CustomProjectionMatrix,
		ViewMatrix,
		ProjectionMatrix,
		ViewProjectionMatrix);

	if (ViewProjectionMatrix.ContainsNaN())
	{
		return;
	}

	CachedCitySampleWorldMapProjection.SceneCapture = SceneCapture;
	CachedCitySampleWorldMapProjection.TextureTarget = TextureTarget;
	CachedCitySampleWorldMapProjection.MapRect = FIntRect(-MapBaseSize.X, -MapBaseSize.Y, MapBaseSize.X, MapBaseSize.Y);
	CachedCitySampleWorldMapProjection.ViewProjectionMatrix = ViewProjectionMatrix;
	CachedCitySampleWorldMapProjection.WorldCenter = FVector2D(BoundsCenter.X, BoundsCenter.Y);
	CachedCitySampleWorldMapProjection.WorldSize = WorldSize;
	CachedCitySampleWorldMapProjection.bIsValid = true;
}

void UCodexMinimapHUDWidget::RefreshMinimapSurfaceMaterial()
{
	if (!MinimapMapData || !MinimapMapData->bUseMapSurfaceMaterial || !MinimapMapData->MapSurfaceMaterial)
	{
		MinimapSurfaceMaterialInstance = nullptr;
		CachedMinimapSurfaceMaterialParent.Reset();
		return;
	}

	const UTexture* MapTexture = GetActiveMapTexture();
	if (!MapTexture)
	{
		MinimapSurfaceMaterialInstance = nullptr;
		CachedMinimapSurfaceMaterialParent.Reset();
		return;
	}

	UMaterialInterface* ParentMaterial = MinimapMapData->MapSurfaceMaterial.Get();
	if (!MinimapSurfaceMaterialInstance || CachedMinimapSurfaceMaterialParent.Get() != ParentMaterial)
	{
		MinimapSurfaceMaterialInstance = UMaterialInstanceDynamic::Create(ParentMaterial, this);
		CachedMinimapSurfaceMaterialParent = ParentMaterial;
	}

	if (!MinimapSurfaceMaterialInstance)
	{
		return;
	}

	MinimapSurfaceMaterialInstance->SetTextureParameterValue(FName(TEXT("MapTexture")), const_cast<UTexture*>(MapTexture));
	MinimapSurfaceMaterialInstance->SetVectorParameterValue(FName(TEXT("Tint")), MinimapMapData->MapTint);
	MinimapSurfaceMaterialInstance->SetScalarParameterValue(FName(TEXT("Brightness")), MinimapMapData->MapBrightness);
	MinimapSurfaceMaterialInstance->SetScalarParameterValue(FName(TEXT("Opacity")), MinimapMapData->MapMaterialOpacity);
}

const UTexture* UCodexMinimapHUDWidget::GetActiveMapTexture() const
{
	if (MinimapMapData
		&& MinimapMapData->bUseCitySampleWorldInfoProjection
		&& MinimapMapData->bUseCitySampleWorldInfoMapTexture
		&& CachedCitySampleWorldMapProjection.bIsValid)
	{
		if (const UTextureRenderTarget2D* TextureTarget = CachedCitySampleWorldMapProjection.TextureTarget.Get())
		{
			return TextureTarget;
		}
	}

	return MinimapMapData ? MinimapMapData->MapTexture.Get() : nullptr;
}

UObject* UCodexMinimapHUDWidget::GetActiveMapResourceObject() const
{
	if (MinimapMapData
		&& MinimapMapData->bUseMapSurfaceMaterial
		&& MinimapSurfaceMaterialInstance
		&& GetActiveMapTexture())
	{
		return MinimapSurfaceMaterialInstance.Get();
	}

	return const_cast<UTexture*>(GetActiveMapTexture());
}

FVector2D UCodexMinimapHUDWidget::GetTextureResourceSize(const UTexture* Texture) const
{
	if (const UTexture2D* Texture2D = Cast<UTexture2D>(Texture))
	{
		return FVector2D(Texture2D->GetSizeX(), Texture2D->GetSizeY());
	}

	if (const UTextureRenderTarget2D* RenderTarget = Cast<UTextureRenderTarget2D>(Texture))
	{
		return FVector2D(RenderTarget->SizeX, RenderTarget->SizeY);
	}

	return FVector2D(1.0f, 1.0f);
}

FColor UCodexMinimapHUDWidget::BuildMapVertexColor(const float NormalizedRadius, const bool bHasMapResource) const
{
	const float ClampedRadius = FMath::Clamp(NormalizedRadius, 0.0f, 1.0f);
	const float EdgeFadeFraction = MinimapMapData ? FMath::Clamp(MinimapMapData->MapEdgeFadeFraction, 0.0f, 0.45f) : 0.0f;
	float EdgeAlpha = 1.0f;
	if (EdgeFadeFraction > KINDA_SMALL_NUMBER)
	{
		const float EdgeStart = 1.0f - EdgeFadeFraction;
		if (ClampedRadius > EdgeStart)
		{
			const float LinearAlpha = FMath::Clamp((1.0f - ClampedRadius) / EdgeFadeFraction, 0.0f, 1.0f);
			EdgeAlpha = LinearAlpha * LinearAlpha * (3.0f - 2.0f * LinearAlpha);
		}
	}

	if (!bHasMapResource)
	{
		FLinearColor Color = BackplateColor;
		Color.A *= EdgeAlpha;
		return Color.ToFColor(true);
	}

	const float VignetteStrength = MinimapMapData ? FMath::Clamp(MinimapMapData->MapVignetteStrength, 0.0f, 1.0f) : 0.0f;
	const float Vignette = FMath::Clamp(1.0f - VignetteStrength * ClampedRadius * ClampedRadius, 0.0f, 1.0f);
	return FLinearColor(Vignette, Vignette, Vignette, MapOpacity * EdgeAlpha).ToFColor(true);
}

FVector2D UCodexMinimapHUDWidget::RotateVector(const FVector2D& Vector, const float Degrees) const
{
	const float Radians = FMath::DegreesToRadians(Degrees);
	const float Cos = FMath::Cos(Radians);
	const float Sin = FMath::Sin(Radians);
	return FVector2D(Vector.X * Cos - Vector.Y * Sin, Vector.X * Sin + Vector.Y * Cos);
}

void UCodexMinimapHUDWidget::WriteDebugLogIfNeeded(const float DeltaTime)
{
	if (!bEnableDebugMinimapView || !bEnableDebugLogging)
	{
		DebugLogAccumulatedSeconds = 0.0f;
		bDebugLogStarted = false;
		return;
	}

	if (!bDebugLogStarted)
	{
		bDebugLogStarted = true;
		DebugLogAccumulatedSeconds = DebugLogIntervalSeconds;

		if (bClearDebugLogOnStart)
		{
			const FString Directory = FPaths::ProjectSavedDir() / TEXT("AI");
			FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Directory);
			const FString Header = FString::Printf(
				TEXT("=== Codex Minimap Debug Started %s ===%s"),
				*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
				LINE_TERMINATOR);
			FFileHelper::SaveStringToFile(Header, *GetDebugLogPath(), FFileHelper::EEncodingOptions::AutoDetect);
		}
	}

	DebugLogAccumulatedSeconds += DeltaTime;
	if (DebugLogAccumulatedSeconds < FMath::Max(0.05f, DebugLogIntervalSeconds))
	{
		return;
	}

	DebugLogAccumulatedSeconds = 0.0f;
	WriteDebugLogLine(BuildDebugLogLine(BuildMapCoordinateSample()));
}

void UCodexMinimapHUDWidget::WriteDebugLogLine(const FString& Line) const
{
	const FString Directory = FPaths::ProjectSavedDir() / TEXT("AI");
	FPlatformFileManager::Get().GetPlatformFile().CreateDirectoryTree(*Directory);

	FFileHelper::SaveStringToFile(
		Line + LINE_TERMINATOR,
		*GetDebugLogPath(),
		FFileHelper::EEncodingOptions::AutoDetect,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

FString UCodexMinimapHUDWidget::BuildDebugLogLine(const FMapCoordinateSample& Sample) const
{
	const UTexture* MapTexture = GetActiveMapTexture();
	TArray<FString> Issues;
	if (!MinimapMapData)
	{
		Issues.Add(TEXT("MissingMapData"));
	}
	if (MinimapMapData && !MapTexture)
	{
		Issues.Add(TEXT("MissingMapTexture"));
	}
	if (MinimapMapData && MinimapMapData->bUseCitySampleWorldInfoProjection && !CachedCitySampleWorldMapProjection.bIsValid)
	{
		Issues.Add(TEXT("CitySampleWorldInfoProjectionUnavailable"));
	}
	if (MinimapMapData && MinimapMapData->bUseCitySampleWorldInfoProjection && !Sample.bUsedCitySampleWorldInfoProjection)
	{
		Issues.Add(TEXT("CitySampleWorldInfoProjectionFallback"));
	}
	if (MinimapMapData && !MinimapMapData->bUseExplicitWorldBounds)
	{
		Issues.Add(TEXT("ExplicitBoundsOff"));
	}
	if (Sample.RawUV.X < 0.0f || Sample.RawUV.X > 1.0f || Sample.RawUV.Y < 0.0f || Sample.RawUV.Y > 1.0f)
	{
		Issues.Add(TEXT("PlayerOutsideMapBounds"));
	}
	if (bRotateMinimapWithCamera && bRotatePlayerArrow)
	{
		Issues.Add(TEXT("MapAndArrowBothRotating"));
	}
	if (Sample.WorldSize.X <= 1.0f || Sample.WorldSize.Y <= 1.0f)
	{
		Issues.Add(TEXT("InvalidWorldSize"));
	}

	const FString IssueText = Issues.Num() > 0 ? FString::Join(Issues, TEXT(",")) : TEXT("None");
	return FString::Printf(
		TEXT("[%s] Data=%s Texture=%s ProjectionSource=%s Player=(%.1f,%.1f,%.1f) Center=(%.1f,%.1f) Size=(%.1f,%.1f) WorldMin=(%.1f,%.1f) WorldMax=(%.1f,%.1f) Delta=(%.1f,%.1f) RotatedDelta=(%.1f,%.1f) RawUV=(%.5f,%.5f) ClampedUV=(%.5f,%.5f) MapRotation=%.1f InvertY=%s RotateMapWithCamera=%s RotateCompassWithCamera=%s RotateArrow=%s ArrowUsesCameraYaw=%s PawnYaw=%.1f CameraYaw=%.1f ViewWorldSizeScale=%.2f MapOpacity=%.2f Issues=%s"),
		*FDateTime::Now().ToString(TEXT("%H:%M:%S.%s")),
		MinimapMapData ? *MinimapMapData->GetPathName() : TEXT("None"),
		MapTexture ? *MapTexture->GetPathName() : TEXT("None"),
		Sample.bUsedCitySampleWorldInfoProjection ? TEXT("CitySampleWorldInfo") : TEXT("ManualDataAsset"),
		CachedPlayerWorldLocation.X,
		CachedPlayerWorldLocation.Y,
		CachedPlayerWorldLocation.Z,
		Sample.WorldCenter.X,
		Sample.WorldCenter.Y,
		Sample.WorldSize.X,
		Sample.WorldSize.Y,
		MinimapMapData ? MinimapMapData->WorldMin.X : 0.0f,
		MinimapMapData ? MinimapMapData->WorldMin.Y : 0.0f,
		MinimapMapData ? MinimapMapData->WorldMax.X : 0.0f,
		MinimapMapData ? MinimapMapData->WorldMax.Y : 0.0f,
		Sample.WorldDelta.X,
		Sample.WorldDelta.Y,
		Sample.RotatedWorldDelta.X,
		Sample.RotatedWorldDelta.Y,
		Sample.RawUV.X,
		Sample.RawUV.Y,
		Sample.ClampedUV.X,
		Sample.ClampedUV.Y,
		MinimapMapData ? MinimapMapData->MapRotationDegrees : 0.0f,
		MinimapMapData && MinimapMapData->bInvertMapY ? TEXT("true") : TEXT("false"),
		bRotateMinimapWithCamera ? TEXT("true") : TEXT("false"),
		bRotateCompassWithCamera ? TEXT("true") : TEXT("false"),
		bRotatePlayerArrow ? TEXT("true") : TEXT("false"),
		bPlayerArrowUsesCameraYaw ? TEXT("true") : TEXT("false"),
		CachedPawnYaw,
		CachedCameraYaw,
		ViewWorldSizeScale,
		MapOpacity,
		*IssueText);
}

FString UCodexMinimapHUDWidget::GetDebugLogPath() const
{
	return FPaths::ProjectSavedDir() / TEXT("AI") / TEXT("CodexMinimapDebug.log");
}

float UCodexMinimapHUDWidget::GetEffectiveMapDiameter() const
{
	return GetEffectiveMapDiameter(1.0f);
}

float UCodexMinimapHUDWidget::GetEffectiveMapDiameter(const float LayoutScale) const
{
	if (!bUseMapInsetFromCompass)
	{
		return FMath::Max(64.0f, MapDiameter) * LayoutScale;
	}

	const float Inset = FMath::Max(0.0f, MapInsetFromCompassOuter);
	return FMath::Max(64.0f, CompassDiameter - Inset * 2.0f) * LayoutScale;
}

float UCodexMinimapHUDWidget::GetCompassDrawRotation() const
{
	return bRotateCompassWithCamera
		? FMath::UnwindDegrees(-CachedCameraYaw + CompassRotationOffsetDegrees)
		: CompassRotationOffsetDegrees;
}

float UCodexMinimapHUDWidget::GetMapDrawRotation() const
{
	return bRotateMinimapWithCamera ? CachedCameraYaw : 0.0f;
}

float UCodexMinimapHUDWidget::GetPlayerArrowDrawRotation() const
{
	if (!bRotatePlayerArrow)
	{
		return PlayerArrowRotationOffsetDegrees;
	}

	const float SourceYaw = bPlayerArrowUsesCameraYaw ? CachedCameraYaw : CachedPawnYaw;
	const float MapRotationCompensation = bRotateMinimapWithCamera ? -CachedCameraYaw : 0.0f;
	return FMath::UnwindDegrees(SourceYaw + MapRotationCompensation + PlayerArrowRotationOffsetDegrees);
}
