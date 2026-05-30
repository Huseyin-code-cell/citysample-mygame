#include "MyGame/PoliceV2/PoliceTrafficCrowdInfluenceSubsystem.h"

#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "MassCommonFragments.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassExecutionContext.h"
#include "MassTrafficFragments.h"
#include "MyGame/AI/Brain/NPCBrainTypes.h"
#include "MyGame/Npc/MassGASPNPCCharacter.h"
#include "MyGame/PoliceV2/PoliceTrafficCrowdProfile.h"

bool UPoliceTrafficCrowdInfluenceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPoliceTrafficCrowdInfluenceSubsystem::NotifyActivePursuit(
	AActor* SourceActor,
	AActor* TargetActor,
	const UPoliceTrafficCrowdProfile* Profile,
	const int32 WantedLevel)
{
	TArray<TWeakObjectPtr<AActor>> Sources;
	if (IsValid(SourceActor))
	{
		Sources.Add(SourceActor);
	}
	NotifyActivePursuits(Sources, TargetActor, Profile, WantedLevel);
}

void UPoliceTrafficCrowdInfluenceSubsystem::NotifyActivePursuits(
	const TArray<TWeakObjectPtr<AActor>>& SourceActors,
	AActor* TargetActor,
	const UPoliceTrafficCrowdProfile* Profile,
	const int32 WantedLevel)
{
	if (!IsValid(TargetActor) || !Profile)
	{
		return;
	}

	UWorld* World = GetWorld();
	const float CurrentTimeSeconds = World ? World->GetTimeSeconds() : 0.0f;
	if (CurrentTimeSeconds - LastInfluenceTimeSeconds < FMath::Max(0.05f, Profile->TrafficInfluenceRefreshSeconds))
	{
		return;
	}
	LastInfluenceTimeSeconds = CurrentTimeSeconds;

	const bool bTrafficYieldEnabled = Profile->SirenYieldRadius > 0.0f && Profile->LocalTrafficReductionAlpha > 0.0f;
	const int32 EffectiveMinimumWantedLevelForFlee = FMath::Max(3, Profile->MinimumWantedLevelForFlee);
	const bool bCivilianFleeEnabled = Profile->bEnableCivilianFleeStimulus && WantedLevel >= EffectiveMinimumWantedLevelForFlee;
	if (!bTrafficYieldEnabled && !bCivilianFleeEnabled)
	{
		return;
	}

	if (bTrafficYieldEnabled)
	{
		struct FPoliceTrafficYieldSourceCandidate
		{
			FVector Location = FVector::ZeroVector;
			float DistanceToTargetSqr = 0.0f;
		};

		const FVector TargetLocation = TargetActor->GetActorLocation();
		TArray<FPoliceTrafficYieldSourceCandidate> SourceCandidates;
		SourceCandidates.Reserve(SourceActors.Num());
		for (const TWeakObjectPtr<AActor>& SourceActor : SourceActors)
		{
			AActor* Source = SourceActor.Get();
			if (!IsValid(Source))
			{
				continue;
			}

			FPoliceTrafficYieldSourceCandidate& Candidate = SourceCandidates.AddDefaulted_GetRef();
			Candidate.Location = Source->GetActorLocation();
			Candidate.DistanceToTargetSqr = FVector::DistSquared2D(Candidate.Location, TargetLocation);
		}
		SourceCandidates.Sort(
			[](const FPoliceTrafficYieldSourceCandidate& Left, const FPoliceTrafficYieldSourceCandidate& Right)
			{
				return Left.DistanceToTargetSqr < Right.DistanceToTargetSqr;
			});

		TArray<FVector> SourceLocations;
		SourceLocations.Reserve(FMath::Clamp(Profile->MaxTrafficYieldSources, 1, 8));
		for (const FPoliceTrafficYieldSourceCandidate& SourceCandidate : SourceCandidates)
		{
			SourceLocations.Add(SourceCandidate.Location);
			if (SourceLocations.Num() >= FMath::Clamp(Profile->MaxTrafficYieldSources, 1, 8))
			{
				break;
			}
		}
		ApplyTrafficYield(SourceLocations, *Profile, CurrentTimeSeconds);
	}

	if (!bCivilianFleeEnabled)
	{
		return;
	}

	if (!World)
	{
		return;
	}

	struct FPoliceCivilianFleeSourceCandidate
	{
		TWeakObjectPtr<AActor> SourceActor;
		FVector Location = FVector::ZeroVector;
		float DistanceToTargetSqr = 0.0f;
	};

	const FVector TargetLocation = TargetActor->GetActorLocation();
	TArray<FPoliceCivilianFleeSourceCandidate> FleeSourceCandidates;
	FleeSourceCandidates.Reserve(SourceActors.Num() + 1);
	for (const TWeakObjectPtr<AActor>& SourceActor : SourceActors)
	{
		AActor* Source = SourceActor.Get();
		if (!IsValid(Source))
		{
			continue;
		}

		FPoliceCivilianFleeSourceCandidate& Candidate = FleeSourceCandidates.AddDefaulted_GetRef();
		Candidate.SourceActor = Source;
		Candidate.Location = Source->GetActorLocation();
		Candidate.DistanceToTargetSqr = FVector::DistSquared2D(Candidate.Location, TargetLocation);
	}

	FPoliceCivilianFleeSourceCandidate& TargetCandidate = FleeSourceCandidates.AddDefaulted_GetRef();
	TargetCandidate.SourceActor = TargetActor;
	TargetCandidate.Location = TargetLocation;
	TargetCandidate.DistanceToTargetSqr = 0.0f;

	FleeSourceCandidates.Sort(
		[](const FPoliceCivilianFleeSourceCandidate& Left, const FPoliceCivilianFleeSourceCandidate& Right)
		{
			return Left.DistanceToTargetSqr < Right.DistanceToTargetSqr;
		});

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	TSet<AMassGASPNPCCharacter*> NotifiedNPCs;
	const int32 MaxFleeSources = FMath::Clamp(Profile->MaxTrafficYieldSources, 1, 8);
	for (int32 SourceIndex = 0; SourceIndex < FleeSourceCandidates.Num() && SourceIndex < MaxFleeSources; ++SourceIndex)
	{
		AActor* ThreatSourceActor = FleeSourceCandidates[SourceIndex].SourceActor.Get();
		const FVector ThreatSourceLocation = FleeSourceCandidates[SourceIndex].Location;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceV2CrowdInfluence), false, ThreatSourceActor);
		QueryParams.AddIgnoredActor(TargetActor);
		if (ThreatSourceActor)
		{
			QueryParams.AddIgnoredActor(ThreatSourceActor);
		}

		TArray<FOverlapResult> Overlaps;
		if (!World->OverlapMultiByObjectType(
			Overlaps,
			ThreatSourceLocation,
			FQuat::Identity,
			ObjectParams,
			FCollisionShape::MakeSphere(FMath::Max(0.0f, Profile->CivilianFleeRadius)),
			QueryParams))
		{
			continue;
		}

		for (const FOverlapResult& Overlap : Overlaps)
		{
			AMassGASPNPCCharacter* NPC = Cast<AMassGASPNPCCharacter>(Overlap.GetActor());
			if (!IsValid(NPC) || NPC->IsDead() || NPC->IsLawEnforcement() || NotifiedNPCs.Contains(NPC))
			{
				continue;
			}

			NotifiedNPCs.Add(NPC);
			NPC->ReportThreatStimulus(
				ENPCThreatStimulusType::DirectThreat,
				ThreatSourceLocation,
				ThreatSourceActor ? ThreatSourceActor : TargetActor,
				FMath::Max(0.0f, Profile->CivilianPanicStrength));
		}
	}
}

