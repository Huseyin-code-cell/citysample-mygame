#include "MyGame/Codex/UI/CodexWeaponHUDDataAsset.h"

#include "MyGame/Weapon/WeaponDefinition.h"

const FCodexWeaponHUDEntry& UCodexWeaponHUDDataAsset::ResolveEntry(
	const int32 WeaponSlotIndex,
	const UWeaponDefinition* WeaponDefinition) const
{
	if (WeaponDefinition && WeaponDefinition->WeaponId != NAME_None)
	{
		for (const FCodexWeaponHUDEntry& Entry : WeaponEntries)
		{
			if (Entry.WeaponId != NAME_None && Entry.WeaponId == WeaponDefinition->WeaponId)
			{
				return Entry;
			}
		}
	}

	for (const FCodexWeaponHUDEntry& Entry : WeaponEntries)
	{
		if (Entry.WeaponSlotIndex == WeaponSlotIndex)
		{
			return Entry;
		}
	}

	if (WeaponSlotIndex != INDEX_NONE)
	{
		for (const FCodexWeaponHUDEntry& Entry : WeaponEntries)
		{
			if (Entry.WeaponSlotIndex == INDEX_NONE)
			{
				return Entry;
			}
		}
	}

	return EmptyEntry();
}

const FCodexWeaponHUDEntry& UCodexWeaponHUDDataAsset::EmptyEntry()
{
	static const FCodexWeaponHUDEntry Entry;
	return Entry;
}
