#pragma once

#include "CoreMinimal.h"
#include "CrimeTypes.generated.h"

UENUM(BlueprintType)
enum class ECrimeEventType : uint8
{
	None                UMETA(DisplayName = "None"),
	WeaponDrawnInPublic UMETA(DisplayName = "Weapon Drawn In Public"),
	WeaponHolsteredInPublic UMETA(DisplayName = "Weapon Holstered In Public"),
	Gunshot             UMETA(DisplayName = "Gunshot"),
	CivilianHit         UMETA(DisplayName = "Civilian Hit"),
	CivilianKilled      UMETA(DisplayName = "Civilian Killed"),
	PoliceHit           UMETA(DisplayName = "Police Hit"),
	PoliceKilled        UMETA(DisplayName = "Police Killed"),
	PoliceVehicleHit    UMETA(DisplayName = "Police Vehicle Hit"),
	PoliceVehicleDestroyed UMETA(DisplayName = "Police Vehicle Destroyed"),
	Explosion           UMETA(DisplayName = "Explosion"),
	WitnessReport       UMETA(DisplayName = "Witness Report"),
	PoliceVehicleStolen UMETA(DisplayName = "Police Vehicle Stolen"),
	IllegalProduction   UMETA(DisplayName = "Illegal Production"),
	IllegalSupplyDeal   UMETA(DisplayName = "Illegal Supply Deal"),
	IllegalSale         UMETA(DisplayName = "Illegal Sale"),
	IllegalWaste        UMETA(DisplayName = "Illegal Waste")
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCrimeEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	ECrimeEventType Type = ECrimeEventType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	TWeakObjectPtr<AActor> InstigatorActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	TWeakObjectPtr<AActor> VictimActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	float Severity = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crime")
	float TimeSeconds = 0.0f;
};
