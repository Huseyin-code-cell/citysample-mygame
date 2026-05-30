#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MyGameRuntimeFXSettings.generated.h"

class UMyCombatImpactFXDataAsset;
class UMyVehicleExplosionVisualsDataAsset;
class UMyVehicleGlassDamageDataAsset;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "MyGame Runtime FX"))
class CITYSAMPLE_API UMyGameRuntimeFXSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TSoftObjectPtr<UMyCombatImpactFXDataAsset> CombatImpactFX;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TSoftObjectPtr<UMyVehicleGlassDamageDataAsset> VehicleGlassDamage;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TSoftObjectPtr<UMyVehicleExplosionVisualsDataAsset> VehicleExplosionVisuals;

	static const UMyGameRuntimeFXSettings* Get();

	UMyCombatImpactFXDataAsset* LoadCombatImpactFX() const;
	UMyVehicleGlassDamageDataAsset* LoadVehicleGlassDamage() const;
	UMyVehicleExplosionVisualsDataAsset* LoadVehicleExplosionVisuals() const;
};
