#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponPickupActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UWeaponDefinition;

UCLASS()
class CITYSAMPLE_API AWeaponPickupActor : public AActor
{
	GENERATED_BODY()

public:
	AWeaponPickupActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category = "Weapon Pickup")
	void InitializePickup(UWeaponDefinition* InWeaponDefinition, int32 InMagazineAmmo, int32 InReserveAmmo);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Pickup")
	TObjectPtr<USphereComponent> PickupCollision = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon Pickup")
	TObjectPtr<UStaticMeshComponent> PickupMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Pickup")
	TObjectPtr<UWeaponDefinition> WeaponDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Pickup", meta = (ClampMin = "0"))
	int32 CurrentMagazineAmmo = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon Pickup", meta = (ClampMin = "0"))
	int32 ReserveAmmo = 0;

private:
	void RefreshPickupVisuals();

	UFUNCTION()
	void HandlePickupOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
