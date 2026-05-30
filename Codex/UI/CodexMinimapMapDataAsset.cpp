#include "MyGame/Codex/UI/CodexMinimapMapDataAsset.h"

#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

UCodexMinimapMapDataAsset::UCodexMinimapMapDataAsset()
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MapSurfaceMaterialFinder(
		TEXT("/Game/GAME/Codex/UI/Minimap/Materials/M_Codex_Minimap_Surface.M_Codex_Minimap_Surface"));
	if (MapSurfaceMaterialFinder.Succeeded())
	{
		MapSurfaceMaterial = MapSurfaceMaterialFinder.Object;
	}
}

FVector2D UCodexMinimapMapDataAsset::GetResolvedWorldCenter() const
{
	if (!bUseExplicitWorldBounds)
	{
		return WorldCenter;
	}

	const FVector2D Min(FMath::Min(WorldMin.X, WorldMax.X), FMath::Min(WorldMin.Y, WorldMax.Y));
	const FVector2D Max(FMath::Max(WorldMin.X, WorldMax.X), FMath::Max(WorldMin.Y, WorldMax.Y));
	return (Min + Max) * 0.5f;
}

FVector2D UCodexMinimapMapDataAsset::GetResolvedWorldSize() const
{
	if (!bUseExplicitWorldBounds)
	{
		return FVector2D(FMath::Max(1.0f, WorldSize.X), FMath::Max(1.0f, WorldSize.Y));
	}

	const FVector2D Min(FMath::Min(WorldMin.X, WorldMax.X), FMath::Min(WorldMin.Y, WorldMax.Y));
	const FVector2D Max(FMath::Max(WorldMin.X, WorldMax.X), FMath::Max(WorldMin.Y, WorldMax.Y));
	return FVector2D(FMath::Max(1.0f, Max.X - Min.X), FMath::Max(1.0f, Max.Y - Min.Y));
}
