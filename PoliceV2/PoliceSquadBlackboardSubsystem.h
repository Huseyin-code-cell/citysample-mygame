#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PoliceSquadBlackboardSubsystem.generated.h"

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FPolicePursuitV2TargetMemory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	TWeakObjectPtr<AActor> TargetActor;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	TWeakObjectPtr<AActor> StolenPoliceVehicle;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	FVector LastKnownLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	FVector LastKnownVelocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	float LastSeenTimeSeconds = -1000.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	int32 WantedLevel = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	bool bHasLineOfSight = false;

	UPROPERTY(BlueprintReadOnly, Category = "Police V2")
	bool bHasKnownLocation = false;
};

UCLASS()
class CITYSAMPLE_API UPoliceSquadBlackboardSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void SetPrimaryTarget(AActor* NewTarget, int32 WantedLevel);

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void ClearPrimaryTarget();

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void ReportTargetSighting(AActor* ReportingActor, AActor* TargetActor, const FVector& Location, const FVector& Velocity, bool bHasLineOfSight);

	UFUNCTION(BlueprintCallable, Category = "Police V2")
	void SetStolenPoliceVehicleBeacon(AActor* StolenVehicle);

	UFUNCTION(BlueprintPure, Category = "Police V2")
	const FPolicePursuitV2TargetMemory& GetTargetMemory() const { return TargetMemory; }

	bool TryGetCurrentTargetLocation(FVector& OutLocation) const;
	AActor* GetPrimaryTargetActor() const { return TargetMemory.TargetActor.Get(); }

private:
	UPROPERTY(Transient)
	FPolicePursuitV2TargetMemory TargetMemory;
};
