#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ProjectilePoolSubsystem.generated.h"

class AWeaponProjectile;

UCLASS()
class CITYSAMPLE_API UProjectilePoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	AWeaponProjectile* AcquireProjectile();
	void ReleaseProjectile(AWeaponProjectile* Projectile);
	void ConfigureProjectileCollisionIgnores(AWeaponProjectile* Projectile);

	int32 GetWarmPoolSize() const
	{
		return WarmPoolSize;
	}

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Projectile Pool", meta = (ClampMin = "1"))
	int32 WarmPoolSize = 50;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<AWeaponProjectile>> ProjectilePool;

	bool bPoolInitialized = false;

	void EnsurePoolInitialized();
	AWeaponProjectile* SpawnPooledProjectile() const;
};
