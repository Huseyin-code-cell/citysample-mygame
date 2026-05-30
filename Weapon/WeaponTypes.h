#pragma once

#include "CoreMinimal.h"
#include "MyGame/Components/WeaponStateComponent.h"
#include "WeaponTypes.generated.h"

class AActor;
class AController;
class AMineActor;
class AMineTrajectoryPreviewActor;
class UAnimMontage;
class UMaterialInterface;
class UNiagaraSystem;
class UParticleSystem;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
class UWeaponDefinition;

UENUM(BlueprintType)
enum class EWeaponUsageType : uint8
{
	Firearm,
	ThrowableMine
};

UENUM(BlueprintType)
enum class EWeaponFireMode : uint8
{
	SemiAutomatic,
	Automatic
};

UENUM(BlueprintType)
enum class EMineThrowAnimNotifyEvent : uint8
{
	HoldReady,
	Throw,
	End
};

USTRUCT(BlueprintType)
struct FWeaponProjectileConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "100.0"))
	float InitialSpeed = 24000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.05"))
	float MaxLifetimeSeconds = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.1"))
	float CollisionRadius = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float GravityScale = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.0"))
	float DirectDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	bool bExplodesOnImpact = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float RadialDamage = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float InnerExplosionRadius = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float OuterExplosionRadius = 350.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float ExplosionDamageFalloff = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float PhysicsImpulseStrength = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Presentation")
	TObjectPtr<UStaticMesh> ProjectileMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Presentation")
	FVector MeshScale = FVector(0.03f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UParticleSystem> TrailEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UNiagaraSystem> NiagaraTrailEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UParticleSystem> ImpactEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UNiagaraSystem> NiagaraImpactEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UParticleSystem> ExplosionEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|FX")
	TObjectPtr<UNiagaraSystem> NiagaraExplosionEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundBase> ImpactSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundBase> ExplosionSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundBase> NearMissSound = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundAttenuation> NearMissAttenuation = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile|Audio", meta = (ClampMin = "0.0", Units = "cm"))
	float NearMissDistance = 180.0f;
};

