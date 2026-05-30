#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponFireComponent.generated.h"

class UMeshComponent;
class UAnimInstance;
class UAnimMontage;
class USoundBase;
class UWeaponDefinition;
class UWeaponInventoryComponent;
class UWeaponStateComponent;
class UNiagaraComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnWeaponReloadStateChanged, bool);

UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UWeaponFireComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponFireComponent();

	FOnWeaponReloadStateChanged OnReloadStateChanged;

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StartFireInput();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void StopFireInput();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetForceAutomaticFireInput(bool bNewForceAutomaticFireInput);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void ReloadInput();

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool IsFireHeld() const
	{
		return bFireHeld;
	}

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool IsReloading() const
	{
		return bIsReloading;
	}

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponInventoryComponent> WeaponInventoryComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponStateComponent> WeaponStateComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveReloadMontage = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponDefinition> PendingReloadWeapon = nullptr;

	FTimerHandle AutomaticFireTimerHandle;
	bool bFireHeld = false;
	bool bIsReloading = false;
	bool bForceAutomaticFireInput = false;

	void TryAutomaticFire();
	bool TryFireShot();
	bool CanAttemptShot(const UWeaponDefinition& WeaponDefinition) const;
	bool ShouldUseAutomaticFire(const UWeaponDefinition& WeaponDefinition) const;
	bool BuildShotTransform(const UWeaponDefinition& WeaponDefinition, FVector& OutSpawnLocation, FVector& OutShotDirection, FVector& OutAimPoint) const;
	bool PassesFireAlignmentGate(const UWeaponDefinition& WeaponDefinition, const FVector& AimPoint) const;
	void PlayFireAnimation(const UWeaponDefinition& WeaponDefinition) const;
	void ApplyProceduralRecoil(const UWeaponDefinition& WeaponDefinition) const;
	USoundBase* ResolveFireSound(const UWeaponDefinition& WeaponDefinition) const;
	FVector ResolveTracerImpactPoint(const UWeaponDefinition& WeaponDefinition, const FVector& SpawnLocation, const FVector& ShotDirection) const;
	void ConfigureWeaponNiagaraTrigger(UNiagaraComponent* NiagaraComponent, const FVector& ShotDirection) const;
	void PlayWeaponFeedback(
		const UWeaponDefinition& WeaponDefinition,
		UMeshComponent* HeldMesh,
		const FVector& SpawnLocation,
		const FVector& ShotDirection,
		const TArray<FVector>& TracerImpactPoints) const;
	void PlayAirborneFireAnimation(const UWeaponDefinition& WeaponDefinition) const;
	bool IsAirborne() const;
	bool IsMovementFireBlocked() const;
	UMeshComponent* GetHeldMesh() const;
	void StopAutomaticFire();
	void FinishReload(bool bApplyAmmo);
	void ClearReloadEndDelegate(UAnimInstance* AnimInstance);
	UAnimMontage* PlayReloadAnimation(const UWeaponDefinition& WeaponDefinition, UAnimInstance* AnimInstance);

	UFUNCTION()
	void OnReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	UFUNCTION()
	void HandleActiveWeaponChanged(UWeaponDefinition* OldWeapon, UWeaponDefinition* NewWeapon, int32 NewActiveSlotIndex);
};
