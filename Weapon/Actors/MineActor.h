#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "MineActor.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
class UWeaponDefinition;

UCLASS(Blueprintable)
class CITYSAMPLE_API AMineActor : public AActor
{
	GENERATED_BODY()

public:
	AMineActor();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Mine")
	void InitializeMine(
		UWeaponDefinition* InWeaponDefinition,
		const FWeaponMineConfig& InConfig,
		const FVector& LaunchVelocity,
		AActor* InDamageCauser,
		AController* InInstigatorController);

	UFUNCTION(BlueprintCallable, Category = "Mine")
	void Detonate();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine")
	TObjectPtr<USphereComponent> CollisionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine")
	TObjectPtr<UStaticMeshComponent> MineMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine")
	TObjectPtr<USphereComponent> TriggerComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|FX")
	TObjectPtr<UNiagaraComponent> FlightTrailComponent = nullptr;

private:
	UPROPERTY(Transient)
	TObjectPtr<UWeaponDefinition> ActiveWeaponDefinition = nullptr;

	UPROPERTY(Transient)
	FWeaponMineConfig ActiveConfig;

	UPROPERTY(Transient)
	TObjectPtr<AActor> DamageCauserActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AController> DamageInstigatorController = nullptr;

	FVector PreviousTraceLocation = FVector::ZeroVector;
	bool bIsFlying = false;
	bool bIsPlaced = false;
	bool bIsArmed = false;
	bool bHasExploded = false;

	FTimerHandle ArmTimerHandle;
	FTimerHandle FlightTimeoutTimerHandle;
	FTimerHandle AutoExplosionTimerHandle;

	void ApplyPresentationFromConfig();
	void ConfigureFlyingCollision();
	void ConfigurePlacedCollision();
	void StartFlightTrail();
	void StopFlightTrail(bool bImmediate);
	void TraceForPlacement();
	void PlaceMine(const FVector& Location, const FVector& SurfaceNormal);
	void ArmMine();
	void HandleFlightTimeout();
	void ApplyExplosionDamageAndImpulse(const FVector& ExplosionLocation) const;
	bool ShouldIgnoreTriggerActor(const AActor* OtherActor) const;

	UFUNCTION()
	void HandleTriggerOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
