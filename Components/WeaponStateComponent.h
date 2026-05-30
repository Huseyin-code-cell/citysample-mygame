#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponStateComponent.generated.h"

class ACharacter;
class UAnimInstance;
class UAnimMontage;
class USkeletalMeshComponent;
class UUserWidget;

UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	Unarmed,
	Pistol,
	Rifle
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWeaponStateChangedSignature, EWeaponState, OldWeaponState, EWeaponState, NewWeaponState);

UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UWeaponStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponStateComponent();

protected:
	virtual void BeginPlay() override;

public:
	void RequestWeaponState(EWeaponState NewWeaponState);
	void ForceWeaponState(EWeaponState NewWeaponState);

	bool IsRifleEquipped() const { return CurrentWeaponState == EWeaponState::Rifle; }
	bool IsWeaponTransitioning() const { return bIsWeaponTransitioning; }
	EWeaponState GetCurrentWeaponState() const { return CurrentWeaponState; }

	USkeletalMeshComponent* GetRifleWeaponMesh() const { return RifleMeshComponent; }

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnWeaponStateChangedSignature OnWeaponStateChanged;

	void SetCrosshairWidget(UUserWidget* InCrosshairWidget) { CrosshairWidget = InCrosshairWidget; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	EWeaponState CurrentWeaponState = EWeaponState::Unarmed;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	EWeaponState PendingWeaponState = EWeaponState::Unarmed;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bIsWeaponTransitioning = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UAnimMontage> DrawPistolMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UAnimMontage> DrawRifleMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName RifleMeshComponentName = TEXT("RifleMesh");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName RifleHandSocketName = TEXT("hand_rSocketRifle");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> RifleMeshComponent = nullptr;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter = nullptr;

	UPROPERTY()
	TObjectPtr<UAnimMontage> ActiveWeaponTransitionMontage = nullptr;

	UPROPERTY()
	TObjectPtr<UUserWidget> CrosshairWidget = nullptr;

private:
	void InitializeWeaponComponents();
	void AttachRifleToHand();
	void HideRifle();
	void ShowRifle();

	void BeginWeaponTransition(EWeaponState NewWeaponState);
	void CommitPendingWeaponState();
	void FinishWeaponTransition();
	void ClearWeaponTransitionEndDelegate(UAnimInstance* AnimInstance);

	UFUNCTION()
	void OnWeaponMontageEnded(UAnimMontage* Montage, bool bInterrupted);
};
