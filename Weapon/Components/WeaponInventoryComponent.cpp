#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"

namespace WeaponInventoryPaths
{
	static constexpr TCHAR EngineSphereMesh[] = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	static constexpr TCHAR EngineCylinderMesh[] = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	static constexpr TCHAR DefaultMineDefinition[] = TEXT("/Game/GAME/Weapons/Definitions/WD_Mine.WD_Mine");

	static constexpr TCHAR PistolSkeletalMesh[] = TEXT("/Game/Weapons/Pistol/Meshes/SKM_Pistol.SKM_Pistol");
	static constexpr TCHAR PistolStaticMesh[] = TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol");
	static constexpr TCHAR PistolFireSound[] = TEXT("/Game/GAME/NPC/Sound/Pistol/pistolshot.pistolshot");
	static constexpr TCHAR PistolReloadAnimation[] =
		TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Reload.MM_Pistol_Reload");
	static constexpr TCHAR PistolAirborneFireMontage[] =
		TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Fire_Montage.MM_Pistol_Fire_Montage");

	static constexpr TCHAR RifleSkeletalMesh[] = TEXT("/Game/Weapons/Rifle/Meshes/SKM_Rifle.SKM_Rifle");
	static constexpr TCHAR RifleStaticMesh[] = TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle");
	static constexpr TCHAR RifleFireSound[] = TEXT("/Game/GAME/Sound/Rifle/AttackSound/RifleSound_fix.RifleSound_fix");
	static constexpr TCHAR RifleReloadMontage[] =
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload_Montage.MM_Rifle_Reload_Montage");
	static constexpr TCHAR RifleAirborneFireMontage[] =
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_FireFix_Montage.MM_Rifle_FireFix_Montage");

	static constexpr TCHAR LauncherSkeletalMesh[] =
		TEXT("/Game/Weapons/GrenadeLauncher/Meshes/SKM_GrenadeLauncher.SKM_GrenadeLauncher");
	static constexpr TCHAR LauncherStaticMesh[] =
		TEXT("/Game/Weapons/GrenadeLauncher/Meshes/SM_GrenadeLauncher.SM_GrenadeLauncher");
	static constexpr TCHAR LauncherProjectileMesh[] =
		TEXT("/Game/Weapons/GrenadeLauncher/Meshes/FirstPersonProjectileMesh.FirstPersonProjectileMesh");
	static constexpr TCHAR LauncherFireSound[] =
		TEXT("/Game/Weapons/GrenadeLauncher/Audio/FirstPersonTemplateWeaponFire02.FirstPersonTemplateWeaponFire02");

	static constexpr TCHAR BulletMuzzleFlash[] =
		TEXT("/Game/ParagonDrongo/FX/Particles/Abilities/Primary/FX/P_Drongo_Primary_MuzzleFlash.P_Drongo_Primary_MuzzleFlash");
	static constexpr TCHAR BulletTrail[] =
		TEXT("/Game/ParagonDrongo/FX/Particles/Abilities/Primary/FX/P_Drongo_Primary_Projectle_Trail.P_Drongo_Primary_Projectle_Trail");
	static constexpr TCHAR BulletImpact[] =
		TEXT("/Game/ParagonDrongo/FX/Particles/Abilities/Primary/FX/P_Drongo_Primary_Hit_World.P_Drongo_Primary_Hit_World");

	static constexpr TCHAR GrenadeTrail[] =
		TEXT("/Game/ParagonDrongo/FX/Particles/Abilities/Grenade/FX/P_Drongo_GrenadeTrail.P_Drongo_GrenadeTrail");
	static constexpr TCHAR GrenadeExplosion[] =
		TEXT("/Game/ParagonDrongo/FX/Particles/Abilities/Grenade/FX/P_Drongo_Grenade_EndExplosion.P_Drongo_Grenade_EndExplosion");
}

namespace
{
	template <typename TObjectType>
	TObjectType* LoadWeaponAsset(const TCHAR* AssetPath)
	{
		return LoadObject<TObjectType>(nullptr, AssetPath);
	}
}

UWeaponInventoryComponent::UWeaponInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DefaultMineDefinition = TSoftObjectPtr<UWeaponDefinition>(FSoftObjectPath(WeaponInventoryPaths::DefaultMineDefinition));
}

void UWeaponInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	InitializeSlots();
	PopulateStartupLoadout();
	EnsureDefaultMineSlot();
}

