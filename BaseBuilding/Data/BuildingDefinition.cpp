#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"

FPrimaryAssetId UBuildingDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("BaseBuilding")), GetBuildingId());
}

FName UBuildingDefinition::GetBuildingId() const
{
	return BuildingId.IsNone() ? GetFName() : BuildingId;
}
