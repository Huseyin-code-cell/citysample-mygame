#include "MyGame/Actor/MazeGeneratorActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
enum class EMazeDirection : uint8
{
	North,
	East,
	South,
	West
};

struct FMazeCell
{
	bool bVisited = false;
	bool bNorthWall = true;
	bool bEastWall = true;
	bool bSouthWall = true;
	bool bWestWall = true;
};

int32 GetCellIndex(const int32 Column, const int32 Row, const int32 ColumnCount)
{
	return Row * ColumnCount + Column;
}

bool& GetWall(FMazeCell& Cell, const EMazeDirection Direction)
{
	switch (Direction)
	{
	case EMazeDirection::North:
		return Cell.bNorthWall;
	case EMazeDirection::East:
		return Cell.bEastWall;
	case EMazeDirection::South:
		return Cell.bSouthWall;
	default:
		return Cell.bWestWall;
	}
}

bool HasWall(const FMazeCell& Cell, const EMazeDirection Direction)
{
	switch (Direction)
	{
	case EMazeDirection::North:
		return Cell.bNorthWall;
	case EMazeDirection::East:
		return Cell.bEastWall;
	case EMazeDirection::South:
		return Cell.bSouthWall;
	default:
		return Cell.bWestWall;
	}
}

EMazeDirection GetOppositeDirection(const EMazeDirection Direction)
{
	switch (Direction)
	{
	case EMazeDirection::North:
		return EMazeDirection::South;
	case EMazeDirection::East:
		return EMazeDirection::West;
	case EMazeDirection::South:
		return EMazeDirection::North;
	default:
		return EMazeDirection::East;
	}
}

FIntPoint GetNeighborCell(const FIntPoint& Cell, const EMazeDirection Direction)
{
	switch (Direction)
	{
	case EMazeDirection::North:
		return FIntPoint(Cell.X, Cell.Y + 1);
	case EMazeDirection::East:
		return FIntPoint(Cell.X + 1, Cell.Y);
	case EMazeDirection::South:
		return FIntPoint(Cell.X, Cell.Y - 1);
	default:
		return FIntPoint(Cell.X - 1, Cell.Y);
	}
}

bool IsInsideMaze(const FIntPoint& Cell, const int32 ColumnCount, const int32 RowCount)
{
	return Cell.X >= 0 && Cell.X < ColumnCount && Cell.Y >= 0 && Cell.Y < RowCount;
}

EMazeBoundarySide ToBoundarySide(const EMazeExitRule ExitRule)
{
	switch (ExitRule)
	{
	case EMazeExitRule::North:
		return EMazeBoundarySide::North;
	case EMazeExitRule::East:
		return EMazeBoundarySide::East;
	case EMazeExitRule::South:
		return EMazeBoundarySide::South;
	case EMazeExitRule::West:
		return EMazeBoundarySide::West;
	default:
		return EMazeBoundarySide::Random;
	}
}

EMazeBoundarySide GetOppositeBoundarySide(const EMazeBoundarySide Side)
{
	switch (Side)
	{
	case EMazeBoundarySide::North:
		return EMazeBoundarySide::South;
	case EMazeBoundarySide::East:
		return EMazeBoundarySide::West;
	case EMazeBoundarySide::South:
		return EMazeBoundarySide::North;
	case EMazeBoundarySide::West:
		return EMazeBoundarySide::East;
	default:
		return EMazeBoundarySide::South;
	}
}

EMazeBoundarySide ResolveRandomBoundarySide(FRandomStream& RandomStream)
{
	switch (RandomStream.RandRange(0, 3))
	{
	case 0:
		return EMazeBoundarySide::North;
	case 1:
		return EMazeBoundarySide::East;
	case 2:
		return EMazeBoundarySide::South;
	default:
		return EMazeBoundarySide::West;
	}
}

EMazeBoundarySide ResolveEntranceSide(const EMazeBoundarySide EntranceSide, FRandomStream& RandomStream)
{
	return EntranceSide == EMazeBoundarySide::Random
		? ResolveRandomBoundarySide(RandomStream)
		: EntranceSide;
}

EMazeBoundarySide ResolveExitSide(
	const EMazeBoundarySide ResolvedEntranceSide,
	const EMazeExitRule ExitRule,
	FRandomStream& RandomStream)
{
	if (ExitRule == EMazeExitRule::OppositeEntrance)
	{
		return GetOppositeBoundarySide(ResolvedEntranceSide);
	}

	if (ExitRule == EMazeExitRule::RandomDifferentSide)
	{
		EMazeBoundarySide CandidateSide = ResolveRandomBoundarySide(RandomStream);
		for (int32 AttemptIndex = 0; AttemptIndex < 8 && CandidateSide == ResolvedEntranceSide; ++AttemptIndex)
		{
			CandidateSide = ResolveRandomBoundarySide(RandomStream);
		}
		return CandidateSide == ResolvedEntranceSide
			? GetOppositeBoundarySide(ResolvedEntranceSide)
			: CandidateSide;
	}

	return ToBoundarySide(ExitRule);
}

