#pragma once

#include "CoreMinimal.h"
#include "VehicleInteractionTypes.generated.h"

class ACitySampleVehicleBase;

UENUM(BlueprintType)
enum class ECitySampleVehicleEntrySide : uint8
{
	None UMETA(DisplayName = "None"),
	Driver UMETA(DisplayName = "Driver"),
	Passenger UMETA(DisplayName = "Passenger")
};

USTRUCT(BlueprintType)
struct FCitySampleVehicleInteractionTarget
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Vehicle Interaction")
	TObjectPtr<ACitySampleVehicleBase> Vehicle = nullptr;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Vehicle Interaction")
	ECitySampleVehicleEntrySide SeatSide = ECitySampleVehicleEntrySide::None;

	bool IsValid() const
	{
		return Vehicle != nullptr && SeatSide != ECitySampleVehicleEntrySide::None;
	}

	void Reset()
	{
		Vehicle = nullptr;
		SeatSide = ECitySampleVehicleEntrySide::None;
	}
};