UWeaponDefinition* UWeaponInventoryComponent::GetActiveWeapon() const
{
	return IsValidSlotIndex(ActiveSlotIndex) ? WeaponSlots[ActiveSlotIndex].WeaponDefinition.Get() : nullptr;
}

EWeaponState UWeaponInventoryComponent::GetActiveWeaponState() const
{
	if (const UWeaponDefinition* ActiveWeapon = GetActiveWeapon())
	{
		return ActiveWeapon->PresentationState;
	}

	return EWeaponState::Unarmed;
}

int32 UWeaponInventoryComponent::GetActiveMagazineAmmo() const
{
	return IsValidSlotIndex(ActiveSlotIndex) ? WeaponSlots[ActiveSlotIndex].CurrentMagazineAmmo : 0;
}

int32 UWeaponInventoryComponent::GetActiveReserveAmmo() const
{
	return IsValidSlotIndex(ActiveSlotIndex) ? WeaponSlots[ActiveSlotIndex].ReserveAmmo : 0;
}

bool UWeaponInventoryComponent::HasActiveWeapon() const
{
	return GetActiveWeapon() != nullptr;
}

bool UWeaponInventoryComponent::SelectSlot(int32 SlotIndex)
{
	if (!SlotHasWeapon(SlotIndex))
	{
		return false;
	}

	if (ActiveSlotIndex == SlotIndex)
	{
		UnequipActiveWeapon();
		return true;
	}

	SetActiveSlotIndex(SlotIndex);
	return true;
}

bool UWeaponInventoryComponent::SelectNextWeapon()
{
	const int32 CurrentIndex = ActiveSlotIndex == INDEX_NONE ? -1 : ActiveSlotIndex;
	const int32 NextIndex = FindNextOccupiedSlot(CurrentIndex, true);
	if (NextIndex == INDEX_NONE)
	{
		return false;
	}

	SetActiveSlotIndex(NextIndex);
	return true;
}

bool UWeaponInventoryComponent::SelectPreviousWeapon()
{
	const int32 CurrentIndex = ActiveSlotIndex == INDEX_NONE ? NumSlots : ActiveSlotIndex;
	const int32 PreviousIndex = FindNextOccupiedSlot(CurrentIndex, false);
	if (PreviousIndex == INDEX_NONE)
	{
		return false;
	}

	SetActiveSlotIndex(PreviousIndex);
	return true;
}

void UWeaponInventoryComponent::UnequipActiveWeapon()
{
	SetActiveSlotIndex(INDEX_NONE);
}

bool UWeaponInventoryComponent::TryAddWeaponDefinition(
	UWeaponDefinition* WeaponDefinition,
	int32 MagazineAmmo,
	int32 ReserveAmmo,
	int32 PreferredSlotIndex)
{
	if (!IsValid(WeaponDefinition))
	{
		return false;
	}

	if (WeaponDefinition->WeaponId != NAME_None)
	{
		const int32 ExistingIndex = FindWeaponSlotById(WeaponDefinition->WeaponId);
		if (ExistingIndex != INDEX_NONE)
		{
			FWeaponSlotRuntimeData& ExistingSlot = WeaponSlots[ExistingIndex];
			ExistingSlot.ReserveAmmo += FMath::Max(0, ReserveAmmo);

			if (MagazineAmmo > ExistingSlot.CurrentMagazineAmmo)
			{
				ExistingSlot.CurrentMagazineAmmo = FMath::Clamp(MagazineAmmo, 0, WeaponDefinition->MagazineCapacity);
			}

			BroadcastAmmoChanged(ExistingSlot);
			return true;
		}
	}

	int32 TargetSlotIndex = PreferredSlotIndex;
	if (!IsValidSlotIndex(TargetSlotIndex) || SlotHasWeapon(TargetSlotIndex))
	{
		TargetSlotIndex = IsValidSlotIndex(WeaponDefinition->PreferredSlotIndex) && !SlotHasWeapon(WeaponDefinition->PreferredSlotIndex)
			                  ? WeaponDefinition->PreferredSlotIndex
			                  : FindFirstEmptySlot();
	}

	if (!IsValidSlotIndex(TargetSlotIndex))
	{
				return false;
	}

	FWeaponSlotRuntimeData& TargetSlot = WeaponSlots[TargetSlotIndex];
	TargetSlot.WeaponDefinition = WeaponDefinition;
	TargetSlot.CurrentMagazineAmmo = FMath::Clamp(
		MagazineAmmo >= 0 ? MagazineAmmo : WeaponDefinition->MagazineCapacity,
		0,
		WeaponDefinition->MagazineCapacity);
	TargetSlot.ReserveAmmo = FMath::Max(0, ReserveAmmo >= 0 ? ReserveAmmo : WeaponDefinition->InitialReserveAmmo);
	BroadcastAmmoChanged(TargetSlot);

	return true;
}

