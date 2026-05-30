#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"

#include "CodexDroneThreatIndicatorWidget.generated.h"

class UCanvasPanel;
class UTexture2D;

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexDroneThreatIndicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexDroneThreatIndicatorWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Drone")
	void SetObservedDrone(AActor* InDrone);

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Drone")
	AActor* GetObservedDrone() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Drone")
	float GetDisplayedChargeAlpha() const
	{
		return DisplayedChargeAlpha;
	}

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Drone")
	FVector2D GetIndicatorCenter() const
	{
		return DisplayedAnchorPosition;
	}

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Drone")
	FVector2D GetIndicatorPosition() const
	{
		return DisplayedIndicatorPosition;
	}

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Codex|HUD|Drone", meta = (DisplayName = "On Drone Threat Indicator Updated"))
	void BP_OnDroneThreatIndicatorUpdated(
		AActor* DroneActor,
		float ChargeAlpha,
		FVector2D AnchorPosition,
		FVector2D IndicatorPosition);

private:
	void BuildWidgetTree();
	AActor* ResolveObservedDrone() const;
	FVector2D ResolveLocalSize(const FGeometry& MyGeometry) const;
	FVector2D ResolveAnchorPosition(const FVector2D& LocalSize) const;
	bool ResolveDroneDirection(AActor& DroneActor, const FVector2D& AnchorPosition, FVector2D& OutDirection) const;
	float GetIndicatorAngleDegrees() const;
	FLinearColor ResolveStateColor(float ChargeAlpha) const;
	UTexture2D* ResolveStateTexture(float ChargeAlpha) const;
	void DrawTexture(
		const FGeometry& AllottedGeometry,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		UTexture2D* Texture,
		const FVector2D& Center,
		const FVector2D& Size,
		const FLinearColor& Tint,
		float RotationDegrees = 0.0f) const;
	void DrawLine(
		const FGeometry& AllottedGeometry,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FVector2D& Start,
		const FVector2D& End,
		const FLinearColor& Color,
		float Thickness) const;
	void DrawChargeArc(
		const FGeometry& AllottedGeometry,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FVector2D& Center,
		float Radius,
		float ChargeAlpha,
		const FLinearColor& Color,
		float Thickness) const;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Behavior", meta = (AllowPrivateAccess = "true"))
	bool bAutoResolveDispatchDrone = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Behavior", meta = (AllowPrivateAccess = "true"))
	bool bHideWhenDroneDisabled = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "16.0", ForceUnits = "px"))
	float IndicatorRadius = 138.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.05", ClampMax = "0.95"))
	float MaxViewportRadiusRatio = 0.28f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true"))
	FVector PawnAnchorWorldOffset = FVector(0.0f, 0.0f, 102.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true"))
	FVector DroneAnchorWorldOffset = FVector(0.0f, 0.0f, 35.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float AnchorScreenClampPadding = 88.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "16.0", ForceUnits = "px"))
	float StateTextureSize = 94.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "16.0", ForceUnits = "px"))
	float RingTextureSize = 82.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "8.0", ForceUnits = "px"))
	float IconTextureSize = 34.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "8.0", ForceUnits = "px"))
	float DirectionPipTextureSize = 34.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float DirectionPipOffset = 45.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "16.0", ForceUnits = "px"))
	float PulseTextureSize = 126.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> DirectionPipTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> DroneIconTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> PulseAuraTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> RingFillMaskTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> RingTrackTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> StateCalmTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> StateChargeTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> StateFireWarningTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Color", meta = (AllowPrivateAccess = "true"))
	FLinearColor CalmColor = FLinearColor(0.50f, 0.93f, 1.0f, 0.92f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Color", meta = (AllowPrivateAccess = "true"))
	FLinearColor ChargeColor = FLinearColor(1.0f, 0.78f, 0.23f, 0.98f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Color", meta = (AllowPrivateAccess = "true"))
	FLinearColor FireWarningColor = FLinearColor(1.0f, 0.16f, 0.08f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Color", meta = (AllowPrivateAccess = "true"))
	FLinearColor TetherColor = FLinearColor(0.42f, 0.88f, 1.0f, 0.26f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float VisibilityInterpSpeed = 9.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float PositionInterpSpeed = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float DirectionInterpSpeed = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ChargeInterpSpeed = 13.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float FireWarningChargeThreshold = 0.82f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Drone|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float PulseSpeed = 4.8f;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> ManualObservedDrone;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CachedObservedDrone;

	FVector2D DisplayedAnchorPosition = FVector2D::ZeroVector;
	FVector2D DisplayedIndicatorPosition = FVector2D::ZeroVector;
	FVector2D DisplayedDirection = FVector2D(0.0f, -1.0f);
	float DisplayedAlpha = 0.0f;
	float DisplayedChargeAlpha = 0.0f;
	float RunningTimeSeconds = 0.0f;
	bool bHasResolvedLayout = false;
};
