#include "MyGame/Actor/TestCityGeneratorActor.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ATestCityGeneratorActor::ATestCityGeneratorActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BuildingInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("BuildingInstances"));
	BuildingInstances->SetupAttachment(SceneRoot);

	RoadInstances = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("RoadInstances"));
	RoadInstances->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultCubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultCubeMeshFinder.Succeeded())
	{
		BuildingMesh = DefaultCubeMeshFinder.Object;
		RoadMesh = DefaultCubeMeshFinder.Object;
		BuildingInstances->SetStaticMesh(BuildingMesh);
		RoadInstances->SetStaticMesh(RoadMesh);
	}
}

void ATestCityGeneratorActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bGenerateOnConstruction)
	{
		RebuildCity();
	}
}

void ATestCityGeneratorActor::RegenerateCity()
{
	RebuildCity();
}

void ATestCityGeneratorActor::RandomizeSeed()
{
	Seed = FMath::Rand();
	RebuildCity();
}

void ATestCityGeneratorActor::ClearGeneratedCity()
{
	if (BuildingInstances)
	{
		BuildingInstances->ClearInstances();
	}

	if (RoadInstances)
	{
		RoadInstances->ClearInstances();
	}

	LastGeneratedBuildingCount = 0;
	LastGeneratedRoadCount = 0;
	LastGeneratedCitySize = FVector2D::ZeroVector;
}

void ATestCityGeneratorActor::RebuildCity()
{
	if (!BuildingInstances || !RoadInstances)
	{
		return;
	}

	ConfigureInstancedComponent(*BuildingInstances, BuildingMesh, bBuildingCollision);
	ConfigureInstancedComponent(*RoadInstances, RoadMesh, bRoadCollision);
	BuildingInstances->ClearInstances();
	RoadInstances->ClearInstances();
	LastGeneratedBuildingCount = 0;
	LastGeneratedRoadCount = 0;

	const int32 ClampedBlocksX = FMath::Clamp(BlocksX, 1, 32);
	const int32 ClampedBlocksY = FMath::Clamp(BlocksY, 1, 32);
	const int32 ClampedLotsPerBlockX = FMath::Clamp(LotsPerBlockX, 1, 12);
	const int32 ClampedLotsPerBlockY = FMath::Clamp(LotsPerBlockY, 1, 12);
	const float ClampedLotSize = FMath::Max(200.0f, LotSize);
	const float ClampedStreetWidth = FMath::Max(200.0f, StreetWidth);
	const float BlockSizeX = ClampedLotsPerBlockX * ClampedLotSize;
	const float BlockSizeY = ClampedLotsPerBlockY * ClampedLotSize;
	const float CitySizeX = ClampedBlocksX * BlockSizeX + (ClampedBlocksX + 1) * ClampedStreetWidth;
	const float CitySizeY = ClampedBlocksY * BlockSizeY + (ClampedBlocksY + 1) * ClampedStreetWidth;
	const FVector CityOffset = bCenterCityOnActor
		? FVector(-CitySizeX * 0.5f, -CitySizeY * 0.5f, 0.0f)
		: FVector::ZeroVector;

	LastGeneratedCitySize = FVector2D(CitySizeX, CitySizeY);

	if (bGenerateRoadVisuals)
	{
		const float RoadHeight = FMath::Max(1.0f, RoadVisualHeight);
		for (int32 RoadIndexX = 0; RoadIndexX <= ClampedBlocksX; ++RoadIndexX)
		{
			const float RoadStartX = RoadIndexX * (BlockSizeX + ClampedStreetWidth);
			AddRoadInstance(
				CityOffset + FVector(RoadStartX + ClampedStreetWidth * 0.5f, CitySizeY * 0.5f, RoadHeight * 0.5f),
				FVector(ClampedStreetWidth, CitySizeY, RoadHeight));
		}

		for (int32 RoadIndexY = 0; RoadIndexY <= ClampedBlocksY; ++RoadIndexY)
		{
			const float RoadStartY = RoadIndexY * (BlockSizeY + ClampedStreetWidth);
			AddRoadInstance(
				CityOffset + FVector(CitySizeX * 0.5f, RoadStartY + ClampedStreetWidth * 0.5f, RoadHeight * 0.5f),
				FVector(CitySizeX, ClampedStreetWidth, RoadHeight));
		}
	}

	FRandomStream RandomStream(Seed);
	const float MinFootprint = FMath::Max(100.0f, FMath::Min(MinBuildingFootprint, MaxBuildingFootprint));
	const float MaxFootprint = FMath::Max(MinFootprint, MaxBuildingFootprint);
	const float MinHeight = FMath::Max(100.0f, FMath::Min(MinBuildingHeight, MaxBuildingHeight));
	const float MaxHeight = FMath::Max(MinHeight, MaxBuildingHeight);
	const float ClampedEmptyLotChance = FMath::Clamp(EmptyLotChance, 0.0f, 0.85f);
	const float ClampedTallBuildingChance = FMath::Clamp(TallBuildingChance, 0.0f, 1.0f);

	for (int32 BlockX = 0; BlockX < ClampedBlocksX; ++BlockX)
	{
		for (int32 BlockY = 0; BlockY < ClampedBlocksY; ++BlockY)
		{
			const FVector BlockOrigin = CityOffset + FVector(
				ClampedStreetWidth + BlockX * (BlockSizeX + ClampedStreetWidth),
				ClampedStreetWidth + BlockY * (BlockSizeY + ClampedStreetWidth),
				0.0f);

			for (int32 LotX = 0; LotX < ClampedLotsPerBlockX; ++LotX)
			{
				for (int32 LotY = 0; LotY < ClampedLotsPerBlockY; ++LotY)
				{
					if (RandomStream.FRand() < ClampedEmptyLotChance)
					{
						continue;
					}

					const float FootprintX = FMath::Min(ClampedLotSize * 0.92f, RandomStream.FRandRange(MinFootprint, MaxFootprint));
					const float FootprintY = FMath::Min(ClampedLotSize * 0.92f, RandomStream.FRandRange(MinFootprint, MaxFootprint));
					float BuildingHeight = RandomStream.FRandRange(MinHeight, MaxHeight);
					if (RandomStream.FRand() < ClampedTallBuildingChance)
					{
						BuildingHeight *= FMath::Max(1.0f, TallBuildingHeightMultiplier);
					}

					const FVector LotCenter = BlockOrigin + FVector(
						LotX * ClampedLotSize + ClampedLotSize * 0.5f,
						LotY * ClampedLotSize + ClampedLotSize * 0.5f,
						BuildingHeight * 0.5f);
					const FVector Jitter(
						RandomStream.FRandRange(-ClampedLotSize * 0.08f, ClampedLotSize * 0.08f),
						RandomStream.FRandRange(-ClampedLotSize * 0.08f, ClampedLotSize * 0.08f),
						0.0f);

					AddBuildingInstance(LotCenter + Jitter, FVector(FootprintX, FootprintY, BuildingHeight));
				}
			}
		}
	}

	BuildingInstances->BuildTreeIfOutdated(true, true);
	RoadInstances->BuildTreeIfOutdated(true, true);
}

