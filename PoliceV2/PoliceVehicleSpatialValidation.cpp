#include "MyGame/PoliceV2/PoliceVehicleSpatialValidation.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MyGame/PoliceV2/PolicePursuitV2Settings.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace UE::CitySample::PoliceV2
{
namespace
{
FString GetPoliceV2BuildConfigString()
{
#if UE_BUILD_SHIPPING
	return TEXT("Shipping");
#elif UE_BUILD_TEST
	return TEXT("Test");
#elif UE_BUILD_DEBUG
	return TEXT("Debug");
#else
	return TEXT("Development");
#endif
}

FCollisionObjectQueryParams MakePoliceVehicleBlockingObjectParams()
{
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);
	return ObjectParams;
}

FString GetCollisionObjectTypeString(const UPrimitiveComponent* Component)
{
	if (!Component)
	{
		return TEXT("None");
	}

	if (const UEnum* CollisionChannelEnum = StaticEnum<ECollisionChannel>())
	{
		return CollisionChannelEnum->GetNameStringByValue(Component->GetCollisionObjectType());
	}

	return FString::Printf(TEXT("%d"), static_cast<int32>(Component->GetCollisionObjectType()));
}

bool IsVehicleOrPawnActor(const AActor* Actor)
{
	return Actor && (Actor->IsA<ACitySampleVehicleBase>() || Actor->IsA<APawn>());
}

bool ShouldIgnoreHitActor(const FHitResult& Hit, const AActor* VehicleActor, const AActor* AdditionalIgnoredActor)
{
	const AActor* HitActor = Hit.GetActor();
	return !Hit.bBlockingHit ||
		!HitActor ||
		HitActor == VehicleActor ||
		HitActor == AdditionalIgnoredActor;
}

void FillBlockingHitResult(FPoliceVehicleSpawnValidationResult& Result, const FString& Reason, const FHitResult& Hit)
{
	Result.bValid = false;
	Result.RejectionReason = Reason;
	Result.BlockingActorName = GetNameSafe(Hit.GetActor());
	Result.BlockingComponentName = GetNameSafe(Hit.GetComponent());
	Result.CollisionObjectType = GetCollisionObjectTypeString(Hit.GetComponent());
	Result.HitNormal = Hit.ImpactNormal.IsNearlyZero() ? Hit.Normal : Hit.ImpactNormal;
	Result.bTreatedAsGroundSupport = false;
}

void FillRejectedResult(FPoliceVehicleSpawnValidationResult& Result, const FString& Reason)
{
	Result.bValid = false;
	Result.RejectionReason = Reason;
	Result.BlockingActorName = TEXT("None");
	Result.BlockingComponentName = TEXT("None");
	Result.CollisionObjectType = TEXT("None");
	Result.HitNormal = FVector::ZeroVector;
	Result.bTreatedAsGroundSupport = false;
}
}

FVector ResolvePoliceVehicleValidationExtent(const ACitySampleVehicleBase* Vehicle)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	const FVector ConfiguredExtent = Settings ? Settings->PoliceVehicleValidationExtent : FVector(285.0f, 145.0f, 120.0f);
	const FVector MaxExtent = Settings ? Settings->PoliceVehicleValidationMaxExtent : FVector(430.0f, 230.0f, 190.0f);
	FVector ResolvedExtent = ConfiguredExtent;

	if (Vehicle)
	{
		if (const USkeletalMeshComponent* Mesh = Vehicle->GetMesh())
		{
			const FVector LocalExtent = Mesh->GetLocalBounds().BoxExtent;
			const FVector ComponentScale = Mesh->GetComponentScale().GetAbs();
			const FVector MeshExtent(LocalExtent.X * ComponentScale.X, LocalExtent.Y * ComponentScale.Y, LocalExtent.Z * ComponentScale.Z);
			if (MeshExtent.X > 50.0f && MeshExtent.Y > 40.0f && MeshExtent.Z > 40.0f)
			{
				ResolvedExtent.X = FMath::Max(ResolvedExtent.X, MeshExtent.X * 0.88f);
				ResolvedExtent.Y = FMath::Max(ResolvedExtent.Y, MeshExtent.Y * 0.88f);
				ResolvedExtent.Z = FMath::Max(ResolvedExtent.Z, MeshExtent.Z * 0.78f);
			}
		}
	}

	ResolvedExtent.X = FMath::Clamp(ResolvedExtent.X, 100.0f, FMath::Max(100.0f, MaxExtent.X));
	ResolvedExtent.Y = FMath::Clamp(ResolvedExtent.Y, 60.0f, FMath::Max(60.0f, MaxExtent.Y));
	ResolvedExtent.Z = FMath::Clamp(ResolvedExtent.Z, 70.0f, FMath::Max(70.0f, MaxExtent.Z));
	return ResolvedExtent;
}

