#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Engine/EngineTypes.h"
#include "InputActionValue.h"
#include "Actors/GASPCharacter.h"
#include "Interfaces/GASPHeldObjectInterface.h"
#include "MyGame/Components/WeaponStateComponent.h"
#include "MyGame/Vehicle/VehicleInteractionTypes.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "MyGASPCharacter.generated.h"

class UCameraComponent;
class UCheatAliasComponent;
class ACameraActor;
class UAnimInstance;
class UChooserTable;
class UMeshComponent;
class UAnimMontage;
class UAnimSequenceBase;
class UPhysicsAsset;
class USceneComponent;
class USpringArmComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class USoundBase;
class UUserWidget;
class UWeaponDefinition;
class UWeaponFireComponent;
class UWeaponInventoryComponent;
class UMineThrowComponent;
class UMyGASPCharacterMovementComponent;
class UDrivableVehicleComponent;
class ACitySampleVehicleBase;
class AMyGamePlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMyGASPHealthChangedSignature, float, CurrentHealth, float, MaxHealth);

UCLASS(Blueprintable)
class CITYSAMPLE_API AMyGASPCharacter : public AGASPCharacter, public IGASPHeldObjectInterface
{
	GENERATED_BODY()

	friend class AMyGamePlayerController;

public:
	explicit AMyGASPCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintPure, Category = "Camera")
	UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool IsCrowdThreatActive() const;

	virtual UMeshComponent* GetHeldObject_Implementation() override;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Mine")
	void HandleMineThrowAnimNotify(EMineThrowAnimNotifyEvent EventType);

	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		AController* EventInstigator,
		AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Health", meta = (ClampMin = "0.0"))
	float RestoreHealth(float HealAmount);

	UFUNCTION(BlueprintPure, Category = "Health")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsGameplayRagdolling() const;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FMyGASPHealthChangedSignature OnHealthChanged;

	bool ApplyVehicleImpactDamage(
		float DamageAmount,
		const FHitResult& ImpactHit,
		const FVector& ImpactVelocityChange,
		AController* EventInstigator,
		AActor* DamageCauser,
		bool bForceRagdoll,
		bool bForceFatal,
		bool bAutoRecoverFromRagdoll,
		float RagdollRecoveryDelaySeconds);

	bool BeginVehicleExitFromVehicle(ACitySampleVehicleBase* Vehicle, UDrivableVehicleComponent* DrivableComponent);
	bool IsVehicleInteractionInputLocked() const;
	void SetVehicleInteractionCandidate(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide);
	void ClearVehicleInteractionCandidate(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide);
	bool InitializeSeatedVehicleInteraction(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide);
	bool BeginAnimatedVehicleExitFromVehicle(
		ACitySampleVehicleBase* Vehicle,
		ECitySampleVehicleEntrySide SeatSide,
		UAnimMontage* OverrideExitMontage = nullptr,
		bool bUseEmergencyExitTransform = false);
	bool BeginReleasedVehicleExitMontageFromVehicle(
		ACitySampleVehicleBase* Vehicle,
		ECitySampleVehicleEntrySide SeatSide,
		UAnimMontage* OverrideExitMontage = nullptr,
		bool bUseEmergencyExitTransform = false);
	void FinalizeAnimatedVehicleEntry(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide);
	void FinalizeAnimatedVehicleExit(ACitySampleVehicleBase* Vehicle);
	void ForceStopVehicleDriveLoopForVehicleExit(float BlendOutSeconds);
	void ForceClearVehicleDrivePoseForExit();
	void StabilizeVehicleExitOrientation(const FRotator& DesiredRotation);
	void SetVehicleDriverVisualHidden(bool bInHidden);
	void HandleVehicleDoorClosedAnimNotify();
	void HandleVehicleExitCompletedAnimNotify();
	void SetRuntimeDriverExitVehicleMontage(UAnimMontage* Montage);
	void SetRuntimeVehicleExitInteractionTransform(const FTransform& Transform);
	void ClearRuntimeVehicleExitInteractionTransform();
	bool IsVehicleInteractionSeated() const { return bVehicleInteractionSeated; }
	void LogVehicleSeatAttachmentDebug(const TCHAR* Phase);

	UFUNCTION(BlueprintPure, Category = "Animation|Bump React")
	bool IsCollisionBumpReactActive() const { return false; }

	UFUNCTION(BlueprintPure, Category = "Animation|Bump React")
	float GetCollisionBumpReactAlpha() const { return 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Animation|Bump React")
	float GetCollisionBumpReactSide() const { return 0.0f; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;
	virtual void PawnClientRestart() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float DefaultCameraBoomArmLength = 325.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera")
	float AimCameraBoomArmLength = 240.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.1"))
	float AimCameraInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	bool bEnableIdleTurnInPlace = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Combat")
	bool bSlowMovementWhileFireReady = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	bool bEnableMovementBlockReact = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	bool bAllowMovementBlockReactOnCharacters = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactRecentToleranceSeconds = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MovementBlockReactMinSpeed = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactCooldownSeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactMinimumHoldSeconds = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactBlendInSeconds = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactBlendOutSeconds = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	bool bCancelMovementBlockReactOnMovementInput = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0"))
	float MovementBlockReactCancelBlendOutSeconds = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.1"))
	float MovementBlockReactPlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	FName MovementBlockReactSlotName = TEXT("Spine");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	TArray<TObjectPtr<UAnimMontage>> MovementBlockReactMontages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)")
	TObjectPtr<UAnimMontage> OptionalMovementBlockReactMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React (Carpma Tepkisi)", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OptionalMovementBlockReactChance = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<USkeletalMesh> DefaultPresentationMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TSubclassOf<UAnimInstance> DefaultPresentationAnimClass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TSubclassOf<UAnimInstance> DefaultPresentationPostProcessAnimClass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UPhysicsAsset> DefaultPresentationPhysicsAsset = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponStateComponent> WeaponStateComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponInventoryComponent> WeaponInventoryComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponFireComponent> WeaponFireComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UMineThrowComponent> MineThrowComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cheat")
	TObjectPtr<UCheatAliasComponent> CheatAliasComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Presentation")
	TObjectPtr<USkeletalMeshComponent> RiflePresentationMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Presentation")
	TObjectPtr<USkeletalMeshComponent> PistolPresentationMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> CrosshairWidgetClass = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Presentation")
	TObjectPtr<USkeletalMesh> DefaultRiflePresentationMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Presentation")
	TObjectPtr<USkeletalMesh> DefaultPistolPresentationMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Presentation")
	FName RiflePresentationSocketName = TEXT("overlay_rifle");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Presentation")
	FName PistolPresentationSocketName = TEXT("overlay_pistol");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	TSoftObjectPtr<UChooserTable> DefaultTraversalChooserTable;

	void RefreshWeaponOverlayAndPresentationState();
	void SetWeaponAimIntentActive(bool bAimActive);