FIntPoint SelectBoundaryCell(
	const EMazeBoundarySide Side,
	const int32 ColumnCount,
	const int32 RowCount,
	FRandomStream& RandomStream)
{
	switch (Side)
	{
	case EMazeBoundarySide::North:
		return FIntPoint(RandomStream.RandRange(0, ColumnCount - 1), RowCount - 1);
	case EMazeBoundarySide::East:
		return FIntPoint(ColumnCount - 1, RandomStream.RandRange(0, RowCount - 1));
	case EMazeBoundarySide::South:
		return FIntPoint(RandomStream.RandRange(0, ColumnCount - 1), 0);
	case EMazeBoundarySide::West:
		return FIntPoint(0, RandomStream.RandRange(0, RowCount - 1));
	default:
		return FIntPoint(0, 0);
	}
}

EMazeDirection BoundarySideToWallDirection(const EMazeBoundarySide Side)
{
	switch (Side)
	{
	case EMazeBoundarySide::North:
		return EMazeDirection::North;
	case EMazeBoundarySide::East:
		return EMazeDirection::East;
	case EMazeBoundarySide::South:
		return EMazeDirection::South;
	default:
		return EMazeDirection::West;
	}
}
}

AMazeGeneratorActor::AMazeGeneratorActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	WallInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
	WallInstances->SetupAttachment(SceneRoot);
	WallInstances->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WallInstances->SetCollisionResponseToAllChannels(ECR_Block);
	WallInstances->SetCanEverAffectNavigation(true);
	WallInstances->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultWallMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (DefaultWallMeshFinder.Succeeded())
	{
		WallMesh = DefaultWallMeshFinder.Object;
		WallInstances->SetStaticMesh(WallMesh);
	}
}

void AMazeGeneratorActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bGenerateOnConstruction)
	{
		RebuildMaze();
	}
}

void AMazeGeneratorActor::RegenerateMaze()
{
	RebuildMaze();
}

void AMazeGeneratorActor::RandomizeSeed()
{
	Seed = FMath::Rand();
	RebuildMaze();
}

