#include "MyGame/BaseBuilding/Data/ProductionStationDefinition.h"

FPrimaryAssetId UProductionStationDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("BaseProductionStation")), GetStationId());
}

FName UProductionStationDefinition::GetStationId() const
{
	return StationId.IsNone() ? GetFName() : StationId;
}

bool UProductionStationDefinition::HasStationTag(const FName StationTag) const
{
	return !StationTag.IsNone() && StationTags.Contains(StationTag);
}