bool UWeaponInventoryComponent::ConsumeAmmoForShot()
{
	if (!IsValidSlotIndex(ActiveSlotIndex))
	{
		return false;
	}

	FWeaponSlotRuntimeData& ActiveSlot = WeaponSlots[ActiveSlotIndex];
	if (!ActiveSlot.HasWeapon() || ActiveSlot.CurrentMagazineAmmo <= 0)
	{
		return false;
	}

	--ActiveSlot.CurrentMagazineAmmo;
	BroadcastAmmoChanged(ActiveSlot);
	return true;
}

bool UWeaponInventoryComponent::CanReloadActiveWeapon() const
{
	if (!IsValidSlotIndex(ActiveSlotIndex))
	{
		return false;
	}

	const FWeaponSlotRuntimeData& ActiveSlot = WeaponSlots[ActiveSlotIndex];
	const UWeaponDefinition* ActiveWeapon = ActiveSlot.WeaponDefinition.Get();
	return IsValid(ActiveWeapon) &&
		ActiveSlot.CurrentMagazineAmmo < ActiveWeapon->MagazineCapacity &&
		ActiveSlot.ReserveAmmo > 0;
}

bool UWeaponInventoryComponent::ReloadActiveWeapon()
{
	if (!CanReloadActiveWeapon())
	{
		return false;
	}

	FWeaponSlotRuntimeData& ActiveSlot = WeaponSlots[ActiveSlotIndex];
	UWeaponDefinition* ActiveWeapon = ActiveSlot.WeaponDefinition.Get();
	const int32 MissingAmmo = ActiveWeapon->MagazineCapacity - ActiveSlot.CurrentMagazineAmmo;
	const int32 AmmoToTransfer = FMath::Min(MissingAmmo, ActiveSlot.ReserveAmmo);

	ActiveSlot.CurrentMagazineAmmo += AmmoToTransfer;
	ActiveSlot.ReserveAmmo -= AmmoToTransfer;
	BroadcastAmmoChanged(ActiveSlot);
	return true;
}

bool UWeaponInventoryComponent::CheatFillActiveWeaponAmmo()
{
	if (!IsValidSlotIndex(ActiveSlotIndex))
	{
		return false;
	}

	FWeaponSlotRuntimeData& ActiveSlot = WeaponSlots[ActiveSlotIndex];
	UWeaponDefinition* ActiveWeapon = ActiveSlot.WeaponDefinition.Get();
	if (!IsValid(ActiveWeapon))
	{
		return false;
	}

	ActiveSlot.CurrentMagazineAmmo = FMath::Max(0, ActiveWeapon->MagazineCapacity);
	ActiveSlot.ReserveAmmo = FMath::Max(ActiveSlot.ReserveAmmo, ActiveWeapon->InitialReserveAmmo);
	BroadcastAmmoChanged(ActiveSlot);
	return true;
}

bool UWeaponInventoryComponent::CheatFillAllWeaponAmmo()
{
	bool bChangedAnyWeapon = false;
	for (FWeaponSlotRuntimeData& SlotData : WeaponSlots)
	{
		UWeaponDefinition* WeaponDefinition = SlotData.WeaponDefinition.Get();
		if (!IsValid(WeaponDefinition))
		{
			continue;
		}

		SlotData.CurrentMagazineAmmo = FMath::Max(0, WeaponDefinition->MagazineCapacity);
		SlotData.ReserveAmmo = FMath::Max(SlotData.ReserveAmmo, WeaponDefinition->InitialReserveAmmo);
		BroadcastAmmoChanged(SlotData);
		bChangedAnyWeapon = true;
	}

	return bChangedAnyWeapon;
}

void UWeaponInventoryComponent::InitializeSlots()
{
	NumSlots = FMath::Clamp(NumSlots, 1, 6);
	WeaponSlots.SetNum(NumSlots);
}

void UWeaponInventoryComponent::PopulateStartupLoadout()
{
	if (!bAutoPopulateDefaultLoadout || HasAnyWeaponInInventory())
	{
		return;
	}

	if (StartupLoadoutDefinitions.Num() > 0)
	{
		for (UWeaponDefinition* Definition : StartupLoadoutDefinitions)
		{
			TryAddWeaponDefinition(Definition);
		}
		return;
	}

	CreateFallbackLoadout();
}

