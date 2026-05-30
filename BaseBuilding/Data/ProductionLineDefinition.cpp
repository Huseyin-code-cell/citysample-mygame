#include "MyGame/BaseBuilding/Data/ProductionLineDefinition.h"

FPrimaryAssetId UProductionLineDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("ProductionLineDefinition"), GetFName());
}

FName UProductionLineDefinition::GetLineId() const
{
	return LineId;
}
