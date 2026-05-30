#pragma once

#include "CoreMinimal.h"

class ACitySampleVehicleBase;
class AActor;
class UWorld;
struct FHitResult;

struct FPoliceVehicleSpawnValidationResult
{
	bool bValid = false;
	FString SourcePath;
	FTransform CandidateTransform = FTransform::Identity;
	FVector ValidationExtent = FVector::ZeroVector;
	FString RejectionReason;
	FString BlockingActorName;
	FString BlockingComponentName;
	FString CollisionObjectType;
	FVector HitNormal = FVector::ZeroVector;
	bool bTreatedAsGroundSupport = false;
	int32 RetryCount = 0;
	int32 GroundSupportPoints = 0;
	int32 RequiredGroundSupportPoints = 0;
};

namespace UE::CitySample::PoliceV2
{
FVector ResolvePoliceVehicleValidationExtent(const ACitySampleVehicleBase* Vehicle);

bool ValidatePoliceVehicleActivationTransform(
	UWorld* World,
	const ACitySampleVehicleBase* Vehicle,
	const FTransform& CandidateTransform,
	const FString& SourcePath,
	int32 RetryCount,
	const AActor* AdditionalIgnoredActor,
	FPoliceVehicleSpawnValidationResult& OutResult);

void AppendPoliceVehicleSpawnValidationLog(const FPoliceVehicleSpawnValidationResult& Result);

bool IsPoliceVehicleSupportSurfaceHit(
	const FHitResult& Hit,
	const FVector& CandidateLocation,
	float NormalThreshold);
}
