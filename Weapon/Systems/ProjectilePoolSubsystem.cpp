#include "MyGame/Weapon/Systems/ProjectilePoolSubsystem.h"

#include "MyGame/Weapon/Actors/WeaponProjectile.h"

void UProjectilePoolSubsystem::Deinitialize()
{
	for (AWeaponProjectile* Projectile : ProjectilePool)
	{
		if (IsValid(Projectile))
		{
			Projectile->Destroy();
		}
	}

	ProjectilePool.Reset();
	bPoolInitialized = false;

	Super::Deinitialize();
}

AWeaponProjectile* UProjectilePoolSubsystem::AcquireProjectile()
{
	EnsurePoolInitialized();

	for (AWeaponProjectile* Projectile : ProjectilePool)
	{
		if (IsValid(Projectile) && Projectile->IsAvailableForReuse())
		{
			return Projectile;
		}
	}

		return nullptr;
}

void UProjectilePoolSubsystem::ReleaseProjectile(AWeaponProjectile* Projectile)
{
	if (!IsValid(Projectile))
	{
		return;
	}

	if (!ProjectilePool.Contains(Projectile))
	{
		ProjectilePool.Add(Projectile);
	}
}

void UProjectilePoolSubsystem::ConfigureProjectileCollisionIgnores(AWeaponProjectile* Projectile)
{
	if (!IsValid(Projectile))
	{
		return;
	}

	for (AWeaponProjectile* OtherProjectile : ProjectilePool)
	{
		if (!IsValid(OtherProjectile) || OtherProjectile == Projectile)
		{
			continue;
		}

		Projectile->IgnoreProjectile(OtherProjectile, true);
		OtherProjectile->IgnoreProjectile(Projectile, true);
	}
}

void UProjectilePoolSubsystem::EnsurePoolInitialized()
{
	if (!GetWorld())
	{
		return;
	}

	ProjectilePool.RemoveAll([](const TObjectPtr<AWeaponProjectile>& Projectile) { return !IsValid(Projectile); });

	while (ProjectilePool.Num() < WarmPoolSize)
	{
		if (AWeaponProjectile* Projectile = SpawnPooledProjectile())
		{
			ProjectilePool.Add(Projectile);
		}
		else
		{
			break;
		}
	}

	if (!bPoolInitialized)
	{
		bPoolInitialized = ProjectilePool.Num() == WarmPoolSize;
			}
}

AWeaponProjectile* UProjectilePoolSubsystem::SpawnPooledProjectile() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.ObjectFlags |= RF_Transient;

	return World->SpawnActor<AWeaponProjectile>(
		AWeaponProjectile::StaticClass(),
		FVector(0.0f, 0.0f, -100000.0f),
		FRotator::ZeroRotator,
		SpawnParameters);
}

