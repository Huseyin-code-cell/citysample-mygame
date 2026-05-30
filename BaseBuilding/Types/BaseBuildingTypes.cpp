#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"

#include "MyGame/BaseBuilding/Data/ResourceDefinition.h"

bool FBaseResourceAmount::IsValid() const
{
	return !GetResourceId().IsNone() && Amount > 0;
}

FName FBaseResourceAmount::GetResourceId() const
{
	if (Resource)
	{
		return Resource->GetResourceId();
	}

	return ResourceId;
}