private:
	void MoveInput(const FInputActionValue& Value);
	void LookInput(const FInputActionValue& Value);
	void StartJumpInput(const FInputActionValue& Value);
	void StopJumpInput(const FInputActionValue& Value);
	void StartSprintInput(const FInputActionValue& Value);
	void StopSprintInput(const FInputActionValue& Value);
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
	void SelectWeaponSlot(int32 SlotIndex);
	bool BeginAnimatedVehicleEntry();
	bool BeginInstantVehicleEntryForWantedPressure(const FCitySampleVehicleInteractionTarget& EntryTarget);
	bool ShouldSkipVehicleEntryAnimationForWantedPressure() const;
	bool ResolveVehicleInteractionTargetFromTrace(FCitySampleVehicleInteractionTarget& OutTarget) const;
	bool ResolveVehicleInteractionSideFromTraceHit(
		ACitySampleVehicleBase* Vehicle,
		const FVector& HitLocation,
		FCitySampleVehicleInteractionTarget& OutTarget) const;
	bool UpdateVehicleMotionWarpTargets(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide);
	void AttachToVehicleTransitionFrame(ACitySampleVehicleBase* Vehicle, ECitySampleVehicleEntrySide SeatSide, bool bSnapToSeat, const TCHAR* Phase);
	void MaintainSeatedVehicleAttachmentIntegrity();
	void UpdateVehicleTransitionStability(float DeltaSeconds);
	void CachePreVehicleInteractionState();
	void ApplyVehicleTransitionState();
	void RestorePreVehicleInteractionState();
	void ApplyReleasedVehicleExitCollisionGuard(AActor* Vehicle);
	void ClearReleasedVehicleExitCollisionGuard();
	UAnimMontage* GetVehicleEnterMontage(ECitySampleVehicleEntrySide SeatSide) const;
	UAnimMontage* GetVehicleExitMontage(ECitySampleVehicleEntrySide SeatSide) const;
	void LoadDefaultVehicleInteractionAssets();
	FName ResolveVehicleDriveLoopSlotName() const;
	void StartVehicleDriveLoop();
	void StopVehicleDriveLoop(float BlendOutSeconds);
	void BindVehicleMontageNotify();
	void UnbindVehicleMontageNotify();
	void HandleVehicleInteractionMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	void HandleReleasedVehicleExitMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	void RefreshDesiredGait();
	void RefreshRotationMode();
	void ConfigureGameplayController();
	void LoadDefaultPresentationAssets();
	void LoadDefaultTraversalAssets();
	void ResolveRuntimePresentationAssets();
	void ResolveRuntimeTraversalAssets();
	void LoadDefaultWeaponPresentationAssets();
	void ResolveRuntimeWeaponPresentationAssets();
	void ApplyPresentationDefaults(bool bReplaceLegacyAssets);
	void ApplyWeaponPresentationState(EWeaponState NewWeaponState);
	void ConfigureWeaponPresentationMesh(USkeletalMeshComponent* MeshComponent, USkeletalMesh* MeshAsset) const;
	void AttachWeaponPresentationMesh(USkeletalMeshComponent* MeshComponent, FName SocketName) const;
	void SetWeaponPresentationVisible(USkeletalMeshComponent* MeshComponent, bool bVisible) const;
	USkeletalMeshComponent* GetWeaponPresentationMeshForState(EWeaponState WeaponState) const;
	UMyGASPCharacterMovementComponent* GetMyGASPCharacterMovement() const;
	void RequestWeaponState(EWeaponState NewWeaponState);
	void SelectNextWeapon();
	void SelectPreviousWeapon();
	UWeaponDefinition* GetActiveWeaponDefinition() const;
	void EnsureCrosshairWidget();
	void UpdateCrosshairVisibility() const;
	float ResolveAimCameraBoomArmLength() const;
	float ResolveAimCameraInterpSpeed() const;
	void UpdateAimCamera(float DeltaSeconds);
	void BeginQueuedWeaponFire();
	void CancelQueuedWeaponFire();
	void InterruptWeaponFire();
	void ActivateTransientFireReady();
	void ScheduleTransientFireReadyRelease();
	void ClearTransientFireReady();
	void HandleReloadStateChanged(bool bIsReloading);
	bool HasArmedWeapon() const;
	bool IsWeaponReadyActive() const;
	bool IsWeaponFireBlockedByMovement() const;
	void ApplyOverlayModeForWeaponState(EWeaponState NewWeaponState);
	void ValidateRuntimeAnimationSetup() const;
	bool ShouldUseIdleTurnInPlace() const;
	bool IsGASPCompatibleAnimClass(const UClass* AnimClass) const;
	static bool IsLegacyGASPALSAsset(const UObject* Asset);
	void ConfigureDamageCollision() const;
	void LoadDefaultDamageHitReactionMontages();
	void TryPlayDamageHitReaction();
	void SpawnBloodEffectsFromDamageEvent(const FDamageEvent& DamageEvent) const;
	bool IsDamageHitReactionBlocked(const UAnimInstance* AnimInstance, const UAnimMontage* SelectedMontage) const;
	UAnimMontage* ResolveDamageHitReactionMontage() const;
	void LoadDefaultBlockReactMontages();
	void TryTriggerMovementBlockReact();
	void UpdateMovementBlockReactState();
	bool CancelMovementBlockReactIfAllowed();
	bool IsMovementBlockReactHeld() const;
	bool IsMovementBlockReactActive() const;
	bool IsMovementBlockReactGameplayBlocked(const UAnimInstance* AnimInstance) const;
	UAnimMontage* SelectMovementBlockReactMontage() const;
	void ClearActiveMovementBlockReact();
	bool StartVehicleImpactRagdoll(const FVector& ImpactVelocityChange, bool bAutoRecover, float RecoveryDelaySeconds);
	void ApplyVehicleImpactVelocityChange(const FVector& ImpactVelocityChange) const;
	void RecoverFromVehicleImpactRagdoll();
	bool TryRecoverFromVehicleImpactRagdollInput();

