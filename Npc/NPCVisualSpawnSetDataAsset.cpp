#include "MyGame/Npc/NPCVisualSpawnSetDataAsset.h"

bool FNPCVisualSpawnSetEntry::HasValidVisualSelection() const
{
	if (VisualMode == ENPCVisualMode::CrowdRandom)
	{
		return true;
	}

	if (VisualMode == ENPCVisualMode::OutfitSet && OutfitSet)
	{
		return true;
	}

	return VisualProfile != nullptr;
}

const FNPCVisualSpawnSetEntry* UNPCVisualSpawnSetDataAsset::ResolveEntry(const int32 Seed) const
{
	if (Entries.IsEmpty())
	{
		return nullptr;
	}

	int32 TotalWeight = 0;
	for (const FNPCVisualSpawnSetEntry& Entry : Entries)
	{
		if (!Entry.HasValidVisualSelection())
		{
			continue;
		}

		TotalWeight += FMath::Max(0, Entry.Weight);
	}

	if (TotalWeight <= 0)
	{
		return nullptr;
	}

	const int32 RandomValue = static_cast<int32>(static_cast<uint32>(Seed) % static_cast<uint32>(TotalWeight));

	int32 Threshold = 0;
	for (const FNPCVisualSpawnSetEntry& Entry : Entries)
	{
		if (!Entry.HasValidVisualSelection())
		{
			continue;
		}

		Threshold += FMath::Max(0, Entry.Weight);
		if (RandomValue < Threshold)
		{
			return &Entry;
		}
	}

	return nullptr;
}
