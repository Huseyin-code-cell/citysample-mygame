#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexRollingNumberWidget.generated.h"

class UHorizontalBox;
class UImage;
class UOverlay;
class USizeBox;
class UTexture2D;

USTRUCT()
struct FCodexRollingGlyphSlot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> SizeBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> Overlay = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> CurrentImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> OutgoingImage = nullptr;

	TCHAR CurrentCharacter = TEXT('\0');
	TCHAR OutgoingCharacter = TEXT('\0');
	bool bSuffixGlyph = false;
	bool bRolling = false;
	float RollAlpha = 1.0f;
	int32 RollDirection = 0;
};

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexRollingNumberWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexRollingNumberWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Numbers")
	void SetNumberText(const FString& MainText, const FString& SuffixText, bool bAnimate);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Numbers")
	void SetAmmoValue(int32 MagazineAmmo, int32 ReserveAmmo, bool bShowReserveAmmo, bool bAnimate);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Numbers")
	void SetNumberTint(FLinearColor InMainTint);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Numbers")
	void ConfigureNumberLayout(FVector2D InMainGlyphSize, FVector2D InSuffixGlyphSize, float InGlyphSpacing, float InSpaceGlyphWidth, float InRollDistance, float InGlyphVerticalPadding);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Numbers")
	void ResetNumberAnimation();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildWidgetTree();
	void ApplyNumberText(const FString& MainText, const FString& SuffixText, bool bAnimate, int32 RollDirection);
	void ApplyQueuedAmmoValue(int32 MagazineAmmo, int32 ReserveAmmo, bool bShowReserveAmmo, bool bAnimate);
	void PumpQueuedAmmoStep();
	void EnsureGlyphSlotCount(int32 RequiredCount);
	void RebuildGlyphSlots(int32 RequiredCount);
	void UpdateGlyphSlotStyle(FCodexRollingGlyphSlot& GlyphSlot, bool bSuffixGlyph);
	void SetGlyphCharacter(FCodexRollingGlyphSlot& GlyphSlot, TCHAR NewCharacter, bool bAnimate, int32 RollDirection);
	void SetGlyphBrush(UImage* TargetImage, TCHAR Character, bool bSuffixGlyph) const;
	void UpdateGlyphAnimation(FCodexRollingGlyphSlot& GlyphSlot, float DeltaTime);
	bool IsGlyphSupported(TCHAR Character) const;
	int32 GetGlyphIndex(TCHAR Character) const;
	float GetGlyphSlotWidth(TCHAR Character, bool bSuffixGlyph) const;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Atlas", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> DigitAtlasTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Atlas", meta = (AllowPrivateAccess = "true"))
	FString GlyphCharacters = TEXT("0123456789/$,.");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D MainGlyphSize = FVector2D(26.0f, 42.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D SuffixGlyphSize = FVector2D(17.0f, 30.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float GlyphSpacing = -2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float SpaceGlyphWidth = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float GlyphVerticalPadding = 6.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float RollDistance = 30.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float RollInterpSpeed = 22.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 MaxQueuedAmmoSteps = 12;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor MainTint = FLinearColor(0.96f, 0.94f, 0.88f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Numbers|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor SuffixTint = FLinearColor(0.96f, 0.94f, 0.88f, 0.68f);

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> RootBox = nullptr;

	UPROPERTY(Transient)
	TArray<FCodexRollingGlyphSlot> GlyphSlots;

	TArray<int32> PendingAmmoSteps;
	int32 PendingReserveAmmo = 0;
	bool bPendingShowReserveAmmo = true;
	bool bHasMagazineValue = false;
	int32 LastMagazineValue = 0;
	int32 LastReserveValue = 0;
	bool bLastShowReserveAmmo = true;
};
