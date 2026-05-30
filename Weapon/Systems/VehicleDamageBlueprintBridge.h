#pragma once

#include "CoreMinimal.h"

struct FHitResult;

class UWorld;

namespace VehicleDamageBlueprintBridge
{
	bool TryApplyVehicleWeaponTrace(UWorld* World, const FHitResult& HitResult, const FVector& ShotDirection);
}
