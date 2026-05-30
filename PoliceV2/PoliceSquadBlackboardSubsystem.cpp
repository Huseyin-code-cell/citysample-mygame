#include "MyGame/PoliceV2/PoliceSquadBlackboardSubsystem.h"

#include "Engine/World.h"

bool UPoliceSquadBlackboardSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPoliceSquadBlackboardSubsystem::SetPrimaryTarget(AActor* NewTarget, const int32 WantedLevel)
{
	TargetMemory.TargetActor = NewTarget;
	TargetMemory.WantedLevel = WantedLevel;
	if (IsValid(NewTarget))
	{
		TargetMemory.LastKnownLocation = NewTarget->GetActorLocation();
		TargetMemory.LastKnownVelocity = NewTarget->GetVelocity();
		TargetMemory.LastSeenTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		TargetMemory.bHasKnownLocation = true;
	}
}

void UPoliceSquadBlackboardSubsystem::ClearPrimaryTarget()
{
	TargetMemory = FPolicePursuitV2TargetMemory();
}

void UPoliceSquadBlackboardSubsystem::ReportTargetSighting(
	AActor*,
	AActor* TargetActor,
	const FVector& Location,
	const FVector& Velocity,
	const bool bHasLineOfSight)
{
	if (IsValid(TargetActor))
	{
		TargetMemory.TargetActor = TargetActor;
	}

	TargetMemory.LastKnownLocation = Location;
	TargetMemory.LastKnownVelocity = Velocity;
	TargetMemory.LastSeenTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	TargetMemory.bHasLineOfSight = bHasLineOfSight;
	TargetMemory.bHasKnownLocation = true;
}

void UPoliceSquadBlackboardSubsystem::SetStolenPoliceVehicleBeacon(AActor* StolenVehicle)
{
	TargetMemory.StolenPoliceVehicle = StolenVehicle;
	if (IsValid(StolenVehicle))
	{
		TargetMemory.TargetActor = StolenVehicle;
		TargetMemory.LastKnownLocation = StolenVehicle->GetActorLocation();
		TargetMemory.LastKnownVelocity = StolenVehicle->GetVelocity();
		TargetMemory.LastSeenTimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		TargetMemory.bHasKnownLocation = true;
		TargetMemory.bHasLineOfSight = true;
	}
}

bool UPoliceSquadBlackboardSubsystem::TryGetCurrentTargetLocation(FVector& OutLocation) const
{
	if (AActor* TargetActor = TargetMemory.TargetActor.Get())
	{
		OutLocation = TargetActor->GetActorLocation();
		return true;
	}

	if (TargetMemory.bHasKnownLocation)
	{
		OutLocation = TargetMemory.LastKnownLocation;
		return true;
	}

	return false;
}
