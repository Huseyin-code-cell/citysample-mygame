#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HealthPickupActor.generated.h"

class AMyGASPCharacter;
class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class CITYSAMPLE_API AHealthPickupActor : public AActor
{
	GENERATED_BODY()

public:
	AHealthPickupActor();

	UFUNCTION(BlueprintPure, Category = "Health Pickup")
	float GetHealAmount() const { return HealAmount; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandlePickupOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	AMyGASPCharacter* ResolveHealthTarget(AActor* OtherActor) const;
	bool TryPickup(AMyGASPCharacter& HealthTarget);
	void ConsumePickup();
	void ConfigureCollision();
	void ApplyEditableComponentSettings();
	void ConfigureIdleAnimation();
	void UpdateIdleAnimation(float DeltaSeconds);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> ItemMesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraComponent> IdleNiagara = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> PickupCollision = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float HealAmount = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "cm"))
	float PickupCollisionRadius = 95.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup", meta = (AllowPrivateAccess = "true"))
	bool bOnlyPlayerCanPickup = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|VFX", meta = (AllowPrivateAccess = "true"))
	FVector IdleNiagaraRelativeOffset = FVector(0.0f, 0.0f, 28.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|VFX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> ConsumedNiagaraSystem = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Audio", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USoundBase> PickupSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float PickupSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Audio", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	float PickupSoundPitch = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Animation", meta = (AllowPrivateAccess = "true"))
	bool bEnableFloatingAnimation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "cm"))
	float FloatAmplitude = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Animation", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", ForceUnits = "s"))
	float FloatCycleSeconds = 1.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Animation", meta = (AllowPrivateAccess = "true"))
	bool bEnableRotationAnimation = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health Pickup|Animation", meta = (AllowPrivateAccess = "true", ForceUnits = "deg/s"))
	FRotator IdleRotationRate = FRotator(0.0f, 72.0f, 0.0f);

private:
	bool bConsumed = false;
	float AnimationTime = 0.0f;
	FVector InitialActorLocation = FVector::ZeroVector;
};