bool IsPoliceVehicleSupportSurfaceHit(
	const FHitResult& Hit,
	const FVector& CandidateLocation,
	const float NormalThreshold)
{
	if (!Hit.bBlockingHit || IsVehicleOrPawnActor(Hit.GetActor()))
	{
		return false;
	}

	const FVector HitNormal = Hit.ImpactNormal.IsNearlyZero() ? Hit.Normal : Hit.ImpactNormal;
	const float HitHeightRelativeToCandidate = FVector::DotProduct(Hit.ImpactPoint - CandidateLocation, FVector::UpVector);
	return HitNormal.Z >= NormalThreshold && HitHeightRelativeToCandidate <= 80.0f;
}

bool ValidatePoliceVehicleActivationTransform(
	UWorld* World,
	const ACitySampleVehicleBase* Vehicle,
	const FTransform& CandidateTransform,
	const FString& SourcePath,
	const int32 RetryCount,
	const AActor* AdditionalIgnoredActor,
	FPoliceVehicleSpawnValidationResult& OutResult)
{
	OutResult = FPoliceVehicleSpawnValidationResult();
	OutResult.SourcePath = SourcePath;
	OutResult.CandidateTransform = CandidateTransform;
	OutResult.RetryCount = RetryCount;
	OutResult.ValidationExtent = ResolvePoliceVehicleValidationExtent(Vehicle);

	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (!World)
	{
		FillRejectedResult(OutResult, TEXT("NoWorld"));
		AppendPoliceVehicleSpawnValidationLog(OutResult);
		return false;
	}

	if (Settings && !Settings->bEnableSpawnActivationValidation)
	{
		OutResult.bValid = true;
		OutResult.RejectionReason = TEXT("ValidationDisabled");
		AppendPoliceVehicleSpawnValidationLog(OutResult);
		return true;
	}

	const FVector CandidateLocation = CandidateTransform.GetLocation();
	const FQuat CandidateRotation = CandidateTransform.GetRotation().IsNormalized()
		? CandidateTransform.GetRotation()
		: CandidateTransform.GetRotation().GetNormalized();
	const FVector Forward = CandidateRotation.GetForwardVector().GetSafeNormal();
	const FVector Right = CandidateRotation.GetRightVector().GetSafeNormal();
	const FVector Up = FVector::UpVector;
	const FVector Extent = OutResult.ValidationExtent;
	const float GroundNormalThreshold = Settings ? FMath::Clamp(Settings->PoliceVehicleSupportGroundNormalThreshold, 0.1f, 1.0f) : 0.68f;
	const float BodyClearance = Settings ? FMath::Max(0.0f, Settings->PoliceVehicleValidationBodyClearanceCm) : 24.0f;
	const float BodySweepStartHeight = Settings ? FMath::Max(0.0f, Settings->PoliceVehicleValidationSweepStartHeightCm) : 90.0f;
	const float GroundTraceStartHeight = Settings ? FMath::Max(10.0f, Settings->PoliceVehicleGroundProbeStartHeightCm) : 140.0f;
	const float GroundTraceDistance = Settings ? FMath::Max(50.0f, Settings->PoliceVehicleGroundProbeDistanceCm) : 360.0f;
	const int32 RequiredGroundSupportPoints = Settings
		? FMath::Clamp(Settings->PoliceVehicleRequiredGroundSupportPoints, 1, 5)
		: 4;
	OutResult.RequiredGroundSupportPoints = RequiredGroundSupportPoints;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PoliceVehicleActivationValidation), false);
	const AActor* VehicleActor = Vehicle;
	if (VehicleActor)
	{
		QueryParams.AddIgnoredActor(VehicleActor);
	}
	if (AdditionalIgnoredActor)
	{
		QueryParams.AddIgnoredActor(AdditionalIgnoredActor);
	}

	const FCollisionObjectQueryParams BlockingObjectParams = MakePoliceVehicleBlockingObjectParams();
	const FVector BodyExtent(Extent.X, Extent.Y, FMath::Max(45.0f, Extent.Z * 0.72f));
	const FVector BodyCenter = CandidateLocation + Up * (BodyExtent.Z + BodyClearance);
	TArray<FHitResult> BodyHits;
	World->SweepMultiByObjectType(
		BodyHits,
		BodyCenter + Up * BodySweepStartHeight,
		BodyCenter,
		CandidateRotation,
		BlockingObjectParams,
		FCollisionShape::MakeBox(BodyExtent),
		QueryParams);

	for (const FHitResult& Hit : BodyHits)
	{
		if (ShouldIgnoreHitActor(Hit, VehicleActor, AdditionalIgnoredActor))
		{
			continue;
		}

		if (IsPoliceVehicleSupportSurfaceHit(Hit, CandidateLocation, GroundNormalThreshold))
		{
			OutResult.bTreatedAsGroundSupport = true;
			continue;
		}

		FillBlockingHitResult(OutResult, Hit.bStartPenetrating ? TEXT("BodyStartPenetrating") : TEXT("BodyBlocked"), Hit);
		AppendPoliceVehicleSpawnValidationLog(OutResult);
		return false;
	}

	const FVector ProbeOffsets[5] =
	{
		FVector::ZeroVector,
		Forward * Extent.X * 0.68f - Right * Extent.Y * 0.72f,
		Forward * Extent.X * 0.68f + Right * Extent.Y * 0.72f,
		-Forward * Extent.X * 0.68f - Right * Extent.Y * 0.72f,
		-Forward * Extent.X * 0.68f + Right * Extent.Y * 0.72f
	};

	int32 SupportedPoints = 0;
	for (int32 ProbeIndex = 0; ProbeIndex < 5; ++ProbeIndex)
	{
		const FVector ProbeLocation = CandidateLocation + ProbeOffsets[ProbeIndex];
		TArray<FHitResult> GroundHits;
		World->LineTraceMultiByObjectType(
			GroundHits,
			ProbeLocation + Up * GroundTraceStartHeight,
			ProbeLocation - Up * GroundTraceDistance,
			BlockingObjectParams,
			QueryParams);

		bool bPointSupported = false;
		for (const FHitResult& Hit : GroundHits)
		{
			if (ShouldIgnoreHitActor(Hit, VehicleActor, AdditionalIgnoredActor))
			{
				continue;
			}

			if (IsPoliceVehicleSupportSurfaceHit(Hit, CandidateLocation, GroundNormalThreshold))
			{
				bPointSupported = true;
				++SupportedPoints;
				OutResult.bTreatedAsGroundSupport = true;
				break;
			}

			FillBlockingHitResult(OutResult, FString::Printf(TEXT("GroundProbeBlocked index=%d"), ProbeIndex), Hit);
			OutResult.GroundSupportPoints = SupportedPoints;
			AppendPoliceVehicleSpawnValidationLog(OutResult);
			return false;
		}

		if (!bPointSupported)
		{
			OutResult.RejectionReason = FString::Printf(TEXT("NoGroundSupport index=%d"), ProbeIndex);
		}
	}

	OutResult.GroundSupportPoints = SupportedPoints;
	if (SupportedPoints < RequiredGroundSupportPoints)
	{
		FillRejectedResult(
			OutResult,
			FString::Printf(TEXT("InsufficientGroundSupport points=%d required=%d"), SupportedPoints, RequiredGroundSupportPoints));
		OutResult.GroundSupportPoints = SupportedPoints;
		AppendPoliceVehicleSpawnValidationLog(OutResult);
		return false;
	}

	OutResult.bValid = true;
	OutResult.RejectionReason = TEXT("Accepted");
	AppendPoliceVehicleSpawnValidationLog(OutResult);
	return true;
}

