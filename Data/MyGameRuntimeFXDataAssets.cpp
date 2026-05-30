#include "MyGame/Data/MyGameRuntimeFXDataAssets.h"

#include "Engine/StaticMesh.h"

UStaticMesh* UMyVehicleExplosionVisualsDataAsset::ResolveWreckMesh(const FName VehicleAssetId) const
{
	if (VehicleAssetId.IsNone())
	{
		return nullptr;
	}

	const FString RequestedId = VehicleAssetId.ToString();
	for (const FMyVehicleExplosionWreckMeshEntry& Entry : WreckMeshes)
	{
		if (!Entry.VehicleAssetId.IsNone() &&
			Entry.VehicleAssetId.ToString().Equals(RequestedId, ESearchCase::IgnoreCase))
		{
			return Entry.WreckMesh;
		}
	}

	return nullptr;
}
