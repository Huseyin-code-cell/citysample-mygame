#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/Crowd/CrowdReactionTrait.h"

#include "NPCBehaviorProfileDataAsset.generated.h"

class ACombatNPCCharacter;
class UCombatNPCRoleProfileDataAsset;

UCLASS(BlueprintType)
class CITYSAMPLE_API UNPCBehaviorProfileDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	bool bIsLawEnforcement = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	bool bCanUseWeapons = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Replacement", meta = (EditCondition = "bCanUseWeapons"))
	TSubclassOf<ACombatNPCCharacter> CombatReplacementClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Replacement", meta = (EditCondition = "bCanUseWeapons"))
	TObjectPtr<UCombatNPCRoleProfileDataAsset> CombatRoleProfileOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	bool bOverrideReactionProfile = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (EditCondition = "bOverrideReactionProfile"))
	ECrowdReactionProfile ReactionProfile = ECrowdReactionProfile::Compliant;
};
