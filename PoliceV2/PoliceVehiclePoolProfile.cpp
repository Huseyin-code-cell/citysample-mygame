#include "MyGame/PoliceV2/PoliceVehiclePoolProfile.h"

#include "UObject/SoftObjectPath.h"
#include "Vehicles/CitySampleVehicleBase.h"

UPoliceVehiclePoolProfile::UPoliceVehiclePoolProfile()
{
	VehicleClass = TSoftClassPtr<ACitySampleVehicleBase>(
		FSoftClassPath(TEXT("/Game/Vehicle/vehCar_vehicle13/BP_vehCar_vehicle13_Sandbox.BP_vehCar_vehicle13_Sandbox_C")));

	WantedWarmPoolRules =
	{
		[]
		{
			FPoliceVehiclePoolWantedRule Rule;
			Rule.WantedLevel = 3;
			Rule.WarmPoolCount = 6;
			return Rule;
		}(),
		[]
		{
			FPoliceVehiclePoolWantedRule Rule;
			Rule.WantedLevel = 4;
			Rule.WarmPoolCount = 8;
			return Rule;
		}(),
		[]
		{
			FPoliceVehiclePoolWantedRule Rule;
			Rule.WantedLevel = 5;
			Rule.WarmPoolCount = 10;
			return Rule;
		}()
	};

	VisualRetireFunctionNames =
	{
		FName(TEXT("Dissolve")),
		FName(TEXT("StartDissolve")),
		FName(TEXT("StartPoliceRetireDissolve"))
	};

	VisualRetireReasonTokens =
	{
		FName(TEXT("Damage")),
		FName(TEXT("Destroyed")),
		FName(TEXT("OutOfWorld")),
		FName(TEXT("Ineffective")),
		FName(TEXT("Stuck")),
		FName(TEXT("Flipped")),
		FName(TEXT("Disabled"))
	};
}

int32 UPoliceVehiclePoolProfile::GetWarmPoolCountForWantedLevel(const int32 WantedLevel) const
{
	int32 BestWantedLevel = TNumericLimits<int32>::Min();
	int32 BestWarmCount = WarmPoolCount;

	for (const FPoliceVehiclePoolWantedRule& Rule : WantedWarmPoolRules)
	{
		if (Rule.WantedLevel <= WantedLevel && Rule.WantedLevel > BestWantedLevel)
		{
			BestWantedLevel = Rule.WantedLevel;
			BestWarmCount = Rule.WarmPoolCount;
		}
	}

	return FMath::Clamp(BestWarmCount, 0, FMath::Max(0, MaxPoolCapacity));
}
