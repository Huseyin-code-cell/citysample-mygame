#pragma once

#include "CoreMinimal.h"
#include "CombatNPCStatusTypes.generated.h"

UENUM(BlueprintType)
enum class ECombatNPCStatusIndicatorState : uint8
{
	Hidden UMETA(DisplayName = "Hidden"),
	Ready UMETA(DisplayName = "Ready"),
	Hostile UMETA(DisplayName = "Hostile")
};
