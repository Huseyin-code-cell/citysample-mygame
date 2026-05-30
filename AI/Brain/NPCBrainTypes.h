#pragma once

#include "CoreMinimal.h"
#include "NPCBrainTypes.generated.h"

UENUM(BlueprintType)
enum class ENPCFoundationState : uint8
{
	Idle         UMETA(DisplayName = "Idle"),
	Wander       UMETA(DisplayName = "Wander"),
	Alert        UMETA(DisplayName = "Alert"),
	Investigate  UMETA(DisplayName = "Investigate"),
	Flee         UMETA(DisplayName = "Flee"),
	Surrender    UMETA(DisplayName = "Surrender"),
	Combat       UMETA(DisplayName = "Combat"),
	Recover      UMETA(DisplayName = "Recover"),
	Dead         UMETA(DisplayName = "Dead")
};

UENUM(BlueprintType)
enum class ENPCThreatStimulusType : uint8
{
	None         UMETA(DisplayName = "None"),
	WeaponDrawn  UMETA(DisplayName = "Weapon Drawn"),
	Gunshot      UMETA(DisplayName = "Gunshot"),
	DamageTaken  UMETA(DisplayName = "Damage Taken"),
	BulletNearMiss UMETA(DisplayName = "Bullet Near Miss"),
	CorpseSeen   UMETA(DisplayName = "Corpse Seen"),
	Explosion    UMETA(DisplayName = "Explosion"),
	DirectThreat UMETA(DisplayName = "Direct Threat")
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FNPCThreatStimulus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	ENPCThreatStimulusType Type = ENPCThreatStimulusType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	TWeakObjectPtr<AActor> SourceActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	float Strength = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC")
	float TimeSeconds = 0.0f;
};
