#include "MyGame/AI/CombatTargetTrailSubsystem.h"

#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Stats/Stats.h"
#include "UObject/ObjectKey.h"

namespace
{
TAutoConsoleVariable<int32> CVarCombatTrailDebug(
	TEXT("CombatTrail.Debug"),
	0,
	TEXT("Draws combat target trail points and lines. 0=off, 1=on."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCombatTrailDebugLabels(
	TEXT("CombatTrail.DebugLabels"),
	0,
	TEXT("Draws combat target trail labels with serial and age. 0=off, 1=on."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCombatTrailDebugTargets(
	TEXT("CombatTrail.DebugTargets"),
	1,
	TEXT("Draws active AI trail hunt targets while CombatTrail.Debug is enabled. 0=off, 1=on."),
	ECVF_Default);

TAutoConsoleVariable<float> CVarCombatTrailSampleInterval(
	TEXT("CombatTrail.SampleInterval"),
	0.25f,
	TEXT("Seconds between player trail samples."),
	ECVF_Default);

TAutoConsoleVariable<float> CVarCombatTrailPruneInterval(
	TEXT("CombatTrail.PruneInterval"),
	0.75f,
	TEXT("Seconds between target trail prune passes."),
	ECVF_Default);

TAutoConsoleVariable<float> CVarCombatTrailMinSampleDistance(
	TEXT("CombatTrail.MinSampleDistance"),
	220.0f,
	TEXT("Minimum 2D distance in cm before adding a new trail point."),
	ECVF_Default);

TAutoConsoleVariable<float> CVarCombatTrailMaxAge(
	TEXT("CombatTrail.MaxAge"),
	24.0f,
	TEXT("Maximum age in seconds before a target trail point is pruned."),
	ECVF_Default);

TAutoConsoleVariable<int32> CVarCombatTrailMaxPoints(
	TEXT("CombatTrail.MaxPoints"),
	96,
	TEXT("Maximum stored trail points per target."),
	ECVF_Default);

FColor BuildTrailPointColor(const float AgeSeconds, const float MaxAgeSeconds, const bool bIsNewest)
{
	if (bIsNewest)
	{
		return FColor::Green;
	}

	const float AgeAlpha = FMath::Clamp(AgeSeconds / FMath::Max(0.01f, MaxAgeSeconds), 0.0f, 1.0f);
	return FMath::Lerp(FLinearColor::Yellow, FLinearColor(1.0f, 0.18f, 0.03f), AgeAlpha).ToFColor(true);
}

void ClearCombatTrailSubsystems()
{
	if (!GEngine)
	{
		return;
	}

	for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
	{
		UWorld* World = WorldContext.World();
		if (!World)
		{
			continue;
		}

		if (UCombatTargetTrailSubsystem* TrailSubsystem = World->GetSubsystem<UCombatTargetTrailSubsystem>())
		{
			TrailSubsystem->ClearAllTrails();
		}
	}
}

FAutoConsoleCommand CombatTrailClearCommand(
	TEXT("CombatTrail.Clear"),
	TEXT("Clears all recorded combat target trail points in active worlds."),
	FConsoleCommandDelegate::CreateStatic(&ClearCombatTrailSubsystems));
}

void UCombatTargetTrailSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TargetTrails.Reset();
	DebugHuntTargets.Reset();
	NextPlayerSampleTimeSeconds = 0.0f;
	NextTrailPruneTimeSeconds = 0.0f;
}

void UCombatTargetTrailSubsystem::Deinitialize()
{
	ClearAllTrails();
	Super::Deinitialize();
}

void UCombatTargetTrailSubsystem::Tick(float DeltaTime)
{
	if (!ShouldRunForWorld())
	{
		return;
	}

	UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const float SampleIntervalSeconds = FMath::Max(0.02f, CVarCombatTrailSampleInterval.GetValueOnGameThread());

	if (CurrentTimeSeconds >= NextPlayerSampleTimeSeconds)
	{
		SamplePlayerTrail();
		NextPlayerSampleTimeSeconds = CurrentTimeSeconds + SampleIntervalSeconds;
	}

	if (CurrentTimeSeconds >= NextTrailPruneTimeSeconds)
	{
		for (auto& TrailPair : TargetTrails)
		{
			PruneTrail(TrailPair.Value, CurrentTimeSeconds);
		}
		PruneInvalidTrails();
		NextTrailPruneTimeSeconds =
			CurrentTimeSeconds + FMath::Max(0.1f, CVarCombatTrailPruneInterval.GetValueOnGameThread());
	}

	if (CVarCombatTrailDebug.GetValueOnGameThread() != 0)
	{
		DrawDebugTrails(CurrentTimeSeconds);
	}
}

TStatId UCombatTargetTrailSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCombatTargetTrailSubsystem, STATGROUP_Tickables);
}

bool UCombatTargetTrailSubsystem::IsTickable() const
{
	return ShouldRunForWorld();
}

bool UCombatTargetTrailSubsystem::FindTrailHuntPoint(
	const AActor* TargetActor,
	const FVector& SearchAnchor,
	const int32 AfterSerial,
	const int32 LookAheadPoints,
	const float MaxAgeSeconds,
	const float MinDistanceFromAnchor,
	FCombatTargetTrailHuntResult& OutResult) const
{
	OutResult = FCombatTargetTrailHuntResult();

	if (!IsValid(TargetActor))
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const float EffectiveMaxAgeSeconds = FMath::Max(0.1f, MaxAgeSeconds);
	const FCombatTargetTrailData* TrailData = TargetTrails.Find(FObjectKey(TargetActor));
	if (!TrailData || TrailData->Points.Num() == 0)
	{
		return false;
	}

	int32 StartIndex = INDEX_NONE;
	if (AfterSerial != INDEX_NONE)
	{
		for (int32 PointIndex = 0; PointIndex < TrailData->Points.Num(); ++PointIndex)
		{
			const FCombatTargetTrailPoint& Point = TrailData->Points[PointIndex];
			if (Point.Serial > AfterSerial && CurrentTimeSeconds - Point.TimeSeconds <= EffectiveMaxAgeSeconds)
			{
				StartIndex = PointIndex;
				break;
			}
		}
	}

	if (StartIndex == INDEX_NONE)
	{
		float BestDistanceSquared = TNumericLimits<float>::Max();
		for (int32 PointIndex = 0; PointIndex < TrailData->Points.Num(); ++PointIndex)
		{
			const FCombatTargetTrailPoint& Point = TrailData->Points[PointIndex];
			if (CurrentTimeSeconds - Point.TimeSeconds > EffectiveMaxAgeSeconds)
			{
				continue;
			}

			const float DistanceSquared = FVector::DistSquared2D(SearchAnchor, Point.Location);
			if (DistanceSquared < BestDistanceSquared)
			{
				BestDistanceSquared = DistanceSquared;
				StartIndex = PointIndex;
			}
		}

		if (StartIndex != INDEX_NONE && StartIndex + 1 < TrailData->Points.Num())
		{
			++StartIndex;
		}
	}

	if (StartIndex == INDEX_NONE)
	{
		return false;
	}

	const int32 EffectiveLookAheadPoints = FMath::Max(0, LookAheadPoints);
	int32 CandidateIndex = FMath::Clamp(StartIndex + EffectiveLookAheadPoints, 0, TrailData->Points.Num() - 1);
	const float MinDistanceSquared = FMath::Square(FMath::Max(0.0f, MinDistanceFromAnchor));
	while (CandidateIndex + 1 < TrailData->Points.Num() &&
		FVector::DistSquared2D(SearchAnchor, TrailData->Points[CandidateIndex].Location) < MinDistanceSquared)
	{
		++CandidateIndex;
	}

	const FCombatTargetTrailPoint& CandidatePoint = TrailData->Points[CandidateIndex];
	const float CandidateAgeSeconds = CurrentTimeSeconds - CandidatePoint.TimeSeconds;
	if (CandidateAgeSeconds > EffectiveMaxAgeSeconds)
	{
		return false;
	}

	OutResult.Location = CandidatePoint.Location;
	OutResult.AgeSeconds = FMath::Max(0.0f, CandidateAgeSeconds);
	OutResult.Serial = CandidatePoint.Serial;
	return true;
}

bool UCombatTargetTrailSubsystem::GetTrailDebugInfo(
	const AActor* TargetActor,
	const float MaxAgeSeconds,
	FCombatTargetTrailDebugInfo& OutInfo) const
{
	OutInfo = FCombatTargetTrailDebugInfo();

	if (!IsValid(TargetActor))
	{
		return false;
	}

	const FCombatTargetTrailData* TrailData = TargetTrails.Find(FObjectKey(TargetActor));
	if (!TrailData || TrailData->Points.Num() == 0)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	const float EffectiveMaxAgeSeconds = FMath::Max(0.1f, MaxAgeSeconds);

	OutInfo.PointCount = TrailData->Points.Num();
	OutInfo.OldestSerial = TrailData->Points[0].Serial;
	OutInfo.NewestSerial = TrailData->Points.Last().Serial;
	OutInfo.NewestAgeSeconds = FMath::Max(0.0f, CurrentTimeSeconds - TrailData->Points.Last().TimeSeconds);

	for (const FCombatTargetTrailPoint& Point : TrailData->Points)
	{
		if (CurrentTimeSeconds - Point.TimeSeconds <= EffectiveMaxAgeSeconds)
		{
			++OutInfo.FreshPointCount;
		}
	}

	return true;
}

void UCombatTargetTrailSubsystem::ReportTrailHuntTarget(
	const AActor* HunterActor,
	const AActor* TargetActor,
	const FVector& HuntLocation,
	const int32 TrailSerial)
{
	if (!IsValid(HunterActor) || !IsValid(TargetActor))
	{
		return;
	}

	const UWorld* World = GetWorld();
	FCombatTrailDebugTarget& DebugTarget = DebugHuntTargets.FindOrAdd(FObjectKey(HunterActor));
	DebugTarget.HunterActor = HunterActor;
	DebugTarget.TargetActor = TargetActor;
	DebugTarget.Location = HuntLocation;
	DebugTarget.LastUpdateTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	DebugTarget.TrailSerial = TrailSerial;
}

void UCombatTargetTrailSubsystem::ClearAllTrails()
{
	TargetTrails.Reset();
	DebugHuntTargets.Reset();
	NextPlayerSampleTimeSeconds = 0.0f;
}

void UCombatTargetTrailSubsystem::SamplePlayerTrail()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (!IsValid(PlayerPawn))
	{
		return;
	}