void UWeaponInventoryComponent::SetActiveSlotIndex(int32 NewActiveSlotIndex)
{
	const UWeaponDefinition* OldWeapon = GetActiveWeapon();
	const int32 PreviousActiveSlotIndex = ActiveSlotIndex;

	if (NewActiveSlotIndex != INDEX_NONE && !SlotHasWeapon(NewActiveSlotIndex))
	{
		return;
	}

	ActiveSlotIndex = NewActiveSlotIndex;

	OnActiveWeaponChanged.Broadcast(
		const_cast<UWeaponDefinition*>(OldWeapon),
		GetActiveWeapon(),
		ActiveSlotIndex);

	}

void UWeaponInventoryComponent::BroadcastAmmoChanged(const FWeaponSlotRuntimeData& SlotData) const
{
	if (!SlotData.HasWeapon())
	{
		return;
	}

	const_cast<UWeaponInventoryComponent*>(this)->OnWeaponAmmoChanged.Broadcast(
		SlotData.WeaponDefinition.Get(),
		SlotData.CurrentMagazineAmmo,
		SlotData.ReserveAmmo);
}

int32 UWeaponInventoryComponent::FindFirstEmptySlot() const
{
	for (int32 SlotIndex = 0; SlotIndex < WeaponSlots.Num(); ++SlotIndex)
	{
		if (!SlotHasWeapon(SlotIndex))
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

int32 UWeaponInventoryComponent::FindWeaponSlotById(FName WeaponId) const
{
	if (WeaponId == NAME_None)
	{
		return INDEX_NONE;
	}

	for (int32 SlotIndex = 0; SlotIndex < WeaponSlots.Num(); ++SlotIndex)
	{
		const UWeaponDefinition* Candidate = WeaponSlots[SlotIndex].WeaponDefinition.Get();
		if (IsValid(Candidate) && Candidate->WeaponId == WeaponId)
		{
			return SlotIndex;
		}
	}

	return INDEX_NONE;
}

int32 UWeaponInventoryComponent::FindNextOccupiedSlot(int32 StartingIndex, bool bForward) const
{
	if (!HasAnyWeaponInInventory())
	{
		return INDEX_NONE;
	}

	const int32 Direction = bForward ? 1 : -1;
	const int32 SearchStart = FMath::Clamp(StartingIndex, -1, NumSlots);

	for (int32 Step = 1; Step <= NumSlots; ++Step)
	{
		int32 CandidateIndex = SearchStart + (Direction * Step);
		while (CandidateIndex < 0)
		{
			CandidateIndex += NumSlots;
		}

		if (NumSlots > 0)
		{
			CandidateIndex %= NumSlots;
		}

		if (SlotHasWeapon(CandidateIndex))
		{
			return CandidateIndex;
		}
	}

	return INDEX_NONE;
}

bool UWeaponInventoryComponent::IsValidSlotIndex(int32 SlotIndex) const
{
	return WeaponSlots.IsValidIndex(SlotIndex);
}

bool UWeaponInventoryComponent::SlotHasWeapon(int32 SlotIndex) const
{
	return IsValidSlotIndex(SlotIndex) && WeaponSlots[SlotIndex].HasWeapon();
}

bool UWeaponInventoryComponent::HasAnyWeaponInInventory() const
{
	for (const FWeaponSlotRuntimeData& SlotData : WeaponSlots)
	{
		if (SlotData.HasWeapon())
		{
			return true;
		}
	}

	return false;
}

void UWeaponInventoryComponent::CreateFallbackLoadout()
{
	RuntimeFallbackDefinitions.Reset();

	if (UWeaponDefinition* Pistol = CreateFallbackPistolDefinition())
	{
		RuntimeFallbackDefinitions.Add(Pistol);
		TryAddWeaponDefinition(Pistol);
	}

	if (UWeaponDefinition* Rifle = CreateFallbackRifleDefinition())
	{
		RuntimeFallbackDefinitions.Add(Rifle);
		TryAddWeaponDefinition(Rifle);
	}

	if (UWeaponDefinition* Launcher = CreateFallbackLauncherDefinition())
	{
		RuntimeFallbackDefinitions.Add(Launcher);
		TryAddWeaponDefinition(Launcher);
	}
}

UWeaponDefinition* UWeaponInventoryComponent::CreateFallbackPistolDefinition()
{
	UWeaponDefinition* Definition = NewObject<UWeaponDefinition>(this, TEXT("WD_Runtime_Pistol"));
	if (!Definition)
	{
		return nullptr;
	}

	Definition->WeaponId = TEXT("Pistol");
	Definition->DisplayName = FText::FromString(TEXT("Pistol"));
	Definition->PreferredSlotIndex = 0;
	Definition->PresentationState = EWeaponState::Pistol;
	Definition->FireMode = EWeaponFireMode::SemiAutomatic;
	Definition->EquippedSkeletalMesh = LoadWeaponAsset<USkeletalMesh>(WeaponInventoryPaths::PistolSkeletalMesh);
	Definition->PickupStaticMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::PistolStaticMesh);
	Definition->MagazineCapacity = 15;
	Definition->InitialReserveAmmo = 60;
	Definition->FireInterval = 0.22f;
	Definition->SpreadAngleDegrees = 0.35f;
	Definition->FireAlignmentHalfAngleDegrees = 85.0f;
	Definition->FireSound = LoadWeaponAsset<USoundBase>(WeaponInventoryPaths::PistolFireSound);
	Definition->ReloadAnimation = LoadWeaponAsset<UAnimSequenceBase>(WeaponInventoryPaths::PistolReloadAnimation);
	Definition->AirborneFireMontage = LoadWeaponAsset<UAnimMontage>(WeaponInventoryPaths::PistolAirborneFireMontage);
	Definition->MuzzleFlash = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletMuzzleFlash);
	Definition->CameraPitchKick = 0.25f;
	Definition->CameraYawKick = 0.08f;
	Definition->ProjectileConfig.ProjectileMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::EngineSphereMesh);
	Definition->ProjectileConfig.MeshScale = FVector(0.03f);
	Definition->ProjectileConfig.InitialSpeed = 22000.0f;
	Definition->ProjectileConfig.MaxLifetimeSeconds = 1.4f;
	Definition->ProjectileConfig.CollisionRadius = 3.0f;
	Definition->ProjectileConfig.DirectDamage = 18.0f;
	Definition->ProjectileConfig.TrailEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletTrail);
	Definition->ProjectileConfig.ImpactEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletImpact);
	return Definition;
}

