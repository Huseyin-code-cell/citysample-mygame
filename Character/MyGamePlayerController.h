#pragma once

#include "CoreMinimal.h"
#include "Game/CitySamplePlayerController.h"
#include "InputActionValue.h"
#include "MyGame/Codex/UI/CodexPoliceSurrenderChoiceWidget.h"
#include "MyGamePlayerController.generated.h"

class AMyGASPCharacter;
class ACameraActor;
class UBaseBuildingHUDWidget;
class UBaseBuildingPlacementComponent;
class UBaseProductionControlWidget;
class UCodexDroneThreatIndicatorWidget;
class UCodexMinimapHUDWidget;
class UCodexMinimapMapDataAsset;
class UCodexWantedStarsWidget;
class UCodexWeaponHUDDataAsset;
class UCodexWeaponHUDWidget;
class UDamageDirectionIndicatorWidget;
class UAnimMontage;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class USoundClass;
class USoundMix;
class UUserWidget;
struct FDamageEvent;

UCLASS()
class CITYSAMPLE_API AMyGamePlayerController : public ACitySamplePlayerController
{
	GENERATED_BODY()

public:
	AMyGamePlayerController();

	bool IsWalkModeEnabled() const { return bWalkModeEnabled; }
	void ShowDamageDirectionIndicator(
		const FDamageEvent& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser,
		float AppliedDamage,
		float MaxHealthForNormalization);
	void RefreshManagedInputForCurrentPawn();
	void SetVehicleInteractionInputLock(bool bLocked);

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	bool ShowPoliceSurrenderChoice(float DurationRealSeconds = -1.0f);

	bool TryStartPoliceSurrenderChoiceEncounter(float DurationRealSeconds, AActor* SourceActor);
	bool IsPoliceSurrenderChoiceActive() const;
	bool IsPoliceSurrenderSequenceActive() const { return bPoliceSurrenderSequenceActive; }
	bool GetLastPoliceSurrenderChoiceResolution(
		ECodexPoliceSurrenderChoice& OutChoice,
		bool& bOutTimedOut,
		double& OutResolvedRealSeconds) const;