void AMazeGeneratorActor::RebuildMaze()
{
	if (!WallInstances)
	{
		return;
	}

	WallInstances->ClearInstances();
	WallInstances->SetStaticMesh(WallMesh);

	if (!WallMesh)
	{
		return;
	}

	const int32 RowCount = FMath::Clamp(Rows, 2, 128);
	const int32 ColumnCount = FMath::Clamp(Columns, 2, 128);
	const float ResolvedCellSize = FMath::Max(50.0f, CellSize);
	const float ResolvedWallThickness = FMath::Max(1.0f, WallThickness);
	const float ResolvedWallHeight = FMath::Max(50.0f, WallHeight);
	const float ResolvedExtraOpeningChance = FMath::Clamp(ExtraOpeningChance, 0.0f, 0.75f);

	FRandomStream RandomStream(Seed);
	const EMazeBoundarySide ResolvedEntranceSide = ResolveEntranceSide(EntranceSide, RandomStream);
	const EMazeBoundarySide ResolvedExitSide = ResolveExitSide(ResolvedEntranceSide, ExitRule, RandomStream);

	TArray<FMazeCell> Cells;
	Cells.SetNum(RowCount * ColumnCount);

	const FIntPoint EntranceCell = SelectBoundaryCell(ResolvedEntranceSide, ColumnCount, RowCount, RandomStream);
	FIntPoint ExitCell = SelectBoundaryCell(ResolvedExitSide, ColumnCount, RowCount, RandomStream);
	if (ResolvedExitSide == ResolvedEntranceSide && ExitCell == EntranceCell && (ColumnCount > 2 || RowCount > 2))
	{
		for (int32 AttemptIndex = 0; AttemptIndex < 8 && ExitCell == EntranceCell; ++AttemptIndex)
		{
			ExitCell = SelectBoundaryCell(ResolvedExitSide, ColumnCount, RowCount, RandomStream);
		}
	}

	TArray<FIntPoint> Stack;
	Stack.Reserve(RowCount * ColumnCount);
	Cells[GetCellIndex(EntranceCell.X, EntranceCell.Y, ColumnCount)].bVisited = true;
	Stack.Add(EntranceCell);

	while (Stack.Num() > 0)
	{
		const FIntPoint CurrentCell = Stack.Last();

		TArray<EMazeDirection, TInlineAllocator<4>> AvailableDirections;
		for (const EMazeDirection Direction : { EMazeDirection::North, EMazeDirection::East, EMazeDirection::South, EMazeDirection::West })
		{
			const FIntPoint NeighborCell = GetNeighborCell(CurrentCell, Direction);
			if (!IsInsideMaze(NeighborCell, ColumnCount, RowCount))
			{
				continue;
			}

			const FMazeCell& NeighborMazeCell = Cells[GetCellIndex(NeighborCell.X, NeighborCell.Y, ColumnCount)];
			if (!NeighborMazeCell.bVisited)
			{
				AvailableDirections.Add(Direction);
			}
		}

		if (AvailableDirections.Num() == 0)
		{
			Stack.Pop();
			continue;
		}

		const EMazeDirection ChosenDirection = AvailableDirections[RandomStream.RandRange(0, AvailableDirections.Num() - 1)];
		const FIntPoint NeighborCell = GetNeighborCell(CurrentCell, ChosenDirection);

		FMazeCell& CurrentMazeCell = Cells[GetCellIndex(CurrentCell.X, CurrentCell.Y, ColumnCount)];
		FMazeCell& NeighborMazeCell = Cells[GetCellIndex(NeighborCell.X, NeighborCell.Y, ColumnCount)];
		GetWall(CurrentMazeCell, ChosenDirection) = false;
		GetWall(NeighborMazeCell, GetOppositeDirection(ChosenDirection)) = false;
		NeighborMazeCell.bVisited = true;
		Stack.Add(NeighborCell);
	}

	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		for (int32 Column = 0; Column < ColumnCount; ++Column)
		{
			FMazeCell& Cell = Cells[GetCellIndex(Column, Row, ColumnCount)];
			if (Column < ColumnCount - 1 && Cell.bEastWall && RandomStream.FRand() <= ResolvedExtraOpeningChance)
			{
				FMazeCell& EastCell = Cells[GetCellIndex(Column + 1, Row, ColumnCount)];
				Cell.bEastWall = false;
				EastCell.bWestWall = false;
			}

			if (Row < RowCount - 1 && Cell.bNorthWall && RandomStream.FRand() <= ResolvedExtraOpeningChance)
			{
				FMazeCell& NorthCell = Cells[GetCellIndex(Column, Row + 1, ColumnCount)];
				Cell.bNorthWall = false;
				NorthCell.bSouthWall = false;
			}
		}
	}

	GetWall(Cells[GetCellIndex(EntranceCell.X, EntranceCell.Y, ColumnCount)], BoundarySideToWallDirection(ResolvedEntranceSide)) = false;
	GetWall(Cells[GetCellIndex(ExitCell.X, ExitCell.Y, ColumnCount)], BoundarySideToWallDirection(ResolvedExitSide)) = false;

	const float OriginX = bCenterMazeOnActor ? -static_cast<float>(ColumnCount) * ResolvedCellSize * 0.5f : 0.0f;
	const float OriginY = bCenterMazeOnActor ? -static_cast<float>(RowCount) * ResolvedCellSize * 0.5f : 0.0f;
	const float WallCenterZ = ResolvedWallHeight * 0.5f;
	const FVector HorizontalWallSize(ResolvedCellSize + ResolvedWallThickness, ResolvedWallThickness, ResolvedWallHeight);
	const FVector VerticalWallSize(ResolvedWallThickness, ResolvedCellSize + ResolvedWallThickness, ResolvedWallHeight);

	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		for (int32 Column = 0; Column < ColumnCount; ++Column)
		{
			const FMazeCell& Cell = Cells[GetCellIndex(Column, Row, ColumnCount)];

			if (Row == 0 && HasWall(Cell, EMazeDirection::South))
			{
				AddWallInstance(
					FVector(OriginX + (static_cast<float>(Column) + 0.5f) * ResolvedCellSize, OriginY + static_cast<float>(Row) * ResolvedCellSize, WallCenterZ),
					HorizontalWallSize);
			}

			if (Column == 0 && HasWall(Cell, EMazeDirection::West))
			{
				AddWallInstance(
					FVector(OriginX + static_cast<float>(Column) * ResolvedCellSize, OriginY + (static_cast<float>(Row) + 0.5f) * ResolvedCellSize, WallCenterZ),
					VerticalWallSize);
			}

			if (HasWall(Cell, EMazeDirection::North))
			{
				AddWallInstance(
					FVector(OriginX + (static_cast<float>(Column) + 0.5f) * ResolvedCellSize, OriginY + (static_cast<float>(Row) + 1.0f) * ResolvedCellSize, WallCenterZ),
					HorizontalWallSize);
			}

			if (HasWall(Cell, EMazeDirection::East))
			{
				AddWallInstance(
					FVector(OriginX + (static_cast<float>(Column) + 1.0f) * ResolvedCellSize, OriginY + (static_cast<float>(Row) + 0.5f) * ResolvedCellSize, WallCenterZ),
					VerticalWallSize);
			}
		}
	}
}

void AMazeGeneratorActor::AddWallInstance(const FVector& LocalLocation, const FVector& DesiredSize)
{
	if (!WallInstances || !WallMesh)
	{
		return;
	}

	const FTransform InstanceTransform(
		FRotator::ZeroRotator,
		LocalLocation,
		BuildMeshScaleForSize(DesiredSize));
	WallInstances->AddInstance(InstanceTransform, false);
}

FVector AMazeGeneratorActor::BuildMeshScaleForSize(const FVector& DesiredSize) const
{
	const UStaticMesh* Mesh = WallMesh;
	if (!Mesh)
	{
		return FVector::OneVector;
	}

	const FVector MeshSize = Mesh->GetBounds().BoxExtent * 2.0f;
	return FVector(
		DesiredSize.X / FMath::Max(1.0f, MeshSize.X),
		DesiredSize.Y / FMath::Max(1.0f, MeshSize.Y),
		DesiredSize.Z / FMath::Max(1.0f, MeshSize.Z));
}