USTRUCT(BlueprintType)
struct FWeaponMineConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine")
	TSubclassOf<AMineActor> MineActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	TSubclassOf<AMineTrajectoryPreviewActor> PreviewActorClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "100.0", ForceUnits = "cm/s"))
	float ThrowSpeed = 1800.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "0.0"))
	float GravityScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "0.1", ForceUnits = "cm"))
	float CollisionRadius = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "0.05"))
	float MaxPreviewSimTime = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "1.0"))
	float PreviewSimFrequency = 24.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ClampMin = "0.05"))
	float MaxFlightSeconds = 6.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ForceUnits = "cm"))
	float LaunchForwardOffset = 85.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ForceUnits = "cm"))
	float LaunchRightOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw", meta = (ForceUnits = "cm"))
	float LaunchUpOffset = 80.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw")
	TEnumAsByte<ECollisionChannel> TrajectoryTraceChannel = ECC_Visibility;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Throw")
	bool bTraceComplexTrajectory = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Presentation")
	TObjectPtr<UStaticMesh> MineMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Presentation")
	FVector MineMeshScale = FVector(0.45f, 0.45f, 0.08f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Flight FX")
	TObjectPtr<UNiagaraSystem> NiagaraFlightTrailEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation")
	bool bUseThrowMontage = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation")
	TObjectPtr<UAnimMontage> ThrowMontage = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation", meta = (ClampMin = "0.01"))
	float ThrowMontagePlayRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation")
	FName ThrowStartSectionName = TEXT("Start");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation")
	FName ThrowHoldLoopSectionName = TEXT("HoldLoop");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation")
	FName ThrowReleaseSectionName = TEXT("Release");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Animation", meta = (ClampMin = "0.0"))
	float ThrowMontageCancelBlendOutSeconds = 0.12f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview", meta = (ClampMin = "2", ClampMax = "64"))
	int32 PreviewMaxPoints = 32;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UStaticMesh> PreviewDotMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	FVector PreviewDotScale = FVector(0.045f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UStaticMesh> LandingMarkerMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	FVector LandingMarkerScale = FVector(0.55f, 0.55f, 0.025f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UMaterialInterface> PreviewValidMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UMaterialInterface> PreviewInvalidMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon")
	bool bUseSplineRibbonPreview = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon")
	bool bHideDotsWhenRibbonActive = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon")
	TObjectPtr<UStaticMesh> PreviewRibbonMesh = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon")
	TObjectPtr<UMaterialInterface> PreviewRibbonValidMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon")
	TObjectPtr<UMaterialInterface> PreviewRibbonInvalidMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon", meta = (ClampMin = "2", ClampMax = "128"))
	int32 PreviewRibbonMaxPoints = 48;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon", meta = (ClampMin = "0.1", ForceUnits = "cm"))
	float PreviewRibbonWidth = 9.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon", meta = (ClampMin = "0.1", ForceUnits = "cm"))
	float PreviewRibbonThickness = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Ribbon", meta = (ClampMin = "0.05", ClampMax = "2.0"))
	float PreviewRibbonTangentScale = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	TObjectPtr<UNiagaraSystem> PreviewNiagaraSystem = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	TObjectPtr<UNiagaraSystem> LandingNiagaraSystem = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	bool bHideMeshPreviewWhenNiagaraActive = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara", meta = (ClampMin = "2", ClampMax = "128"))
	int32 PreviewNiagaraMaxPoints = 64;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara", meta = (ClampMin = "0.1", ForceUnits = "cm"))
	float PreviewNiagaraRibbonWidth = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float LandingNiagaraRadius = 55.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	FLinearColor PreviewNiagaraValidColor = FLinearColor(0.15f, 0.72f, 1.0f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	FLinearColor PreviewNiagaraInvalidColor = FLinearColor(1.0f, 0.16f, 0.05f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName PreviewNiagaraPointsParameterName = TEXT("User.TrajectoryPoints");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName PreviewNiagaraPointCountParameterName = TEXT("User.PointCount");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName PreviewNiagaraColorParameterName = TEXT("User.PreviewColor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName PreviewNiagaraRibbonWidthParameterName = TEXT("User.RibbonWidth");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName PreviewNiagaraValidParameterName = TEXT("User.bValidLanding");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName LandingNiagaraColorParameterName = TEXT("User.LandingColor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName LandingNiagaraRadiusParameterName = TEXT("User.LandingRadius");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Preview|Niagara|Parameters")
	FName LandingNiagaraValidParameterName = TEXT("User.bValidLanding");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Arming", meta = (ClampMin = "0.0"))
	float ArmDelaySeconds = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Arming", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float TriggerRadius = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Arming")
	bool bCanTriggerOnOwner = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Arming", meta = (ClampMin = "0.0"))
	float PlacedLifeSeconds = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.0"))
	float AutoExplosionDelaySeconds = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.0"))
	float ExplosionDamage = 95.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float InnerExplosionRadius = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float OuterExplosionRadius = 420.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.1"))
	float ExplosionDamageFalloff = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion", meta = (ClampMin = "0.0"))
	float PhysicsImpulseStrength = 1200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion")
	TObjectPtr<UParticleSystem> ExplosionEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion")
	TObjectPtr<UNiagaraSystem> NiagaraExplosionEffect = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Mine|Explosion")
	TObjectPtr<USoundBase> ExplosionSound = nullptr;
};

USTRUCT(BlueprintType)
struct FWeaponSlotRuntimeData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UWeaponDefinition> WeaponDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 CurrentMagazineAmmo = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 ReserveAmmo = 0;

	bool HasWeapon() const
	{
		return WeaponDefinition != nullptr;
	}
};

USTRUCT(BlueprintType)
struct FWeaponProjectileLaunchParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	FVector SpawnLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	FVector LaunchDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TObjectPtr<UWeaponDefinition> WeaponDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TObjectPtr<AActor> DamageCauser = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile")
	TObjectPtr<AController> InstigatorController = nullptr;
};