UWeaponDefinition* UWeaponInventoryComponent::CreateFallbackRifleDefinition()
{
	UWeaponDefinition* Definition = NewObject<UWeaponDefinition>(this, TEXT("WD_Runtime_Rifle"));
	if (!Definition)
	{
		return nullptr;
	}

	Definition->WeaponId = TEXT("Rifle");
	Definition->DisplayName = FText::FromString(TEXT("Rifle"));
	Definition->PreferredSlotIndex = 1;
	Definition->PresentationState = EWeaponState::Rifle;
	Definition->FireMode = EWeaponFireMode::Automatic;
	Definition->EquippedSkeletalMesh = LoadWeaponAsset<USkeletalMesh>(WeaponInventoryPaths::RifleSkeletalMesh);
	Definition->PickupStaticMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::RifleStaticMesh);
	Definition->MagazineCapacity = 30;
	Definition->InitialReserveAmmo = 120;
	Definition->FireInterval = 0.09f;
	Definition->SpreadAngleDegrees = 0.25f;
	Definition->FireAlignmentHalfAngleDegrees = 70.0f;
	Definition->FireSound = LoadWeaponAsset<USoundBase>(WeaponInventoryPaths::RifleFireSound);
	Definition->ReloadMontage = LoadWeaponAsset<UAnimMontage>(WeaponInventoryPaths::RifleReloadMontage);
	Definition->AirborneFireMontage = LoadWeaponAsset<UAnimMontage>(WeaponInventoryPaths::RifleAirborneFireMontage);
	Definition->MuzzleFlash = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletMuzzleFlash);
	Definition->CameraPitchKick = 0.38f;
	Definition->CameraYawKick = 0.12f;
	Definition->ProjectileConfig.ProjectileMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::EngineSphereMesh);
	Definition->ProjectileConfig.MeshScale = FVector(0.035f);
	Definition->ProjectileConfig.InitialSpeed = 26000.0f;
	Definition->ProjectileConfig.MaxLifetimeSeconds = 1.5f;
	Definition->ProjectileConfig.CollisionRadius = 3.5f;
	Definition->ProjectileConfig.DirectDamage = 28.0f;
	Definition->ProjectileConfig.TrailEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletTrail);
	Definition->ProjectileConfig.ImpactEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::BulletImpact);
	return Definition;
}

