#include "MyGame/BaseBuilding/Data/ProductionRecipeDefinition.h"

#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/ProductionStationDefinition.h"

FPrimaryAssetId UProductionRecipeDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("BaseProductionRecipe")), GetRecipeId());
}

FName UProductionRecipeDefinition::GetRecipeId() const
{
	return RecipeId.IsNone() ? GetFName() : RecipeId;
}

bool UProductionRecipeDefinition::CanRunOnBuildingDefinition(const UBuildingDefinition* CandidateDefinition) const
{
	if (!CandidateDefinition)
	{
		return false;
	}

	if (AllowedBuildingDefinitions.Num() > 0)
	{
		bool bAllowedBuilding = false;
		const FName CandidateId = CandidateDefinition->GetBuildingId();
		for (const UBuildingDefinition* AllowedDefinition : AllowedBuildingDefinitions)
		{
			if (!AllowedDefinition)
			{
				continue;
			}

			if (AllowedDefinition == CandidateDefinition || AllowedDefinition->GetBuildingId() == CandidateId)
			{
				bAllowedBuilding = true;
				break;
			}
		}

		if (!bAllowedBuilding)
		{
			return false;
		}
	}

	if (RequiredStationTags.Num() == 0)
	{
		return true;
	}

	const UProductionStationDefinition* StationDefinition = CandidateDefinition->ProductionStation;
	if (!StationDefinition)
	{
		return false;
	}

	for (const FName RequiredStationTag : RequiredStationTags)
	{
		if (!RequiredStationTag.IsNone() && !StationDefinition->HasStationTag(RequiredStationTag))
		{
			return false;
		}
	}

	return true;
}
