#include "MyGame/Weapon/Actors/MineTrajectoryPreviewActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"

AMineTrajectoryPreviewActor::AMineTrajectoryPreviewActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DotInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DotInstances"));
	DotInstances->SetupAttachment(SceneRoot);
	DotInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DotInstances->SetGenerateOverlapEvents(false);
	DotInstances->SetCastShadow(false);

	LandingMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LandingMarker"));
	LandingMarker->SetupAttachment(SceneRoot);
	LandingMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LandingMarker->SetGenerateOverlapEvents(false);
	LandingMarker->SetCastShadow(false);
	LandingMarker->SetVisibility(false, true);
	LandingMarker->SetHiddenInGame(true, true);

	TrajectoryNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrajectoryNiagaraComponent"));
	TrajectoryNiagaraComponent->SetupAttachment(SceneRoot);
	TrajectoryNiagaraComponent->SetAutoActivate(false);
	TrajectoryNiagaraComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TrajectoryNiagaraComponent->SetHiddenInGame(true, true);

	LandingNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("LandingNiagaraComponent"));
	LandingNiagaraComponent->SetupAttachment(SceneRoot);
	LandingNiagaraComponent->SetAutoActivate(false);
	LandingNiagaraComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LandingNiagaraComponent->SetHiddenInGame(true, true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DotMeshFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DotMeshFinder.Succeeded())
	{
		DotInstances->SetStaticMesh(DotMeshFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> RibbonMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (RibbonMeshFinder.Succeeded())
	{
		DefaultRibbonMesh = RibbonMeshFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> LandingMeshFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (LandingMeshFinder.Succeeded())
	{
		LandingMarker->SetStaticMesh(LandingMeshFinder.Object);
	}

	SetActorHiddenInGame(true);
}

void AMineTrajectoryPreviewActor::UpdatePreview(
	const FWeaponMineConfig& Config,
	const FPredictProjectilePathResult& PathResult,
	const bool bValidLanding)
{
	SetActorHiddenInGame(false);
	ApplyPreviewMeshes(Config);
	const bool bUseSplineRibbonPreview = UpdateSplineRibbonPreview(Config, PathResult, bValidLanding);
	UpdateNiagaraPreview(Config, PathResult, bValidLanding);

	const bool bUseNiagaraPreview = Config.PreviewNiagaraSystem || Config.LandingNiagaraSystem;
	if (bUseNiagaraPreview && Config.bHideMeshPreviewWhenNiagaraActive)
	{
		HideMeshPreview();
		return;
	}

	UpdateMeshPreview(Config, PathResult, bValidLanding);
	if (bUseSplineRibbonPreview && Config.bHideDotsWhenRibbonActive)
	{
		HideDotPreview();
	}
}

void AMineTrajectoryPreviewActor::HidePreview()
{
	SetActorHiddenInGame(true);
	HideRibbonPreview();
	HideMeshPreview();
	HideNiagaraPreview();
}

void AMineTrajectoryPreviewActor::ApplyPreviewMeshes(const FWeaponMineConfig& Config)
{
	if (DotInstances && Config.PreviewDotMesh)
	{
		DotInstances->SetStaticMesh(Config.PreviewDotMesh);
	}

	if (LandingMarker && Config.LandingMarkerMesh)
	{
		LandingMarker->SetStaticMesh(Config.LandingMarkerMesh);
	}
}

void AMineTrajectoryPreviewActor::UpdateMeshPreview(
	const FWeaponMineConfig& Config,
	const FPredictProjectilePathResult& PathResult,
	const bool bValidLanding)
{
	if (DotInstances)
	{
		DotInstances->ClearInstances();

		const int32 NumPathPoints = PathResult.PathData.Num();
		const int32 MaxPoints = FMath::Clamp(Config.PreviewMaxPoints, 2, 64);
		const int32 Step = FMath::Max(1, FMath::CeilToInt(static_cast<float>(NumPathPoints) / static_cast<float>(MaxPoints)));
		const FTransform ScaleTransform(FRotator::ZeroRotator, FVector::ZeroVector, Config.PreviewDotScale);

		for (int32 PointIndex = 0; PointIndex < NumPathPoints; PointIndex += Step)
		{
			const FVector PointLocation = PathResult.PathData[PointIndex].Location;
			FTransform InstanceTransform = ScaleTransform;
			InstanceTransform.SetLocation(PointLocation);
			DotInstances->AddInstance(InstanceTransform, true);
		}

		if (Config.PreviewValidMaterial || Config.PreviewInvalidMaterial)
		{
			DotInstances->SetMaterial(0, bValidLanding ? Config.PreviewValidMaterial : Config.PreviewInvalidMaterial);
		}
	}

	if (!LandingMarker)
	{
		return;
	}

	const bool bHasLandingHit = PathResult.HitResult.bBlockingHit;
	LandingMarker->SetVisibility(bHasLandingHit, true);
	LandingMarker->SetHiddenInGame(!bHasLandingHit, true);
	if (!bHasLandingHit)
	{
		return;
	}

	if (Config.PreviewValidMaterial || Config.PreviewInvalidMaterial)
	{
		LandingMarker->SetMaterial(0, bValidLanding ? Config.PreviewValidMaterial : Config.PreviewInvalidMaterial);
	}

	const FVector SurfaceNormal = PathResult.HitResult.ImpactNormal.IsNearlyZero()
		? FVector::UpVector
		: PathResult.HitResult.ImpactNormal.GetSafeNormal();
	const FRotator LandingRotation = FRotationMatrix::MakeFromZ(SurfaceNormal).Rotator();
	const FVector LandingLocation = PathResult.HitResult.ImpactPoint + (SurfaceNormal * 2.0f);
	LandingMarker->SetWorldLocationAndRotation(LandingLocation, LandingRotation);
	LandingMarker->SetWorldScale3D(Config.LandingMarkerScale);
}

bool AMineTrajectoryPreviewActor::UpdateSplineRibbonPreview(
	const FWeaponMineConfig& Config,
	const FPredictProjectilePathResult& PathResult,
	const bool bValidLanding)
{
	if (!Config.bUseSplineRibbonPreview)
	{
		HideRibbonPreview();
		return false;
	}

	const TArray<FVector> PathPoints = BuildSampledPathPoints(PathResult, Config.PreviewRibbonMaxPoints);
	if (PathPoints.Num() < 2)
	{
		HideRibbonPreview();
		return false;
	}

	UStaticMesh* RibbonMesh = Config.PreviewRibbonMesh ? Config.PreviewRibbonMesh.Get() : DefaultRibbonMesh.Get();
	if (!RibbonMesh)
	{
		HideRibbonPreview();
		return false;
	}

	UMaterialInterface* RibbonMaterial = bValidLanding
		? (Config.PreviewRibbonValidMaterial ? Config.PreviewRibbonValidMaterial.Get() : Config.PreviewValidMaterial.Get())
		: (Config.PreviewRibbonInvalidMaterial ? Config.PreviewRibbonInvalidMaterial.Get() : Config.PreviewInvalidMaterial.Get());

	const FTransform RootTransform = SceneRoot ? SceneRoot->GetComponentTransform() : FTransform::Identity;
	const float WidthScale = FMath::Max(0.1f, Config.PreviewRibbonWidth) / 100.0f;
	const float ThicknessScale = FMath::Max(0.1f, Config.PreviewRibbonThickness) / 100.0f;
	const FVector2D RibbonScale(WidthScale, ThicknessScale);
	const float TangentScale = FMath::Clamp(Config.PreviewRibbonTangentScale, 0.05f, 2.0f);
	const int32 SegmentCount = PathPoints.Num() - 1;

	for (int32 SegmentIndex = 0; SegmentIndex < SegmentCount; ++SegmentIndex)
	{
		USplineMeshComponent* Segment = GetOrCreateRibbonSegment(SegmentIndex);
		if (!Segment)
		{
			continue;
		}

		const FVector StartWorld = PathPoints[SegmentIndex];
		const FVector EndWorld = PathPoints[SegmentIndex + 1];
		const FVector StartLocal = RootTransform.InverseTransformPosition(StartWorld);
		const FVector EndLocal = RootTransform.InverseTransformPosition(EndWorld);

		const FVector PreviousWorld = SegmentIndex > 0 ? PathPoints[SegmentIndex - 1] : StartWorld;
		const FVector NextWorld = SegmentIndex + 2 < PathPoints.Num() ? PathPoints[SegmentIndex + 2] : EndWorld;
		const FVector StartTangentLocal = RootTransform.InverseTransformVector((EndWorld - PreviousWorld) * TangentScale);
		const FVector EndTangentLocal = RootTransform.InverseTransformVector((NextWorld - StartWorld) * TangentScale);

		Segment->SetStaticMesh(RibbonMesh);
		Segment->SetForwardAxis(ESplineMeshAxis::X, false);
		Segment->SetStartScale(RibbonScale, false);
		Segment->SetEndScale(RibbonScale, false);
		Segment->SetStartAndEnd(StartLocal, StartTangentLocal, EndLocal, EndTangentLocal, true);
		if (RibbonMaterial)
		{
			Segment->SetMaterial(0, RibbonMaterial);
		}
		Segment->SetHiddenInGame(false, true);
		Segment->SetVisibility(true, true);
	}

	for (int32 SegmentIndex = SegmentCount; SegmentIndex < RibbonSegments.Num(); ++SegmentIndex)
	{
		if (USplineMeshComponent* Segment = RibbonSegments[SegmentIndex])
		{
			Segment->SetHiddenInGame(true, true);
			Segment->SetVisibility(false, true);
		}
	}

	return true;
}

void AMineTrajectoryPreviewActor::UpdateNiagaraPreview(
	const FWeaponMineConfig& Config,
	const FPredictProjectilePathResult& PathResult,
	const bool bValidLanding)
{
	const FLinearColor PreviewColor = bValidLanding ? Config.PreviewNiagaraValidColor : Config.PreviewNiagaraInvalidColor;

	if (TrajectoryNiagaraComponent)
	{
		if (Config.PreviewNiagaraSystem)
		{
			if (TrajectoryNiagaraComponent->GetAsset() != Config.PreviewNiagaraSystem)
			{
				TrajectoryNiagaraComponent->SetAsset(Config.PreviewNiagaraSystem);
			}

			const TArray<FVector> PathPoints = BuildSampledPathPoints(PathResult, Config.PreviewNiagaraMaxPoints);
			UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayPosition(
				TrajectoryNiagaraComponent,
				Config.PreviewNiagaraPointsParameterName,
				PathPoints);
			TrajectoryNiagaraComponent->SetVariableFloat(Config.PreviewNiagaraPointCountParameterName, static_cast<float>(PathPoints.Num()));
			TrajectoryNiagaraComponent->SetVariableLinearColor(Config.PreviewNiagaraColorParameterName, PreviewColor);
			TrajectoryNiagaraComponent->SetVariableFloat(Config.PreviewNiagaraRibbonWidthParameterName, Config.PreviewNiagaraRibbonWidth);
			TrajectoryNiagaraComponent->SetVariableBool(Config.PreviewNiagaraValidParameterName, bValidLanding);
			TrajectoryNiagaraComponent->SetHiddenInGame(false, true);
			TrajectoryNiagaraComponent->SetVisibility(true, true);
			if (!TrajectoryNiagaraComponent->IsActive())
			{
				TrajectoryNiagaraComponent->Activate(true);
			}
		}
		else
		{
			TrajectoryNiagaraComponent->Deactivate();
			TrajectoryNiagaraComponent->SetHiddenInGame(true, true);
			TrajectoryNiagaraComponent->SetVisibility(false, true);
		}
	}

	if (!LandingNiagaraComponent)
	{
		return;
	}

	const bool bHasLandingHit = PathResult.HitResult.bBlockingHit;
	if (!Config.LandingNiagaraSystem || !bHasLandingHit)
	{
		LandingNiagaraComponent->Deactivate();
		LandingNiagaraComponent->SetHiddenInGame(true, true);
		LandingNiagaraComponent->SetVisibility(false, true);
		return;
	}

	if (LandingNiagaraComponent->GetAsset() != Config.LandingNiagaraSystem)
	{
		LandingNiagaraComponent->SetAsset(Config.LandingNiagaraSystem);
	}

	const FVector SurfaceNormal = PathResult.HitResult.ImpactNormal.IsNearlyZero()
		? FVector::UpVector
		: PathResult.HitResult.ImpactNormal.GetSafeNormal();
	const FRotator LandingRotation = FRotationMatrix::MakeFromZ(SurfaceNormal).Rotator();
	const FVector LandingLocation = PathResult.HitResult.ImpactPoint + (SurfaceNormal * 2.0f);
	LandingNiagaraComponent->SetWorldLocationAndRotation(LandingLocation, LandingRotation);
	LandingNiagaraComponent->SetVariableLinearColor(Config.LandingNiagaraColorParameterName, PreviewColor);
	LandingNiagaraComponent->SetVariableFloat(Config.LandingNiagaraRadiusParameterName, Config.LandingNiagaraRadius);
	LandingNiagaraComponent->SetVariableBool(Config.LandingNiagaraValidParameterName, bValidLanding);
	LandingNiagaraComponent->SetHiddenInGame(false, true);
	LandingNiagaraComponent->SetVisibility(true, true);
	if (!LandingNiagaraComponent->IsActive())
	{
		LandingNiagaraComponent->Activate(true);
	}
}

USplineMeshComponent* AMineTrajectoryPreviewActor::GetOrCreateRibbonSegment(const int32 SegmentIndex)
{
	if (RibbonSegments.IsValidIndex(SegmentIndex) && RibbonSegments[SegmentIndex])
	{
		return RibbonSegments[SegmentIndex];
	}

	while (RibbonSegments.Num() <= SegmentIndex)
	{
		RibbonSegments.Add(nullptr);
	}

	USplineMeshComponent* Segment = NewObject<USplineMeshComponent>(this);
	if (!Segment)
	{
		return nullptr;
	}

	Segment->SetMobility(EComponentMobility::Movable);
	Segment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Segment->SetGenerateOverlapEvents(false);
	Segment->SetCastShadow(false);
	Segment->SetHiddenInGame(true, true);
	Segment->SetVisibility(false, true);
	Segment->AttachToComponent(SceneRoot, FAttachmentTransformRules::KeepRelativeTransform);
	Segment->RegisterComponent();

	RibbonSegments[SegmentIndex] = Segment;
	return Segment;
}

void AMineTrajectoryPreviewActor::HideDotPreview()
{
	if (DotInstances)
	{
		DotInstances->ClearInstances();
	}
}

void AMineTrajectoryPreviewActor::HideRibbonPreview()
{
	for (USplineMeshComponent* Segment : RibbonSegments)
	{
		if (!Segment)
		{
			continue;
		}

		Segment->SetHiddenInGame(true, true);
		Segment->SetVisibility(false, true);
	}
}

void AMineTrajectoryPreviewActor::HideMeshPreview()
{
	if (DotInstances)
	{
		DotInstances->ClearInstances();
	}

	if (LandingMarker)
	{
		LandingMarker->SetVisibility(false, true);
		LandingMarker->SetHiddenInGame(true, true);
	}
}

void AMineTrajectoryPreviewActor::HideNiagaraPreview()
{
	if (TrajectoryNiagaraComponent)
	{
		TrajectoryNiagaraComponent->Deactivate();
		TrajectoryNiagaraComponent->SetHiddenInGame(true, true);
		TrajectoryNiagaraComponent->SetVisibility(false, true);
	}

	if (LandingNiagaraComponent)
	{
		LandingNiagaraComponent->Deactivate();
		LandingNiagaraComponent->SetHiddenInGame(true, true);
		LandingNiagaraComponent->SetVisibility(false, true);
	}
}

TArray<FVector> AMineTrajectoryPreviewActor::BuildSampledPathPoints(
	const FPredictProjectilePathResult& PathResult,
	const int32 MaxPointCount) const
{
	TArray<FVector> PathPoints;
	const int32 NumPathPoints = PathResult.PathData.Num();
	if (NumPathPoints <= 0)
	{
		return PathPoints;
	}

	const int32 MaxPoints = FMath::Clamp(MaxPointCount, 2, 128);
	const int32 Step = FMath::Max(1, FMath::CeilToInt(static_cast<float>(NumPathPoints) / static_cast<float>(MaxPoints)));
	PathPoints.Reserve(FMath::Min(NumPathPoints, MaxPoints));

	for (int32 PointIndex = 0; PointIndex < NumPathPoints; PointIndex += Step)
	{
		PathPoints.Add(PathResult.PathData[PointIndex].Location);
	}

	if (PathResult.HitResult.bBlockingHit)
	{
		const FVector SurfaceNormal = PathResult.HitResult.ImpactNormal.IsNearlyZero()
			? FVector::UpVector
			: PathResult.HitResult.ImpactNormal.GetSafeNormal();
		const FVector LandingLocation = PathResult.HitResult.ImpactPoint + (SurfaceNormal * 2.0f);
		if (PathPoints.IsEmpty() || !PathPoints.Last().Equals(LandingLocation, 1.0f))
		{
			PathPoints.Add(LandingLocation);
		}
	}

	return PathPoints;
}
