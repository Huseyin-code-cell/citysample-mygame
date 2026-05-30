#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexWeaponHUDWidget.generated.h"

class AActor;
class APlayerController;
class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UHorizontalBoxSlot;
class UImage;
class UOverlay;
class USizeBox;
class UTexture2D;
class UVerticalBox;
class UVerticalBoxSlot;
class UCodexWeaponHUDDataAsset;
class UCodexRollingNumberWidget;
class UWeaponDefinition;
class UWeaponInventoryComponent;

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexWeaponHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexWeaponHUDWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Weapon")
	void SetWeaponHUDData(UCodexWeaponHUDDataAsset* InWeaponHUDData);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Weapon")
	void RefreshFromCurrentPawn(bool bAnimate = false);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UFUNCTION()
	void HandleActiveWeaponChanged(UWeaponDefinition* OldWeapon, UWeaponDefinition* NewWeapon, int32 NewActiveSlotIndex);

	UFUNCTION()
	void HandleWeaponAmmoChanged(UWeaponDefinition* Weapon, int32 CurrentMagazineAmmo, int32 ReserveAmmo);

	void BuildWidgetTree();
	void BindToInventory(UWeaponInventoryComponent* NewInventory);
	void UnbindFromInventory();
	void RefreshFromInventory(bool bAnimate);
	void ApplyWeaponEntry(UWeaponDefinition* ActiveWeapon, int32 ActiveSlotIndex, int32 MagazineAmmo, int32 ReserveAmmo, bool bAnimate);
	void ApplyPanelBrush(UImage* TargetImage) const;
	void ApplyContentRow(UImage* InIconImage, UVerticalBox* InAmmoBox, UCodexRollingNumberWidget* InAmmoNumberWidget, UTexture2D* InIcon, const FLinearColor& InIconTint, const FLinearColor& InAmmoTint, int32 MagazineAmmo, int32 ReserveAmmo, bool bShowAmmo, bool bShowReserveAmmo, bool bAnimateNumber) const;
	void ConfigureAmmoNumberWidget(UCodexRollingNumberWidget* InAmmoNumberWidget) const;
	void ApplyAmmoNumberSlotLayout(UVerticalBoxSlot* InAmmoSlot) const;
	void ConfigureContentRow(UHorizontalBoxSlot* InIconBoxSlot, bool bShowAmmo) const;
	void StartContentSlide(int32 InSlideDirection, UTexture2D* PreviousIcon, const FLinearColor& PreviousIconTint, const FLinearColor& PreviousAmmoTint, int32 PreviousMagazineAmmo, int32 PreviousReserveAmmo, bool bPreviousShowAmmo, bool bPreviousShowReserveAmmo);
	void UpdateContentSlide(float DeltaTime);
	void SetTargetAmmoMeterFromCurrentAmmo(bool bSnapToTarget);
	void UpdateVisuals(float DeltaTime);
	FLinearColor GetAmmoMeterColor(float AmmoRatio) const;
	int32 DetermineWeaponSlideDirection(int32 PreviousSlotIndex, int32 NewSlotIndex) const;
	UWeaponInventoryComponent* ResolveCurrentInventory() const;

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Data", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCodexWeaponHUDDataAsset> WeaponHUDData = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D ScreenPosition = FVector2D(-48.0f, -42.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ScreenAlignment = FVector2D(1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "80.0", ForceUnits = "px"))
	float PanelWidth = 300.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "80.0", ForceUnits = "px"))
	float UnarmedPanelWidth = 150.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "54.0", ForceUnits = "px"))
	float PanelHeight = 104.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "24.0", ForceUnits = "px"))
	float IconSize = 76.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true"))
	FMargin ContentPadding = FMargin(26.0f, 15.0f, 24.0f, 20.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Layout", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float IconAmmoGap = 22.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D AmmoMainGlyphSize = FVector2D(27.0f, 40.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D AmmoSuffixGlyphSize = FVector2D(18.0f, 29.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	float AmmoGlyphSpacing = -2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float AmmoSpaceGlyphWidth = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float AmmoGlyphVerticalPadding = 7.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float AmmoRollDistance = 28.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true"))
	FMargin AmmoNumberPadding = FMargin(0.0f, 3.0f, 0.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float AmmoNumberRightInset = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true", ForceUnits = "px"))
	FVector2D AmmoNumberRenderOffset = FVector2D(0.0f, 2.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Ammo Number", meta = (AllowPrivateAccess = "true"))
	FVector2D AmmoNumberRenderScale = FVector2D(1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor PanelColor = FLinearColor(0.015f, 0.017f, 0.019f, 0.58f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor AccentColor = FLinearColor(1.0f, 0.78f, 0.42f, 0.92f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> PanelBackgroundTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float IconFadeSpeed = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float IconScaleSpeed = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float FlashFadeSpeed = 5.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AmmoMeterInterpSpeed = 14.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AmmoMeterEmptyPulseFadeSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "px"))
	float ContentSlideDistance = 96.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Weapon|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ContentSlideInterpSpeed = 18.0f;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PanelBorder = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> PanelSizeBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PanelBackgroundImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PanelFlashImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> ContentSlideOverlay = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> ContentBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> OutgoingContentBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> IconBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> WeaponIconImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> OutgoingIconBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> OutgoingWeaponIconImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> AmmoBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexRollingNumberWidget> AmmoNumberWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> OutgoingAmmoBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexRollingNumberWidget> OutgoingAmmoNumberWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> AccentTrackLine = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> AccentLine = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> AccentGlowLine = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> IconBoxSlot = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> AmmoBoxSlot = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> OutgoingIconBoxSlot = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBoxSlot> OutgoingAmmoBoxSlot = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponInventoryComponent> BoundInventory = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CurrentIcon = nullptr;

	FLinearColor CurrentIconTint = FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);
	FLinearColor CurrentAmmoTint = FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);
	int32 CurrentSlotIndex = INDEX_NONE;
	int32 CurrentMagazineAmmo = 0;
	int32 CurrentReserveAmmo = 0;
	int32 CurrentMagazineCapacity = 0;
	bool bCurrentShowAmmo = false;
	bool bCurrentShowReserveAmmo = true;
	float TargetAmmoMeterRatio = 0.0f;
	float DisplayedAmmoMeterRatio = 0.0f;
	float AmmoMeterEmptyPulseAlpha = 0.0f;
	float ContentSlideAlpha = 1.0f;
	int32 ContentSlideDirection = 0;
	bool bContentSlideActive = false;
	float IconAlpha = 1.0f;
	float IconScale = 1.0f;
	float FlashAlpha = 0.0f;
};