void AppendPoliceVehicleSpawnValidationLog(const FPoliceVehicleSpawnValidationResult& Result)
{
	const UPolicePursuitV2Settings* Settings = UPolicePursuitV2Settings::Get();
	if (Settings && !Settings->bEnableSpawnValidationFileLog)
	{
		return;
	}

	const FString LogDirectory = FPaths::ProjectSavedDir() / TEXT("AI");
	IFileManager::Get().MakeDirectory(*LogDirectory, true);
	const FString LogFilePath = LogDirectory / TEXT("PoliceVehicleSpawnValidationDebug.log");
	const FString FullLine = FString::Printf(
		TEXT("[%s] build=%s source=%s retry=%d accepted=%d reason=%s loc=%s rot=%s extent=%s ground=%d/%d actor=%s component=%s object=%s normal=%s support=%d"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		*GetPoliceV2BuildConfigString(),
		*Result.SourcePath,
		Result.RetryCount,
		Result.bValid ? 1 : 0,
		*Result.RejectionReason,
		*Result.CandidateTransform.GetLocation().ToCompactString(),
		*Result.CandidateTransform.Rotator().ToCompactString(),
		*Result.ValidationExtent.ToCompactString(),
		Result.GroundSupportPoints,
		Result.RequiredGroundSupportPoints,
		*Result.BlockingActorName,
		*Result.BlockingComponentName,
		*Result.CollisionObjectType,
		*Result.HitNormal.ToCompactString(),
		Result.bTreatedAsGroundSupport ? 1 : 0);
	FFileHelper::SaveStringToFile(FullLine + LINE_TERMINATOR, *LogFilePath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
}
}
