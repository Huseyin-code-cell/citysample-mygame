#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/Cheat/CheatAliasTypes.h"

#include "CheatAliasDataAsset.generated.h"

UCLASS(BlueprintType)
class CITYSAMPLE_API UCheatAliasDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	TArray<FCheatAliasEntry> Entries;
};
