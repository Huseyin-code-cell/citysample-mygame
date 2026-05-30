#pragma once

#include "CoreMinimal.h"
#include "Crowd/CrowdCharacterDefinition.h"
#include "Engine/DataAsset.h"

#include "NPCVisualProfileDataAsset.generated.h"

class UCrowdPresetDataAsset;
class UNPCModularAppearanceDataAsset;

UENUM(BlueprintType)
enum class ENPCVisualProfileMode : uint8
{
	CrowdFullRandom    UMETA(DisplayName = "Crowd Full Random"),
	CrowdPresetPool    UMETA(DisplayName = "Crowd Preset Pool"),
	CrowdFixedOptions  UMETA(DisplayName = "Crowd Fixed Options"),
	ModularAppearance  UMETA(DisplayName = "Modular Appearance")
};

// Deprecated compatibility asset for old NPC visual assets. New spawn entries should use
// FNPCVisualSpawnSetEntry::VisualMode and OutfitSet directly.
UCLASS(BlueprintType)
class CITYSAMPLE_API UNPCVisualProfileDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	ENPCVisualProfileMode VisualMode = ENPCVisualProfileMode::CrowdFullRandom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd")
	bool bOverrideMassVisualizationWithAppearance = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd")
	TObjectPtr<UCrowdPresetDataAsset> AppearancePresetPool = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd", meta = (ClampMin = "-1", EditCondition = "AppearancePresetPool != nullptr"))
	int32 FixedAppearancePresetIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd")
	bool bUseFixedCrowdOptions = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crowd", meta = (EditCondition = "bUseFixedCrowdOptions"))
	FCrowdCharacterOptions FixedCrowdOptions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Modular")
	TObjectPtr<UNPCModularAppearanceDataAsset> ModularAppearanceData = nullptr;

	bool UsesCrowdFullRandom() const;
	bool UsesExplicitCrowdAppearance() const;
	bool UsesModularAppearance() const;
	bool HasAnyAppearanceOverride() const;
	bool TryResolveCrowdWardrobeOptions(int32 Seed, FCrowdCharacterOptions& OutCrowdWardrobeOptions) const;
	const UNPCModularAppearanceDataAsset* GetModularAppearanceData() const { return ModularAppearanceData.Get(); }
};
