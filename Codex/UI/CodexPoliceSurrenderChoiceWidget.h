#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexPoliceSurrenderChoiceWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;
class APlayerController;

UENUM(BlueprintType)
enum class ECodexPoliceSurrenderChoice : uint8
{
	Surrender UMETA(DisplayName = "Surrender"),
	Resist UMETA(DisplayName = "Resist")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FPoliceSurrenderChoiceResolvedSignature,
	ECodexPoliceSurrenderChoice,
	Choice,
	bool,
	bTimedOut);

UCLASS(Blueprintable, BlueprintType)
class CITYSAMPLE_API UCodexPoliceSurrenderChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCodexPoliceSurrenderChoiceWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	void StartPrompt(float DurationRealSeconds);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	void StopPrompt();

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	void SetSelectedChoice(ECodexPoliceSurrenderChoice NewChoice, bool bPlayPop = true);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	void ConfirmSelectedChoice();

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Police Surrender")
	bool IsPromptActive() const { return bPromptActive; }

	UPROPERTY(BlueprintAssignable, Category = "Codex|HUD|Police Surrender")
	FPoliceSurrenderChoiceResolvedSignature OnChoiceResolved;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	void BuildWidgetTree();
	void ApplyTextureBrush(UImage* Image, UTexture2D* Texture, const FVector2D& ImageSize) const;
	void ApplyPromptInputMode();
	void RestorePromptInputMode();
	void UpdateVisualState(float RealDeltaSeconds);
	void UpdateCountdownText();
	float GetRemainingRealSeconds() const;
	bool ResolvePointerChoice(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, ECodexPoliceSurrenderChoice& OutChoice) const;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RootCanvas = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PanelImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> LeftGlowImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> RightGlowImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> SurrenderIconImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> ResistIconImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UImage> TimerRingImage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountdownText = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Texture", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> PanelTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Texture", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> ChoiceGlowTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Texture", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> SurrenderIconTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Texture", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> ResistIconTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Texture", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTexture2D> TimerRingTexture = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D PanelSize = FVector2D(900.0f, 300.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ChoiceGlowSize = FVector2D(360.0f, 230.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D IconSize = FVector2D(158.0f, 158.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D TimerSize = FVector2D(112.0f, 112.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D PanelPosition = FVector2D::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D SurrenderGlowPosition = FVector2D(-235.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ResistGlowPosition = FVector2D(235.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D SurrenderIconPosition = FVector2D(-235.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D ResistIconPosition = FVector2D(235.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D TimerPosition = FVector2D::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true"))
	FVector2D CountdownPosition = FVector2D(0.0f, -3.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Layout", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float ChoiceHitPadding = 56.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float SelectionInterpSpeed = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float SelectedIconScale = 1.16f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float PopDecaySpeed = 5.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Input", meta = (AllowPrivateAccess = "true", ClampMin = "0.05", ClampMax = "1.0"))
	float AnalogSelectionThreshold = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Input", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float AnalogSelectionRepeatRealSeconds = 0.18f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor SurrenderGlowColor = FLinearColor(0.34f, 0.72f, 1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true"))
	FLinearColor ResistGlowColor = FLinearColor(1.0f, 0.22f, 0.08f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float SelectedGlowAlpha = 0.88f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float IdleGlowAlpha = 0.16f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float IdleIconAlpha = 0.62f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|HUD|Police Surrender|Visual", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float SelectedIconAlpha = 1.0f;

	ECodexPoliceSurrenderChoice SelectedChoice = ECodexPoliceSurrenderChoice::Surrender;
	bool bPromptActive = false;
	bool bPromptInputModeApplied = false;
	bool bPreviousShowMouseCursor = false;
	bool bPreviousEnableClickEvents = false;
	bool bPreviousEnableMouseOverEvents = false;
	double PromptStartRealSeconds = 0.0;
	double LastTickRealSeconds = 0.0;
	float PromptDurationRealSeconds = 5.0f;
	float LeftSelectionAlpha = 1.0f;
	float RightSelectionAlpha = 0.0f;
	float LeftPopAlpha = 0.0f;
	float RightPopAlpha = 0.0f;
	int32 LastDisplayedCountdown = 5;
	double LastAnalogSelectionRealSeconds = -1000000.0;
	TWeakObjectPtr<APlayerController> PromptInputOwner;
};