	RecordTargetTrailPoint(*PlayerPawn, PlayerPawn->GetActorLocation(), World->GetTimeSeconds());
}

void UCombatTargetTrailSubsystem::RecordTargetTrailPoint(
	const AActor& TargetActor,
	const FVector& RawLocation,
	const float CurrentTimeSeconds)
{
	FVector ProjectedLocation = FVector::ZeroVector;
	if (!ProjectTrailLocationToNavigation(RawLocation, ProjectedLocation))
	{
		return;
	}

	FCombatTargetTrailData& TrailData = TargetTrails.FindOrAdd(FObjectKey(&TargetActor));
	TrailData.TargetActor = &TargetActor;
	PruneTrail(TrailData, CurrentTimeSeconds);

	const float MinSampleDistance = FMath::Max(0.0f, CVarCombatTrailMinSampleDistance.GetValueOnGameThread());
	if (TrailData.bHasRecordedLocation &&
		FVector::DistSquared2D(ProjectedLocation, TrailData.LastRecordedLocation) < FMath::Square(MinSampleDistance))
	{
		return;
	}

	FCombatTargetTrailPoint& NewPoint = TrailData.Points.AddDefaulted_GetRef();
	NewPoint.Location = ProjectedLocation;
	NewPoint.TimeSeconds = CurrentTimeSeconds;
	NewPoint.Serial = TrailData.NextSerial++;
	TrailData.LastRecordedLocation = ProjectedLocation;
	TrailData.LastRecordedTimeSeconds = CurrentTimeSeconds;
	TrailData.bHasRecordedLocation = true;

	const int32 MaxPoints = FMath::Max(4, CVarCombatTrailMaxPoints.GetValueOnGameThread());
	while (TrailData.Points.Num() > MaxPoints)
	{
		TrailData.Points.RemoveAt(0, 1, EAllowShrinking::No);
	}
}