void ATestCityGeneratorActor::ConfigureInstancedComponent(
	UHierarchicalInstancedStaticMeshComponent& Component,
	UStaticMesh* Mesh,
	const bool bEnableCollision) const
{
	Component.SetStaticMesh(Mesh);
	Component.SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Component.SetCollisionResponseToAllChannels(bEnableCollision ? ECR_Block : ECR_Ignore);
	Component.SetGenerateOverlapEvents(false);
	Component.SetCanEverAffectNavigation(bEnableCollision && bAffectNavigation);
	Component.bSelectable = true;
}

void ATestCityGeneratorActor::AddBuildingInstance(const FVector& LocalLocation, const FVector& DesiredSize)
{
	if (!BuildingInstances || !BuildingMesh)
	{
		return;
	}

	const FTransform InstanceTransform(FRotator::ZeroRotator, LocalLocation, BuildMeshScaleForSize(BuildingMesh, DesiredSize));
	BuildingInstances->AddInstance(InstanceTransform);
	++LastGeneratedBuildingCount;
}

void ATestCityGeneratorActor::AddRoadInstance(const FVector& LocalLocation, const FVector& DesiredSize)
{
	if (!RoadInstances || !RoadMesh)
	{
		return;
	}

	const FTransform InstanceTransform(FRotator::ZeroRotator, LocalLocation, BuildMeshScaleForSize(RoadMesh, DesiredSize));
	RoadInstances->AddInstance(InstanceTransform);
	++LastGeneratedRoadCount;
}

FVector ATestCityGeneratorActor::BuildMeshScaleForSize(const UStaticMesh* Mesh, const FVector& DesiredSize) const
{
	if (!Mesh)
	{
		return FVector::OneVector;
	}

	const FVector MeshSize = Mesh->GetBoundingBox().GetSize();
	return FVector(
		MeshSize.X > KINDA_SMALL_NUMBER ? DesiredSize.X / MeshSize.X : 1.0f,
		MeshSize.Y > KINDA_SMALL_NUMBER ? DesiredSize.Y / MeshSize.Y : 1.0f,
		MeshSize.Z > KINDA_SMALL_NUMBER ? DesiredSize.Z / MeshSize.Z : 1.0f);
}
