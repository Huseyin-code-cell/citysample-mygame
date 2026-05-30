#include "MyGame/BaseBuilding/Components/BaseStorageComponent.h"

UBaseStorageComponent::UBaseStorageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBaseStorageComponent::ConfigureStorage(const int32 NewCapacity)
{
	Capacity = FMath::Max(0, NewCapacity);
	if (Capacity <= 0)
	{
		StoredResourcesById.Reset();
	}
}

bool UBaseStorageComponent::IsStorageEnabled() const
{
	return Capacity > 0;
}

int32 UBaseStorageComponent::GetStoredAmount() const
{
	int32 StoredAmount = 0;
	for (const TPair<FName, int32>& ResourcePair : StoredResourcesById)
	{
		StoredAmount += FMath::Max(0, ResourcePair.Value);
	}

	return StoredAmount;
}

int32 UBaseStorageComponent::GetFreeCapacity() const
{
	return FMath::Max(0, Capacity - GetStoredAmount());
}

int32 UBaseStorageComponent::GetResourceAmountById(const FName ResourceId) const
{
	if (ResourceId.IsNone())
	{
		return 0;
	}

	const int32* StoredAmount = StoredResourcesById.Find(ResourceId);
	return StoredAmount ? FMath::Max(0, *StoredAmount) : 0;
}

bool UBaseStorageComponent::CanStoreAmount(const int32 Amount) const
{
	return IsStorageEnabled() && Amount > 0 && GetFreeCapacity() >= Amount;
}

bool UBaseStorageComponent::CanConsumeResourceById(const FName ResourceId, const int32 Amount) const
{
	return !ResourceId.IsNone() && Amount > 0 && GetResourceAmountById(ResourceId) >= Amount;
}

int32 UBaseStorageComponent::AddResourceById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0 || !IsStorageEnabled())
	{
		return 0;
	}

	const int32 AcceptedAmount = FMath::Min(Amount, GetFreeCapacity());
	if (AcceptedAmount <= 0)
	{
		return 0;
	}

	StoredResourcesById.FindOrAdd(ResourceId) += AcceptedAmount;
	return AcceptedAmount;
}

int32 UBaseStorageComponent::RemoveResourceById(const FName ResourceId, const int32 Amount)
{
	if (ResourceId.IsNone() || Amount <= 0)
	{
		return 0;
	}

	int32* StoredAmount = StoredResourcesById.Find(ResourceId);
	if (!StoredAmount || *StoredAmount <= 0)
	{
		return 0;
	}

	const int32 RemovedAmount = FMath::Min(Amount, *StoredAmount);
	*StoredAmount -= RemovedAmount;
	if (*StoredAmount <= 0)
	{
		StoredResourcesById.Remove(ResourceId);
	}

	return RemovedAmount;
}

void UBaseStorageComponent::GetStoredResources(TArray<FBaseStorageResourceSnapshot>& OutResources) const
{
	OutResources.Reset();
	for (const TPair<FName, int32>& ResourcePair : StoredResourcesById)
	{
		if (ResourcePair.Key.IsNone() || ResourcePair.Value <= 0)
		{
			continue;
		}

		FBaseStorageResourceSnapshot& Snapshot = OutResources.AddDefaulted_GetRef();
		Snapshot.ResourceId = ResourcePair.Key;
		Snapshot.Amount = ResourcePair.Value;
	}
}