void UPoliceTrafficCrowdInfluenceSubsystem::ConfigureTrafficYieldQuery(FMassEntityManager& EntityManager)
{
	TrafficYieldQuery.Initialize(EntityManager.AsShared());
	TrafficYieldQuery.AddTagRequirement<FMassTrafficVehicleTag>(EMassFragmentPresence::All);
	TrafficYieldQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
	TrafficYieldQuery.AddRequirement<FMassTrafficVehicleControlFragment>(EMassFragmentAccess::ReadWrite);
	bTrafficYieldQueryConfigured = true;
}

void UPoliceTrafficCrowdInfluenceSubsystem::ApplyTrafficYield(
	const TArray<FVector>& SourceLocations,
	const UPoliceTrafficCrowdProfile& Profile,
	const float CurrentTimeSeconds)
{
	const float YieldRadius = FMath::Max(0.0f, Profile.SirenYieldRadius);
	const float ReductionAlpha = FMath::Clamp(Profile.LocalTrafficReductionAlpha, 0.0f, 1.0f);
	if (SourceLocations.IsEmpty() || YieldRadius <= 0.0f || ReductionAlpha <= 0.0f)
	{
		return;
	}

	UMassEntitySubsystem* EntitySubsystem = GetWorld() ? GetWorld()->GetSubsystem<UMassEntitySubsystem>() : nullptr;
	if (!EntitySubsystem)
	{
		return;
	}

	FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();
	if (!bTrafficYieldQueryConfigured)
	{
		ConfigureTrafficYieldQuery(EntityManager);
	}

	const float YieldRadiusSquared = FMath::Square(YieldRadius);
	const float YieldHoldSeconds = FMath::Max(0.1f, Profile.TrafficInfluenceRefreshSeconds * 2.0f);
	const float YieldUntilTimeSeconds = CurrentTimeSeconds + YieldHoldSeconds;
	const float LateralOffsetMagnitude = YieldRadius * 0.04f * ReductionAlpha;

	FMassExecutionContext ExecutionContext(EntityManager, 0.0f);
	TrafficYieldQuery.ForEachEntityChunk(
		ExecutionContext,
		[&](FMassExecutionContext& Context)
		{
			const TConstArrayView<FTransformFragment> TransformList = Context.GetFragmentView<FTransformFragment>();
			TArrayView<FMassTrafficVehicleControlFragment> ControlList = Context.GetMutableFragmentView<FMassTrafficVehicleControlFragment>();

			for (FMassExecutionContext::FEntityIterator EntityIt = Context.CreateEntityIterator(); EntityIt; ++EntityIt)
			{
				const FVector VehicleLocation = TransformList[EntityIt].GetTransform().GetLocation();
				float BestDistanceSquared = YieldRadiusSquared;
				FVector BestSourceLocation = FVector::ZeroVector;
				bool bFoundSource = false;
				for (const FVector& SourceLocation : SourceLocations)
				{
					const float DistanceSquared = FVector::DistSquared2D(SourceLocation, VehicleLocation);
					if (DistanceSquared <= BestDistanceSquared)
					{
						BestDistanceSquared = DistanceSquared;
						BestSourceLocation = SourceLocation;
						bFoundSource = true;
					}
				}
				if (!bFoundSource)
				{
					continue;
				}

				FMassTrafficVehicleControlFragment& ControlFragment = ControlList[EntityIt];
				ControlFragment.bPoliceYieldActive = true;
				ControlFragment.PoliceYieldUntilTimeSeconds = FMath::Max(
					ControlFragment.PoliceYieldUntilTimeSeconds,
					YieldUntilTimeSeconds);
				ControlFragment.PoliceYieldMaxSpeed = FMath::Max(0.0f, ControlFragment.Speed * (1.0f - ReductionAlpha));

				const FVector AwayFromSource = (VehicleLocation - BestSourceLocation).GetSafeNormal2D();
				const float LateralSign = FVector::DotProduct(AwayFromSource, FVector::RightVector) >= 0.0f ? 1.0f : -1.0f;
				ControlFragment.PoliceYieldLateralOffset = LateralSign * LateralOffsetMagnitude;
			}
		});
}
