#pragma once

#include "CoreMinimal.h"
#include "NPCState.generated.h"

UENUM(BlueprintType)
enum class ENPCState : uint8
{
	Idle,
	Walking,
	Alert,
	Flee,
	Dead
};
