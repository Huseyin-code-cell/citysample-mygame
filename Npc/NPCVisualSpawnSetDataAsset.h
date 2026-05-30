#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"

#include "NPCVisualSpawnSetDataAsset.generated.h"

class UNPCBehaviorProfileDataAsset;
class UNPCVisualProfileDataAsset;

USTRUCT(BlueprintType)
struct FNPCVisualSpawnSetEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	FName EntryName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (ClampMin = "0"))
	int32 Weight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	ENPCVisualMode VisualMode = ENPCVisualMode::CrowdRandom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (EditCondition = "VisualMode == ENPCVisualMode::OutfitSet"))
	TObjectPtr<UNPCOutfitSetDataAsset> OutfitSet = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deprecated", meta = (DeprecatedProperty, DeprecationMessage = "Use direct VisualMode + OutfitSet on this spawn entry."))
	TObjectPtr<UNPCVisualProfileDataAsset> VisualProfile = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TObjectPtr<UNPCBehaviorProfileDataAsset> BehaviorProfileOverride = nullptr;

	bool HasValidVisualSelection() const;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UNPCVisualSpawnSetDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TArray<FNPCVisualSpawnSetEntry> Entries;

	const FNPCVisualSpawnSetEntry* ResolveEntry(int32 Seed) const;
};
