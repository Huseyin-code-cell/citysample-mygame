#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "WeaponDefinition.generated.h"

class UNiagaraSystem;
class UParticleSystem;
class USkeletalMesh;
class UStaticMesh;
class USoundBase;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraShakeBase;

UCLASS(BlueprintType)
class CITYSAMPLE_API UWeaponDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FText DisplayName;

	// Zero-based runtime slot index. 0 -> key 1, 1 -> key 2, etc.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	int32 PreferredSlotIndex = INDEX_NONE;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	EWeaponState PresentationState = EWeaponState::Rifle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	EWeaponUsageType WeaponUsageType = EWeaponUsageType::Firearm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	EWeaponFireMode FireMode = EWeaponFireMode::SemiAutomatic;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Presentation")
	TObjectPtr<USkeletalMesh> EquippedSkeletalMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Pickup")
	TObjectPtr<UStaticMesh> PickupStaticMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire")
	FName MuzzleSocketName = TEXT("Muzzle");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "1"))
	int32 MagazineCapacity = 30;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "0"))
	int32 InitialReserveAmmo = 90;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "0.01"))
	float FireInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "1"))
	int32 ProjectilesPerShot = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "0.0"))
	float SpreadAngleDegrees = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float FireAlignmentHalfAngleDegrees = 80.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Fire", meta = (ClampMin = "100.0"))
	float MaxAimTraceDistance = 25000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	TObjectPtr<UParticleSystem> MuzzleFlash = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	TObjectPtr<UNiagaraSystem> NiagaraMuzzleFlash = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	TObjectPtr<UNiagaraSystem> NiagaraTracer = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	TObjectPtr<UNiagaraSystem> NiagaraShellEject = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	FName ShellEjectSocketName = TEXT("ShellEject");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Feedback")
	TObjectPtr<UStaticMesh> ShellEjectStaticMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> FireSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	TArray<TObjectPtr<USoundBase>> FireSoundVariants;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio", meta = (ClampMin = "0.0"))
	float FireSoundVolumeMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio", meta = (ClampMin = "0.01"))
	float FireSoundPitchMin = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio", meta = (ClampMin = "0.01"))
	float FireSoundPitchMax = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	FName FireSoundTriggerParameter = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> ReloadSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> ReloadMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimSequenceBase> ReloadAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	FName ReloadSlotName = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.01"))
	float ReloadPlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> FireMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimSequenceBase> FireAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	FName FireSlotName = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.01"))
	float FirePlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.0"))
	float FireBlendInTime = 0.03f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.0"))
	float FireBlendOutTime = 0.08f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> AirborneFireMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimSequenceBase> AirborneFireAnimation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	FName AirborneFireSlotName = TEXT("DefaultSlot");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation", meta = (ClampMin = "0.01"))
	float AirborneFirePlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera")
	float CameraPitchKick = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera")
	float CameraYawKick = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera", meta = (ClampMin = "0.0"))
	float AimCameraBoomArmLength = 240.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera", meta = (ClampMin = "0.1"))
	float AimCameraInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera")
	TSubclassOf<UCameraShakeBase> FireCameraShake;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Camera", meta = (ClampMin = "0.0"))
	float FireCameraShakeScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil")
	FRotator ProceduralRecoilSpineRotation = FRotator(1.0f, 0.0f, 0.25f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil", meta = (ClampMin = "0.0"))
	float ProceduralRecoilSpineYawRandom = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil")
	FVector ProceduralRecoilRightHandOffset = FVector(-1.5f, 0.0f, 0.5f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil")
	FVector ProceduralRecoilLeftHandOffset = FVector(-0.75f, 0.0f, 0.25f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil", meta = (ClampMin = "0.0"))
	float ProceduralRecoilHandLateralRandom = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|ProceduralRecoil", meta = (ClampMin = "0.0"))
	float ProceduralRecoilReturnSpeed = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Projectile")
	FWeaponProjectileConfig ProjectileConfig;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Mine")
	FWeaponMineConfig MineConfig;

	bool IsAutomatic() const
	{
		return FireMode == EWeaponFireMode::Automatic;
	}

	bool IsFirearm() const
	{
		return WeaponUsageType == EWeaponUsageType::Firearm;
	}

	bool IsThrowableMine() const
	{
		return WeaponUsageType == EWeaponUsageType::ThrowableMine;
	}
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UMineWeaponDefinition : public UWeaponDefinition
{
	GENERATED_BODY()

public:
	UMineWeaponDefinition();
};
