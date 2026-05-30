#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "WeaponProjectile.generated.h"

class UNiagaraComponent;
class UParticleSystemComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
class UProjectilePoolSubsystem;

UCLASS()
class CITYSAMPLE_API AWeaponProjectile : public AActor
{
	GENERATED_BODY()

public:
	AWeaponProjectile();
	virtual void Tick(float DeltaSeconds) override;

	void ActivateProjectile(const FWeaponProjectileLaunchParams& LaunchParams, UProjectilePoolSubsystem* InOwningPoolSubsystem);
	void ReleaseToPool();
	void IgnoreProjectile(AWeaponProjectile* OtherProjectile, bool bShouldIgnore);

	bool IsAvailableForReuse() const
	{
		return !bIsActive;
	}

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> CollisionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> ProjectileMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UNiagaraComponent> NiagaraTrailComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UParticleSystemComponent> CascadeTrailComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent = nullptr;

private:
	UPROPERTY(Transient)
	TObjectPtr<UProjectilePoolSubsystem> OwningPoolSubsystem = nullptr;

	UPROPERTY(Transient)
	FWeaponProjectileConfig ActiveProjectileConfig;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponDefinition> ActiveWeaponDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> DamageCauserActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AController> DamageInstigatorController = nullptr;

	UPROPERTY(Transient)
	FVector PreviousTraceLocation = FVector::ZeroVector;

	bool bHasPlayedNearMissAudio = false;

	FTimerHandle LifetimeTimerHandle;
	bool bIsActive = false;

	void ApplyPresentationFromConfig();
	void DeactivateProjectileInternal();
	void HandleLifetimeExpired();
	void TraceForImpact();
	void TryPlayNearMissAudio(const FVector& SegmentStart, const FVector& SegmentEnd);
	void SpawnImpactEffects(const FHitResult& HitResult, AActor* DamageTargetActor) const;
	void ApplyDamageAndImpulse(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& HitResult) const;
	AActor* ResolveDamageTargetActor(AActor* HitActor) const;
	bool TryResolvePreciseOverlapHit(AActor* OtherActor, UPrimitiveComponent* OtherComp, FHitResult& OutHit) const;
	void ResolveProjectileImpact(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& HitResult);

	UFUNCTION()
	void HandleProjectileHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& HitResult);

	UFUNCTION()
	void HandleProjectileOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