UWeaponDefinition* UWeaponInventoryComponent::CreateFallbackLauncherDefinition()
{
	UWeaponDefinition* Definition = NewObject<UWeaponDefinition>(this, TEXT("WD_Runtime_Launcher"));
	if (!Definition)
	{
		return nullptr;
	}

	Definition->WeaponId = TEXT("GrenadeLauncher");
	Definition->DisplayName = FText::FromString(TEXT("Grenade Launcher"));
	Definition->PreferredSlotIndex = 2;
	Definition->PresentationState = EWeaponState::Rifle;
	Definition->FireMode = EWeaponFireMode::SemiAutomatic;
	Definition->EquippedSkeletalMesh = LoadWeaponAsset<USkeletalMesh>(WeaponInventoryPaths::LauncherSkeletalMesh);
	Definition->PickupStaticMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::LauncherStaticMesh);
	Definition->MagazineCapacity = 1;
	Definition->InitialReserveAmmo = 10;
	Definition->FireInterval = 0.75f;
	Definition->SpreadAngleDegrees = 0.05f;
	Definition->FireAlignmentHalfAngleDegrees = 70.0f;
	Definition->FireSound = LoadWeaponAsset<USoundBase>(WeaponInventoryPaths::LauncherFireSound);
	Definition->CameraPitchKick = 0.65f;
	Definition->CameraYawKick = 0.2f;
	Definition->ProjectileConfig.ProjectileMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::LauncherProjectileMesh);
	Definition->ProjectileConfig.MeshScale = FVector(0.7f);
	Definition->ProjectileConfig.InitialSpeed = 7000.0f;
	Definition->ProjectileConfig.MaxLifetimeSeconds = 6.0f;
	Definition->ProjectileConfig.CollisionRadius = 10.0f;
	Definition->ProjectileConfig.DirectDamage = 40.0f;
	Definition->ProjectileConfig.bExplodesOnImpact = true;
	Definition->ProjectileConfig.RadialDamage = 95.0f;
	Definition->ProjectileConfig.InnerExplosionRadius = 220.0f;
	Definition->ProjectileConfig.OuterExplosionRadius = 420.0f;
	Definition->ProjectileConfig.ExplosionDamageFalloff = 1.0f;
	Definition->ProjectileConfig.PhysicsImpulseStrength = 1600.0f;
	Definition->ProjectileConfig.TrailEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::GrenadeTrail);
	Definition->ProjectileConfig.ExplosionEffect = LoadWeaponAsset<UParticleSystem>(WeaponInventoryPaths::GrenadeExplosion);
	Definition->ProjectileConfig.ExplosionSound = Definition->FireSound;
	return Definition;
}

UWeaponDefinition* UWeaponInventoryComponent::CreateFallbackMineDefinition()
{
	UMineWeaponDefinition* Definition = NewObject<UMineWeaponDefinition>(this, TEXT("WD_Runtime_Mine"));
	if (!Definition)
	{
		return nullptr;
	}

	Definition->PickupStaticMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::EngineCylinderMesh);
	Definition->MineConfig.MineMesh = Definition->PickupStaticMesh;
	Definition->MineConfig.PreviewDotMesh = LoadWeaponAsset<UStaticMesh>(WeaponInventoryPaths::EngineSphereMesh);
	Definition->MineConfig.LandingMarkerMesh = Definition->PickupStaticMesh;
	return Definition;
}

void UWeaponInventoryComponent::EnsureDefaultMineSlot()
{
	if (!bAutoAddDefaultMineToSlot)
	{
		return;
	}

	if (FindWeaponSlotById(TEXT("Mine")) != INDEX_NONE)
	{
		return;
	}

	UWeaponDefinition* MineDefinition = DefaultMineDefinition.LoadSynchronous();
	if (!IsValid(MineDefinition))
	{
		MineDefinition = CreateFallbackMineDefinition();
		if (IsValid(MineDefinition))
		{
			RuntimeFallbackDefinitions.Add(MineDefinition);
		}
	}

	if (!IsValid(MineDefinition) || !MineDefinition->IsThrowableMine())
	{
		return;
	}

	TryAddWeaponDefinition(
		MineDefinition,
		MineDefinition->MagazineCapacity,
		MineDefinition->InitialReserveAmmo,
		DefaultMineSlotIndex);
}