	UFUNCTION(BlueprintCallable, Category = "Codex|HUD|Police Surrender")
	void HidePoliceSurrenderChoice(bool bRestoreTimeDilation = true);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim")
	void ToggleBaseProductionControlPanel();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim")
	void ShowBaseProductionControlPanel();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim")
	void HideBaseProductionControlPanel();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim")
	bool IsBaseProductionControlPanelVisible() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;
	virtual void SetPawn(APawn* InPawn) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Codex|HUD|Police Surrender")
	void OnPoliceSurrenderChoiceResolved(ECodexPoliceSurrenderChoice Choice, bool bTimedOut);

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Mapping", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> DefaultInputMapping = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Mapping", meta = (AllowPrivateAccess = "true"))
	int32 ManagedInputMappingPriority = 100;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBaseBuildingPlacementComponent> BaseBuildingPlacementComponent = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true"))
	bool bEnableBaseBuildingHUD = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UBaseBuildingHUDWidget> BaseBuildingHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 BaseBuildingHUDWidgetZOrder = 40;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true"))
	bool bEnableBaseProductionControlWidget = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UBaseProductionControlWidget> BaseProductionControlWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Us Kurma", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 BaseProductionControlWidgetZOrder = 83;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	bool bEnableCodexWantedStarsUI = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCodexWantedStarsWidget> WantedStarsWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 WantedStarsWidgetZOrder = 25;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	bool bEnableCodexWeaponHUD = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCodexWeaponHUDWidget> WeaponHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCodexWeaponHUDDataAsset> WeaponHUDData = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 WeaponHUDWidgetZOrder = 24;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	bool bEnableCodexMinimapHUD = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCodexMinimapHUDWidget> MinimapHUDWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCodexMinimapMapDataAsset> MinimapMapData = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 MinimapHUDWidgetZOrder = 12;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	bool bEnableCodexDroneThreatIndicator = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCodexDroneThreatIndicatorWidget> DroneThreatIndicatorWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 DroneThreatIndicatorWidgetZOrder = 70;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true"))
	bool bEnablePoliceSurrenderChoiceUI = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UCodexPoliceSurrenderChoiceWidget> PoliceSurrenderChoiceWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 PoliceSurrenderChoiceWidgetZOrder = 850;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true", ClampMin = "0.25"))
	float PoliceSurrenderChoiceDurationRealSeconds = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderChoiceResolvedCooldownRealSeconds = 1200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender", meta = (AllowPrivateAccess = "true", ClampMin = "0.01", ClampMax = "1.0"))
	float PoliceSurrenderChoiceTimeDilation = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> PoliceSurrenderMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", Units = "s"))
	float PoliceSurrenderFallbackDurationSeconds = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderCameraBlendInSeconds = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", Units = "s"))
	float PoliceSurrenderCameraMoveInterpSpeed = 2.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", Units = "cm"))
	FVector PoliceSurrenderCameraRelativeOffset = FVector(-420.0f, 0.0f, 135.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "30.0", ClampMax = "100.0"))
	float PoliceSurrenderCameraFov = 55.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderFadeDelaySeconds = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderFadeDurationSeconds = 2.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderRespawnFadeInDurationSeconds = 0.75f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true"))
	bool bRespawnAfterPoliceSurrender = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Sequence", meta = (AllowPrivateAccess = "true"))
	bool bClearWantedAfterPoliceSurrender = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true"))
	bool bEnablePoliceSurrenderAudioMuffle = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundClass> PoliceSurrenderMuffleSoundClass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true"))
	bool bPoliceSurrenderMuffleApplyToChildren = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float PoliceSurrenderMuffleVolume = 0.72f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "300.0", ClampMax = "20000.0", Units = "Hz"))
	float PoliceSurrenderMuffleLowPassFrequency = 1450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderMuffleFadeInSeconds = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Codex|Police Surrender|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", Units = "s"))
	float PoliceSurrenderMuffleFadeOutSeconds = 0.85f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Damage Direction", meta = (AllowPrivateAccess = "true"))
	bool bEnableDamageDirectionIndicator = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Damage Direction", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UDamageDirectionIndicatorWidget> DamageDirectionIndicatorWidgetClass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Damage Direction", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 DamageDirectionIndicatorWidgetZOrder = 500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Viewport", meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	FVector2D ControllerWidgetDefaultViewportSize = FVector2D(1920.0f, 1080.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Move = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Look = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Jump = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Sprint = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Walk = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Crouch = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Aim = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Strafe = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Fire = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Reload = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_SelectPistol = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_SelectRifle = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_SelectShotgun = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Mine = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_DetonateMine = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_NextWeapon = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_PreviousWeapon = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> IA_Interact = nullptr;

	bool bManagedInputMappingApplied = false;
	bool bWalkModeEnabled = false;
	bool bVehicleInteractionInputLockApplied = false;
	bool bPoliceSurrenderInputModeApplied = false;
	bool bPoliceSurrenderChoiceConsumedForCurrentWantedIncident = false;
	bool bPoliceSurrenderChoiceActive = false;
	bool bPoliceSurrenderSequenceActive = false;
	bool bPoliceSurrenderAudioMuffleActive = false;
	bool bHasLastPoliceSurrenderChoiceResolution = false;
	bool bLastPoliceSurrenderChoiceTimedOut = false;
	float PreviousPoliceSurrenderTimeDilation = 1.0f;
	double LastPoliceSurrenderChoiceResolvedRealSeconds = -1000000.0;
	double NextPoliceSurrenderChoiceAllowedRealSeconds = -1000000.0;
	double LastPoliceSurrenderDirectionalInputRealSeconds = -1000000.0;
	ECodexPoliceSurrenderChoice LastPoliceSurrenderChoice = ECodexPoliceSurrenderChoice::Resist;
	FTimerHandle PoliceSurrenderFadeTimerHandle;
	FTimerHandle PoliceSurrenderFinishTimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UCodexWantedStarsWidget> CodexWantedStarsWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexWeaponHUDWidget> CodexWeaponHUDWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexMinimapHUDWidget> CodexMinimapHUDWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexDroneThreatIndicatorWidget> CodexDroneThreatIndicatorWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCodexPoliceSurrenderChoiceWidget> PoliceSurrenderChoiceWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> PoliceSurrenderCameraActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> RuntimePoliceSurrenderMuffleSoundMix = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UDamageDirectionIndicatorWidget> DamageDirectionIndicatorWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBaseBuildingHUDWidget> BaseBuildingHUDWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBaseProductionControlWidget> BaseProductionControlWidget = nullptr;

	bool bBaseProductionControlInputModeApplied = false;

	void ConfigureGameplayInputMode();
	void CreateCodexWantedStarsUI();
	void CreateCodexWeaponHUDUI();
	void CreateCodexMinimapHUDUI();
	void CreateCodexDroneThreatIndicatorUI();
	void CreatePoliceSurrenderChoiceUI();
	void CreateDamageDirectionIndicatorUI();
	void CreateBaseBuildingHUDUI();
	void CreateBaseProductionControlUI();
	void ApplyBaseProductionControlInputMode();
	void RestoreBaseProductionControlInputMode();
	void ApplyControllerWidgetViewportDefaults(UUserWidget* Widget) const;
	void ApplyPoliceSurrenderInputMode();
	void RestorePoliceSurrenderInputMode();
	int32 ResolvePoliceSurrenderWantedLevel() const;
	bool IsPoliceSurrenderChoiceCooldownActive(double CurrentRealSeconds) const;
	void ApplyPoliceSurrenderChoiceResolvedCooldown(double CurrentRealSeconds);
	void ResetPoliceSurrenderChoiceEncounterState(FName Reason);
	void AssignDefaultInputAssets();
	void BindManagedInputActions();
	void RefreshManagedInputForPawn();
	void AddManagedInputMappingContexts();
	void RemoveManagedInputMappingContexts();
	void RemoveConflictingInputMappingContexts() const;
	UEnhancedInputLocalPlayerSubsystem* GetEnhancedInputSubsystem() const;
	AMyGASPCharacter* GetMyGASPCharacter() const;
	AMyGASPCharacter* ResolvePoliceSurrenderCharacter() const;
	bool PreparePoliceSurrenderCharacterForSequence(AMyGASPCharacter* TargetCharacter);
	void LogManagedInputDispatch(const TCHAR* InputName, const TCHAR* Phase, const FInputActionValue& Value, const AMyGASPCharacter* TargetCharacter, bool bContinuous = false) const;
	bool ResolveDamageSourceLocation(
		const FDamageEvent& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser,
		FVector& OutSourceLocation) const;
	AActor* ResolveDamageSourceActor(AController* EventInstigator, AActor* DamageCauser) const;
	float CalculateDamageDirectionAngleDegrees(const FVector& SourceLocation) const;

	UFUNCTION()
	void HandlePoliceSurrenderChoiceResolved(ECodexPoliceSurrenderChoice Choice, bool bTimedOut);
	bool HandlePoliceSurrenderDirectionalInput(const FInputActionValue& Value);
	bool ConfirmPoliceSurrenderChoiceFromInput(const TCHAR* InputName);
	bool ShouldBlockGameplayInputForPoliceSurrender() const;
	bool IsBaseBuildingPlacementInputActive() const;
	void BeginPoliceSurrenderSequence();
	void UpdatePoliceSurrenderSequenceCamera(float DeltaTime);
	void BeginPoliceSurrenderFade();
	void FinishPoliceSurrenderSequence();
	void CleanupPoliceSurrenderSequenceCamera();
	void ApplyPoliceSurrenderAudioMuffle();
	void ClearPoliceSurrenderAudioMuffle();

	void MoveInput(const FInputActionValue& Value);
	void LookInput(const FInputActionValue& Value);
	void StartJumpInput(const FInputActionValue& Value);
	void StopJumpInput(const FInputActionValue& Value);
	void StartSprintInput(const FInputActionValue& Value);
	void StopSprintInput(const FInputActionValue& Value);
	void ToggleWalkInput(const FInputActionValue& Value);
	void ToggleCrouchInput(const FInputActionValue& Value);
	void StartAimInput(const FInputActionValue& Value);
	void StopAimInput(const FInputActionValue& Value);
	void ToggleStrafeInput(const FInputActionValue& Value);
	void StartWeaponFireInput(const FInputActionValue& Value);
	void StopWeaponFireInput(const FInputActionValue& Value);
	void ReloadWeaponInput(const FInputActionValue& Value);
	void SelectPistolInput(const FInputActionValue& Value);
	void SelectRifleInput(const FInputActionValue& Value);
	void SelectShotgunInput(const FInputActionValue& Value);
	void SelectMineInput(const FInputActionValue& Value);
	void DetonateMineInput(const FInputActionValue& Value);
	void NextWeaponInput(const FInputActionValue& Value);
	void PreviousWeaponInput(const FInputActionValue& Value);
	void InteractVehicleInput(const FInputActionValue& Value);
};