protected:
	void ConfigureDeathHandling(bool bInAutoRespawnOnDeath, bool bInUseDeathCamera, bool bInUseDamageScreenFade);

private:
	void SetGameplayInputEnabled(bool bEnable);
	void SetCurrentHealthValue(float NewCurrentHealth);
	void HandlePlayerDeath();
	void BeginDeathPresentation();
	void UpdateDeathCamera(float DeltaSeconds);
	void BeginDeathFadeOut();
	void DropEquippedWeaponOnDeath();
	void DestroyDeathCameraActor();
	void RespawnPlayer();
	FTransform ResolveRespawnTransform() const;
	FVector ResolveDeathCameraFocusLocation() const;
	void PlayDamageFeedback(bool bFatal);
	void ClearDamageScreenFade();

	UFUNCTION()
	void HandleWeaponStateChanged(EWeaponState OldWeaponState, EWeaponState NewWeaponState);

	UFUNCTION()
	void HandleActiveWeaponChanged(UWeaponDefinition* OldWeapon, UWeaponDefinition* NewWeapon, int32 NewActiveSlotIndex);

	UFUNCTION()
	void HandleMovementBlockReactMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void HandleVehicleMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	bool bSprintHeld = false;
	bool bAimHeld = false;
	bool bWeaponFireInputHeld = false;
	bool bTransientFireReady = false;
	bool bPreserveTransientFireReadyUntilReloadEnds = false;
	bool bQueuedWeaponFire = false;
	bool bStrafeModeEnabled = false;

	FTimerHandle QueuedWeaponFireTimerHandle;
	FTimerHandle TransientFireReadyTimerHandle;

	mutable TWeakObjectPtr<UAnimMontage> LastMovementBlockReactMontage;
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveMovementBlockReactMontage = nullptr;
	double NextAllowedMovementBlockReactTime = -1000.0;
	double MovementBlockReactHoldUntilTime = -1000.0;
	bool bWasMovementBlockReactBlockedLastTick = false;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> CrosshairWidget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0"))
	int32 CrosshairWidgetZOrder = 50;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat", meta = (ClampMin = "0.0"))
	float FireReadyReleaseDelay = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat", meta = (ClampMin = "0.0"))
	float FireReadyShotDelay = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health", meta = (ClampMin = "1.0", AllowPrivateAccess = "true"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	bool bIsDead = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Respawn (Yeniden Dogma)", meta = (AllowPrivateAccess = "true"))
	bool bAutoRespawnOnDeath = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Respawn (Yeniden Dogma)", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float AutoRespawnDelaySeconds = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	bool bUseDeathRagdoll = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	bool bDropEquippedWeaponOnDeath = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	bool bUseDeathCamera = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DeathFadeDelaySeconds = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DeathCameraBlendInDuration = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float DeathCameraApproachInterpSpeed = 2.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float DeathCameraLookAtInterpSpeed = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "50.0", AllowPrivateAccess = "true"))
	float DeathCameraDistance = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float DroppedWeaponLifeSpanSeconds = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DroppedWeaponForwardImpulse = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DroppedWeaponUpImpulse = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DroppedWeaponRandomLateralImpulse = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DroppedWeaponRandomAngularImpulse = 280.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	float DeathCameraHeightOffset = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	float DeathCameraSideOffset = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Death Presentation", meta = (AllowPrivateAccess = "true"))
	float DeathCameraFocusHeightOffset = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> DamageTakenSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> DeathFeedbackSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback|Hit Reaction", meta = (AllowPrivateAccess = "true"))
	bool bEnableDamageHitReaction = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback|Hit Reaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> UnarmedDamageHitReactionMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback|Hit Reaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> ArmedDamageHitReactionMontage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback|Hit Reaction", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DamageHitReactionCooldownSeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback|Hit Reaction", meta = (ClampMin = "0.1", AllowPrivateAccess = "true"))
	float DamageHitReactionPlayRate = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (AllowPrivateAccess = "true"))
	bool bUseDamageScreenFade = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (ClampMin = "0.0", ClampMax = "1.0", AllowPrivateAccess = "true"))
	float DamageScreenFadeAlpha = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DamageScreenFadeInDuration = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DamageScreenFadeOutDuration = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Feedback", meta = (AllowPrivateAccess = "true"))
	FLinearColor DamageScreenFadeColor = FLinearColor(0.45f, 0.0f, 0.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> DriverEnterVehicleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> PassengerEnterVehicleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> DriverExitVehicleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> PassengerExitVehicleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimSequenceBase> DriverDriveLoopAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	FName VehicleDriveLoopSlotName = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float VehicleDriveLoopBlendInSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float VehicleDriveLoopBlendOutSeconds = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Animated Interaction|Trace", meta = (AllowPrivateAccess = "true"))
	bool bUseVehicleEntryForwardTrace = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Animated Interaction|Trace", meta = (ClampMin = "0.0", ForceUnits = "cm", AllowPrivateAccess = "true"))
	float VehicleEntryTraceDistance = 375.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Animated Interaction|Trace", meta = (ForceUnits = "cm", AllowPrivateAccess = "true"))
	float VehicleEntryTraceHeightOffset = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Animated Interaction|Trace", meta = (ClampMin = "0.0", ForceUnits = "cm", AllowPrivateAccess = "true"))
	float VehicleEntryTraceMaxDoorDistance = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle|Animated Interaction|Trace", meta = (ClampMin = "-1.0", ClampMax = "1.0", AllowPrivateAccess = "true"))
	float VehicleEntryTraceMinFacingDot = 0.25f;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	FCitySampleVehicleInteractionTarget VehicleInteractionCandidate;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	FCitySampleVehicleInteractionTarget ActiveVehicleInteraction;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	bool bVehicleInteractionTransitionActive = false;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	bool bVehicleInteractionSeated = false;

	UPROPERTY(Transient, VisibleInstanceOnly, Category = "Vehicle|Animated Interaction", meta = (AllowPrivateAccess = "true"))
	bool bVehicleInteractionExitInProgress = false;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveVehicleInteractionMontage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveVehicleDriveLoopMontage = nullptr;

	FTransform RuntimeVehicleExitInteractionTransform = FTransform::Identity;
	bool bHasRuntimeVehicleExitInteractionTransform = false;
	TWeakObjectPtr<AActor> ReleasedVehicleExitIgnoredVehicle;
	TEnumAsByte<ECollisionResponse> PreReleasedVehicleExitVehicleResponse = ECR_Block;
	bool bReleasedVehicleExitCollisionGuardActive = false;

	ECollisionEnabled::Type PreVehicleCapsuleCollision = ECollisionEnabled::QueryAndPhysics;
	TEnumAsByte<EMovementMode> PreVehicleMovementMode = MOVE_Walking;
	uint8 PreVehicleCustomMovementMode = 0;
	bool bPreVehicleCameraBoomCollisionTest = true;
	FVector PreVehicleMeshRelativeLocation = FVector::ZeroVector;
	FRotator PreVehicleMeshRelativeRotation = FRotator::ZeroRotator;
	bool bHasPreVehicleInteractionState = false;
	bool bVehicleDriverVisualHidden = false;
	bool bHasPreVehicleDriverVisualState = false;
	bool bPreVehicleActorHiddenInGame = false;
	float NextVehicleSeatAttachmentDebugLogTimeSeconds = -1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Respawn (Yeniden Dogma)", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float DeathFadeOutDuration = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health|Respawn (Yeniden Dogma)", meta = (ClampMin = "0.0", AllowPrivateAccess = "true"))
	float RespawnFadeInDuration = 0.25f;

	FTimerHandle DamageScreenFadeResetTimerHandle;
	FTimerHandle DeathFadeTimerHandle;
	FTimerHandle AutoRespawnTimerHandle;
	FTimerHandle VehicleImpactRagdollRecoveryTimerHandle;
	FTransform InitialSpawnTransform = FTransform::Identity;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> DeathCameraActor = nullptr;

	FVector DeathCameraPlanarForward = FVector::ForwardVector;
	FVector DeathCameraPlanarRight = FVector::RightVector;
	double NextAllowedDamageHitReactionTime = -1000.0;
	bool bVehicleImpactRagdollActive = false;
};
