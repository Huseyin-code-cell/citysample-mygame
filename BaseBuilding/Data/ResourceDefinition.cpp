#include "MyGame/BaseBuilding/Data/ResourceDefinition.h"

FPrimaryAssetId UResourceDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("BaseResource")), GetResourceId());
}

FName UResourceDefinition::GetResourceId() const
{
	return ResourceId.IsNone() ? GetFName() : ResourceId;
}
