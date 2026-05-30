#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DroppedWeaponActor.generated.h"

class UBoxComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class CITYSAMPLE_API ADroppedWeaponActor : public AActor
{
	GENERATED_BODY()

public:
	ADroppedWeaponActor();

	void InitializeDroppedWeapon(
		UStaticMesh* InStaticMesh,
		const FTransform& InVisualWorldTransform,
		const FVector& InLinearImpulse,
		const FVector& InAngularImpulseDegrees,
		float InLifeSpanSeconds);

private:
	UPROPERTY(VisibleAnywhere, Category = "Dropped Weapon")
	TObjectPtr<UBoxComponent> PhysicsCollision = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Dropped Weapon")
	TObjectPtr<UStaticMeshComponent> VisualMesh = nullptr;
};
