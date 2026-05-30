#include "MyGame/Data/MyGameRuntimeFXSettings.h"

#include "MyGame/Data/MyGameRuntimeFXDataAssets.h"

const UMyGameRuntimeFXSettings* UMyGameRuntimeFXSettings::Get()
{
	return GetDefault<UMyGameRuntimeFXSettings>();
}

UMyCombatImpactFXDataAsset* UMyGameRuntimeFXSettings::LoadCombatImpactFX() const
{
	return CombatImpactFX.IsNull() ? nullptr : CombatImpactFX.LoadSynchronous();
}

UMyVehicleGlassDamageDataAsset* UMyGameRuntimeFXSettings::LoadVehicleGlassDamage() const
{
	return VehicleGlassDamage.IsNull() ? nullptr : VehicleGlassDamage.LoadSynchronous();
}

UMyVehicleExplosionVisualsDataAsset* UMyGameRuntimeFXSettings::LoadVehicleExplosionVisuals() const
{
	return VehicleExplosionVisuals.IsNull() ? nullptr : VehicleExplosionVisuals.LoadSynchronous();
}
