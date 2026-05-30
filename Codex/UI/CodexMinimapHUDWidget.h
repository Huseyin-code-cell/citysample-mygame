#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "CodexMinimapHUDWidget.generated.h"

class ACitySampleWorldInfo;
class APlayerCameraManager;
class AMyGASPCharacter;
class UCanvasPanel;
class UCodexMinimapMapDataAsset;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneCaptureComponent2D;
class UTexture;
class UTexture2D;
class UTextureRenderTarget2D;

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexMinimapHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexMinimapHUDWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Minimap")
	void SetMinimapMapData(UCodexMinimapMapDataAsset* InMapData);

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap")
	bool HasMinimapMapData() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

private:
	struct FMapCoordinateSample
	{
		FVector2D WorldCenter = FVector2D::ZeroVector;
		FVector2D WorldSize = FVector2D(1.0f, 1.0f);
		FVector2D WorldDelta = FVector2D::ZeroVector;
		FVector2D RotatedWorldDelta = FVector2D::ZeroVector;
		FVector2D RawUV = FVector2D(0.5f, 0.5f);
		FVector2D ClampedUV = FVector2D(0.5f, 0.5f);
		bool bUsedCitySampleWorldInfoProjection = false;
	};

	struct FCitySampleWorldMapProjection
	{
		TWeakObjectPtr<USceneCaptureComponent2D> SceneCapture;
		TWeakObjectPtr<UTextureRenderTarget2D> TextureTarget;
		FIntRect MapRect = FIntRect(0, 0, 0, 0);
		FMatrix ViewProjectionMatrix = FMatrix::Identity;
		FVector2D WorldCenter = FVector2D::ZeroVector;
		FVector2D WorldSize = FVector2D::ZeroVector;
		bool bIsValid = false;
	};

	struct FIntegratedHudLayout
	{
		FVector2D HudTexturePosition = FVector2D::ZeroVector;
		FVector2D HudTextureSize = FVector2D::ZeroVector;
		FVector2D MinimapTopLeft = FVector2D::ZeroVector;
		FVector2D MinimapCenter = FVector2D::ZeroVector;
		FVector2D HealthPanelPosition = FVector2D::ZeroVector;
		FVector2D HealthPanelSize = FVector2D::ZeroVector;
		float Scale = 1.0f;
		float TextureScale = 1.0f;
	};

	void BuildWidgetTree();
	void BindToHealthSource(AMyGASPCharacter* NewHealthSource);
	void UnbindFromHealthSource();
	void ApplyHealthSample(float NewHealth, float NewMaxHealth);
	void UpdateHealthVisuals(float DeltaTime);
	void UpdateHealthHudAlpha(float DeltaTime);
	UFUNCTION()
	void HandleHealthChanged(float NewHealth, float NewMaxHealth);
	void SnapHealthVisualsToTarget();
	AMyGASPCharacter* ResolveHealthSource() const;
	float GetHealthPercentForHudFade() const;
	FLinearColor ApplyHealthHudAlpha(const FLinearColor& Color, float AlphaMultiplier) const;
	FIntegratedHudLayout CalculateIntegratedLayout(const FVector2D& ViewportSize) const;
	float CalculateIntegratedScale(const FVector2D& ViewportSize) const;
	void DrawIntegratedHudTextureFrame(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FIntegratedHudLayout& Layout, float HealthHudAlpha) const;
	void DrawIntegratedHealthPanel(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FIntegratedHudLayout& Layout, bool bCritical, float CriticalPulse, float HealthHudAlpha) const;
	void DrawHealthDepletionOverlay(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FIntegratedHudLayout& Layout, bool bCritical, float CriticalPulse, float HealthHudAlpha) const;
	void DrawHealthSegment(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Position, const FVector2D& Size, float FillAlpha, const FLinearColor& Color) const;
	void DrawMapDisc(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Center, float LayoutScale) const;
	void DrawDebugMinimap(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
	void DrawCompass(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Center, float LayoutScale) const;
	void DrawPlayerArrow(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Center, float LayoutScale) const;
	void DrawRotatedTexture(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, UTexture2D* Texture, const FVector2D& Center, const FVector2D& Size, float RotationDegrees, const FLinearColor& Tint) const;
	void DrawRingBand(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Center, float InnerRadius, float OuterRadius, const FLinearColor& InnerColor, const FLinearColor& OuterColor, int32 SegmentCount) const;
	void DrawCircleLine(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Center, float Radius, const FLinearColor& Color, float Thickness, int32 SegmentCount) const;
	void DrawLine(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Start, const FVector2D& End, const FLinearColor& Color, float Thickness) const;
	void DrawBox(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Color) const;
	void DrawTexture(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, UTexture2D* Texture, const FVector2D& Position, const FVector2D& Size, const FLinearColor& Tint = FLinearColor::White) const;
	void DrawTextureRegion(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, UTexture2D* Texture, const FVector2D& Position, const FVector2D& Size, const FVector2D& UVMin, const FVector2D& UVMax, const FLinearColor& Tint = FLinearColor::White) const;
	void DrawSolidTriangle(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Color) const;
	void DrawSolidPolygon(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const TArray<FVector2D>& Points, const FLinearColor& Color) const;
	FVector2D GetHudCenter(const FVector2D& ViewportSize) const;
	FVector2D GetPlayerMapUV() const;
	FMapCoordinateSample BuildMapCoordinateSample() const;
	FMapCoordinateSample BuildMapCoordinateSampleForWorldLocation(const FVector2D& WorldLocation) const;
	bool TryBuildCitySampleWorldInfoMapCoordinateSample(const FVector2D& WorldLocation, FMapCoordinateSample& OutSample) const;
	void RefreshCitySampleWorldInfoProjection();
	void RefreshMinimapSurfaceMaterial();
	const UTexture* GetActiveMapTexture() const;
	UObject* GetActiveMapResourceObject() const;
	FVector2D GetTextureResourceSize(const UTexture* Texture) const;
	FColor BuildMapVertexColor(float NormalizedRadius, bool bHasMapResource) const;
	FVector2D RotateVector(const FVector2D& Vector, float Degrees) const;
	void WriteDebugLogIfNeeded(float DeltaTime);
	void WriteDebugLogLine(const FString& Line) const;
	FString BuildDebugLogLine(const FMapCoordinateSample& Sample) const;
	FString GetDebugLogPath() const;
	float GetEffectiveMapDiameter() const;
	float GetEffectiveMapDiameter(float LayoutScale) const;
	float GetCompassDrawRotation() const;
	float GetMapDrawRotation() const;
	float GetPlayerArrowDrawRotation() const;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Data", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCodexMinimapMapDataAsset> MinimapMapData = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D ScreenOffsetFromBottomLeft = FVector2D(42.0f, 42.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D IntegratedHudTextureReferenceSize = FVector2D(1930.0f, 680.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D IntegratedHudCompassCenter = FVector2D(365.0f, 330.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "px"))
	float IntegratedHudCompassReferenceDiameter = 676.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D IntegratedHudHealthNumberCenter = FVector2D(768.0f, 390.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float IntegratedHudHealthFrameFadeStartX = 668.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "8.0", ClampMax = "96.0", ForceUnits = "px"))
	float HealthNumberFontSize = 24.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D HealthPanelOffsetFromMinimapTopLeft = FVector2D(184.0f, 132.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "24.0", ForceUnits = "px"))
	FVector2D HealthPanelReferenceSize = FVector2D(560.0f, 82.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float RightSafePadding = 24.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.25", ClampMax = "1.0"))
	float MinimumIntegratedScale = 0.48f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "80.0", ForceUnits = "px"))
	float CompassDiameter = 214.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "64.0", ForceUnits = "px"))
	float MapDiameter = 166.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true"))
	bool bUseMapInsetFromCompass = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float MapInsetFromCompassOuter = 22.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	FVector2D MapDiscVisualScale = FVector2D(1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float CompassTextRadius = 96.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float TickInnerRadius = 91.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float TickOuterRadius = 103.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Map", meta = (AllowPrivateAccess = "true"))
	bool bRotateMinimapWithCamera = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Map", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	float MapOpacity = 0.92f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Map", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	float ViewWorldSizeScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true"))
	bool bRotateCompassWithCamera = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true", ForceUnits = "deg"))
	float CompassRotationOffsetDegrees = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true"))
	FSlateFontInfo CompassFont;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> CompassRingTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float CompassRingTextureSizeOffset = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	FVector2D CompassRingTextureVisualScale = FVector2D(1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D CompassRingTextureOffset = FVector2D::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Compass", meta = (AllowPrivateAccess = "true"))
	bool bDrawCompassTextLabels = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Player", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> PlayerArrowTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Textures", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> IntegratedHudBackplateTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Textures", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> IntegratedHudHealthEmptySegmentTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Textures", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> IntegratedHudHealthEmptyOverlayTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Textures", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> IntegratedHudHealthPulseOverlayTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor BackplateColor = FLinearColor(0.015f, 0.017f, 0.019f, 0.56f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor RingColor = FLinearColor(0.86f, 0.84f, 0.76f, 0.74f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor RingSoftColor = FLinearColor(0.86f, 0.84f, 0.76f, 0.22f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor CompassBandColor = FLinearColor(0.10f, 0.105f, 0.105f, 0.42f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor CompassBandOuterColor = FLinearColor(0.86f, 0.84f, 0.76f, 0.18f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor NorthTextColor = FLinearColor(1.0f, 0.94f, 0.78f, 0.96f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor CompassTextColor = FLinearColor(0.92f, 0.90f, 0.82f, 0.58f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor PlayerArrowColor = FLinearColor(0.46f, 0.93f, 1.0f, 0.94f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Visual", meta = (AllowPrivateAccess = "true", ClampMin = "4.0", ForceUnits = "px"))
	float PlayerArrowSize = 21.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthPanelColor = FLinearColor(0.025f, 0.024f, 0.020f, 0.82f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthPanelBorderColor = FLinearColor(0.75f, 0.67f, 0.48f, 0.84f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthFillColor = FLinearColor(0.88f, 0.10f, 0.08f, 0.96f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthCriticalColor = FLinearColor(1.0f, 0.24f, 0.10f, 0.98f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor CriticalBarPulseColor = FLinearColor(1.0f, 0.42f, 0.16f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthDelayedDamageColor = FLinearColor(0.34f, 0.035f, 0.028f, 0.62f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true"))
	FLinearColor HealthTextColor = FLinearColor(0.96f, 0.90f, 0.76f, 0.96f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float CriticalHealthThreshold = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float HealthInterpSpeed = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float DelayedHealthInterpSpeed = 3.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "s"))
	float DelayedHealthHoldSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float NumericHealthInterpSpeed = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float CriticalPulseSpeed = 0.85f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Health", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "0.35"))
	float CriticalBarPulseAlpha = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health|Fade", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float FullHealthHudAlpha = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health|Fade", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float IdleHealthHudAlpha = 0.32f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health|Fade", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float HealthHudFadeHealthThreshold = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health|Fade", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "s"))
	float HealthHudIdleDelaySeconds = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Codex|HUD|Minimap|Health|Fade", meta = (AllowPrivateAccess = "true", ClampMin = "0.01"))
	float HealthHudFadeInterpSpeed = 5.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Player", meta = (AllowPrivateAccess = "true"))
	bool bRotatePlayerArrow = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Player", meta = (AllowPrivateAccess = "true"))
	bool bPlayerArrowUsesCameraYaw = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Player", meta = (AllowPrivateAccess = "true", ForceUnits = "deg"))
	float PlayerArrowRotationOffsetDegrees = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Player", meta = (AllowPrivateAccess = "true", ClampMin = "0.25"))
	float PlayerArrowTextureScale = 2.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Quality", meta = (AllowPrivateAccess = "true", ClampMin = "24", ClampMax = "160"))
	int32 CircleSegments = 96;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true"))
	bool bEnableDebugMinimapView = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true"))
	bool bEnableDebugLogging = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true"))
	bool bClearDebugLogOnStart = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true"))
	bool bDrawDebugTextOverlay = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "96.0", ForceUnits = "px"))
	float DebugMapSize = 420.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "px"))
	float DebugPlayerDotRadius = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "0.05", ForceUnits = "s"))
	float DebugLogIntervalSeconds = 0.25f;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MinimapSurfaceMaterialInstance = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AMyGASPCharacter> BoundHealthSource = nullptr;

	FVector CachedPlayerWorldLocation = FVector::ZeroVector;
	float CachedPawnYaw = 0.0f;
	float CachedCameraYaw = 0.0f;
	float DebugLogAccumulatedSeconds = 0.0f;
	bool bDebugLogStarted = false;
	TWeakObjectPtr<const ACitySampleWorldInfo> CachedCitySampleWorldInfo;
	TWeakObjectPtr<const UMaterialInterface> CachedMinimapSurfaceMaterialParent;
	FCitySampleWorldMapProjection CachedCitySampleWorldMapProjection;
	float TargetHealth = 100.0f;
	float TargetMaxHealth = 100.0f;
	float DisplayedHealth = 100.0f;
	float DelayedHealth = 100.0f;
	float NumericHealth = 100.0f;
	float HealthRunningTime = 0.0f;
	float DelayedHealthHoldRemaining = 0.0f;
	float CurrentHealthHudAlpha = 1.0f;
	float SecondsSinceLastHealthDamage = 0.0f;
	bool bHasValidHealthSample = false;
};
