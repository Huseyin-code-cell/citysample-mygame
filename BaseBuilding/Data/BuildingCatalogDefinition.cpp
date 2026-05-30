#include "MyGame/BaseBuilding/Data/BuildingCatalogDefinition.h"

#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"

FPrimaryAssetId UBuildingCatalogDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("BinaKatalogu"), GetFName());
}

UBuildingDefinition* UBuildingCatalogDefinition::GetDefaultBuildingDefinition() const
{
	if (Buildings.IsEmpty())
	{
		return nullptr;
	}

	if (Buildings.IsValidIndex(DefaultBuildingIndex) && Buildings[DefaultBuildingIndex])
	{
		return Buildings[DefaultBuildingIndex];
	}

	for (UBuildingDefinition* BuildingDefinition : Buildings)
	{
		if (BuildingDefinition)
		{
			return BuildingDefinition;
		}
	}

	return nullptr;
}

UBuildingPieceDefinition* UBuildingCatalogDefinition::GetDefaultBuildingPieceDefinition() const
{
	if (BuildingPieces.IsEmpty())
	{
		return nullptr;
	}

	if (BuildingPieces.IsValidIndex(DefaultBuildingPieceIndex) && BuildingPieces[DefaultBuildingPieceIndex])
	{
		return BuildingPieces[DefaultBuildingPieceIndex];
	}

	for (UBuildingPieceDefinition* PieceDefinition : BuildingPieces)
	{
		if (PieceDefinition)
		{
			return PieceDefinition;
		}
	}

	return nullptr;
}