void UCombatTargetTrailSubsystem::PruneTrail(FCombatTargetTrailData& TrailData, const float CurrentTimeSeconds)
{
	const float MaxAgeSeconds = FMath::Max(0.1f, CVarCombatTrailMaxAge.GetValueOnGameThread());
	for (int32 PointIndex = TrailData.Points.Num() - 1; PointIndex >= 0; --PointIndex)
	{
		if (CurrentTimeSeconds - TrailData.Points[PointIndex].TimeSeconds > MaxAgeSeconds)
		{
			TrailData.Points.RemoveAt(PointIndex, 1, EAllowShrinking::No);
		}
	}

	if (TrailData.Points.Num() == 0)
	{
		TrailData.bHasRecordedLocation = false;
		TrailData.LastRecordedLocation = FVector::ZeroVector;
	}
}

void UCombatTargetTrailSubsystem::PruneInvalidTrails()
{
	for (auto It = TargetTrails.CreateIterator(); It; ++It)
	{
		if (!It.Value().TargetActor.IsValid() || It.Value().Points.Num() == 0)
		{
			It.RemoveCurrent();
		}
	}
}

void UCombatTargetTrailSubsystem::DrawDebugTrails(const float CurrentTimeSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float MaxAgeSeconds = FMath::Max(0.1f, CVarCombatTrailMaxAge.GetValueOnGameThread());
	const bool bDrawLabels = CVarCombatTrailDebugLabels.GetValueOnGameThread() != 0;
	const bool bDrawTargets = CVarCombatTrailDebugTargets.GetValueOnGameThread() != 0;
	const float LifetimeSeconds = 0.0f;

	for (const auto& TrailPair : TargetTrails)
	{
		const FCombatTargetTrailData& TrailData = TrailPair.Value;
		for (int32 PointIndex = 0; PointIndex < TrailData.Points.Num(); ++PointIndex)
		{
			const FCombatTargetTrailPoint& Point = TrailData.Points[PointIndex];
			const float AgeSeconds = FMath::Max(0.0f, CurrentTimeSeconds - Point.TimeSeconds);
			const bool bIsNewest = PointIndex == TrailData.Points.Num() - 1;
			const FVector DrawLocation = Point.Location + FVector(0.0f, 0.0f, 18.0f);
			const FColor PointColor = BuildTrailPointColor(AgeSeconds, MaxAgeSeconds, bIsNewest);

			DrawDebugSphere(World, DrawLocation, bIsNewest ? 30.0f : 18.0f, 10, PointColor, false, LifetimeSeconds, 0, bIsNewest ? 3.0f : 1.6f);

			if (PointIndex > 0)
			{
				const FVector PreviousLocation = TrailData.Points[PointIndex - 1].Location + FVector(0.0f, 0.0f, 18.0f);
				DrawDebugLine(World, PreviousLocation, DrawLocation, PointColor, false, LifetimeSeconds, 0, 2.0f);
			}

			if (bDrawLabels)
			{
				DrawDebugString(
					World,
					DrawLocation + FVector(0.0f, 0.0f, 34.0f),
					FString::Printf(TEXT("#%d age=%.1fs"), Point.Serial, AgeSeconds),
					nullptr,
					PointColor,
					LifetimeSeconds,
					true);
			}
		}
	}

	for (auto It = DebugHuntTargets.CreateIterator(); It; ++It)
	{
		FCombatTrailDebugTarget& DebugTarget = It.Value();
		const AActor* HunterActor = DebugTarget.HunterActor.Get();
		if (!IsValid(HunterActor) || CurrentTimeSeconds - DebugTarget.LastUpdateTimeSeconds > 2.0f)
		{
			It.RemoveCurrent();
			continue;
		}

		if (!bDrawTargets)
		{
			continue;
		}

		const FVector HunterLocation = HunterActor->GetActorLocation() + FVector(0.0f, 0.0f, 80.0f);
		const FVector TargetLocation = DebugTarget.Location + FVector(0.0f, 0.0f, 50.0f);
		DrawDebugLine(World, HunterLocation, TargetLocation, FColor::Cyan, false, LifetimeSeconds, 0, 3.5f);
		DrawDebugSphere(World, TargetLocation, 42.0f, 12, FColor::Cyan, false, LifetimeSeconds, 0, 3.0f);

		if (bDrawLabels)
		{
			DrawDebugString(
				World,
				TargetLocation + FVector(0.0f, 0.0f, 44.0f),
				FString::Printf(TEXT("hunt #%d"), DebugTarget.TrailSerial),
				nullptr,
				FColor::Cyan,
				LifetimeSeconds,
				true);
		}
	}
}

bool UCombatTargetTrailSubsystem::ProjectTrailLocationToNavigation(const FVector& RawLocation, FVector& OutProjectedLocation) const
{
	UWorld* World = GetWorld();
	UNavigationSystemV1* NavigationSystem = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavigationSystem)
	{
		return false;
	}

	FNavLocation ProjectedLocation;
	if (!NavigationSystem->ProjectPointToNavigation(RawLocation, ProjectedLocation, FVector(180.0f, 180.0f, 320.0f)))
	{
		return false;
	}

	OutProjectedLocation = ProjectedLocation.Location;
	return true;
}

bool UCombatTargetTrailSubsystem::ShouldRunForWorld() const
{
	const UWorld* World = GetWorld();
	return World && (World->WorldType == EWorldType::PIE || World->IsGameWorld());
}
