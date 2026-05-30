#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexWantedStarsWidget.generated.h"

class UCanvasPanel;
class UHorizontalBox;
class UImage;
class USizeBox;
class UTexture2D;

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexWantedStarsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexWantedStarsWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Wanted")
	void SetWantedLevel(int32 NewWantedLevel, bool bAnimate = true);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void HandleWantedLevelChanged(int32 NewWantedLevel, int32 PreviousWantedLevel);

	void BuildWidgetTree();
	void RefreshStars(float DeltaTime);
	void ApplyImmediateState();
	void EnsureAnimationArrays();

private:
	static constexpr int32 MaxWantedStars = 5;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> StarsBox = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USizeBox>> StarContainers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> StarOutlineImages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> StarFilledImages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> FilledStarTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> OutlineStarTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "8.0", ForceUnits = "px"))
	float StarPixelSize = 34.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float StarSpacing = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ScreenPosition = FVector2D(-42.0f, 38.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ScreenAlignment = FVector2D(1.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float RootInterpSpeed = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float FillInterpSpeed = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ScaleInterpSpeed = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Wanted|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float FlashFadeSpeed = 5.5f;

	UPROPERTY(Transient)
	TArray<float> FilledAlphas;

	UPROPERTY(Transient)
	TArray<float> StarScales;

	UPROPERTY(Transient)
	TArray<float> FlashAlphas;

	int32 WantedLevel = 0;
	float RootAlpha = 0.0f;
	float TargetRootAlpha = 0.0f;
};
