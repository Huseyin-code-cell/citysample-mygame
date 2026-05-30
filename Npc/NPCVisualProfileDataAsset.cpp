#include "MyGame/Npc/NPCVisualProfileDataAsset.h"

#include "Crowd/CrowdPresetDataAsset.h"
#include "MyGame/Npc/NPCModularAppearanceDataAsset.h"

bool UNPCVisualProfileDataAsset::UsesCrowdFullRandom() const
{
	return VisualMode == ENPCVisualProfileMode::CrowdFullRandom;
}

bool UNPCVisualProfileDataAsset::UsesExplicitCrowdAppearance() const
{
	return VisualMode == ENPCVisualProfileMode::CrowdPresetPool ||
		(VisualMode == ENPCVisualProfileMode::CrowdFixedOptions && bUseFixedCrowdOptions);
}

bool UNPCVisualProfileDataAsset::UsesModularAppearance() const
{
	return VisualMode == ENPCVisualProfileMode::ModularAppearance;
}

bool UNPCVisualProfileDataAsset::HasAnyAppearanceOverride() const
{
	if (UsesModularAppearance())
	{
		return ModularAppearanceData && ModularAppearanceData->HasAnyAppearance();
	}

	if (UsesCrowdFullRandom())
	{
		return false;
	}

	return (AppearancePresetPool && AppearancePresetPool->Presets.Num() > 0) || bUseFixedCrowdOptions;
}

bool UNPCVisualProfileDataAsset::TryResolveCrowdWardrobeOptions(
	const int32 Seed,
	FCrowdCharacterOptions& OutCrowdWardrobeOptions) const
{
	if (UsesCrowdFullRandom() || UsesModularAppearance())
	{
		return false;
	}

	if (AppearancePresetPool && AppearancePresetPool->Presets.Num() > 0)
	{
		const int32 NumPresets = AppearancePresetPool->Presets.Num();
		const int32 ResolvedPresetIndex = FixedAppearancePresetIndex != INDEX_NONE
			? FMath::Clamp(FixedAppearancePresetIndex, 0, NumPresets - 1)
			: static_cast<int32>(static_cast<uint32>(Seed) % static_cast<uint32>(NumPresets));

		OutCrowdWardrobeOptions = AppearancePresetPool->Presets[ResolvedPresetIndex].CharacterOptions;
		return true;
	}

	if (bUseFixedCrowdOptions)
	{
		OutCrowdWardrobeOptions = FixedCrowdOptions;
		return true;
	}

	return false;
}
