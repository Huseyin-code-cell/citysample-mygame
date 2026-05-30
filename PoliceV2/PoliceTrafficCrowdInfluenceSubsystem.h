#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "Subsystems/WorldSubsystem.h"
#include "PoliceTrafficCrowdInfluenceSubsystem.generated.h"

class UPoliceTrafficCrowdProfile;
struct FMassEntityManager;

UCLASS()
class CITYSAMPLE_API UPoliceTrafficCrowdInfluenceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	void NotifyActivePursuit(AActor* SourceActor, AActor* TargetActor, const UPoliceTrafficCrowdProfile* Profile, int32 WantedLevel);
	void NotifyActivePursuits(const TArray<TWeakObjectPtr<AActor>>& SourceActors, AActor* TargetActor, const UPoliceTrafficCrowdProfile* Profile, int32 WantedLevel);

private:
	void ConfigureTrafficYieldQuery(FMassEntityManager& EntityManager);
	void ApplyTrafficYield(const TArray<FVector>& SourceLocations, const UPoliceTrafficCrowdProfile& Profile, float CurrentTimeSeconds);

	FMassEntityQuery TrafficYieldQuery;
	float LastInfluenceTimeSeconds = -1000.0f;
	bool bTrafficYieldQueryConfigured = false;
};
