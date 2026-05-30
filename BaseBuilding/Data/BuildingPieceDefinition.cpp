#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"

namespace
{
	constexpr float BasicCubeHalfExtent = 50.0f;

	void AddSnapSocket(
		TArray<FBaseBuildingSnapSocket>& OutSockets,
		const FName SocketId,
		const EBaseBuildingSnapSocketType SocketType,
		const FVector& LocalLocation,
		const float LocalYawDegrees,
		const bool bCanBeSource,
		const bool bCanBeTarget,
		const TArray<EBaseBuildingSnapSocketType>& CompatibleTargetTypes)
	{
		FBaseBuildingSnapSocket& Socket = OutSockets.AddDefaulted_GetRef();
		Socket.SocketId = SocketId;
		Socket.SocketType = SocketType;
		Socket.RelativeTransform = FTransform(FRotator(0.0f, LocalYawDegrees, 0.0f), LocalLocation, FVector::OneVector);
		Socket.bCanBeSource = bCanBeSource;
		Socket.bCanBeTarget = bCanBeTarget;
		Socket.CompatibleTargetTypes = CompatibleTargetTypes;
	}
}

FPrimaryAssetId UBuildingPieceDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(TEXT("YapiParcasi"), GetFName());
}

FName UBuildingPieceDefinition::GetPieceId() const
{
	return PieceId;
}

void UBuildingPieceDefinition::BuildDefaultSnapSockets(TArray<FBaseBuildingSnapSocket>& OutSockets) const
{
	OutSockets.Reset();

	const float TileHalf = FMath::Max(25.0f, GridSize) * 0.5f;
	const float HalfY = FMath::Max(1.0f, BasicCubeHalfExtent * FMath::Abs(PieceScale.Y));
	const float HalfZ = FMath::Max(1.0f, BasicCubeHalfExtent * FMath::Abs(PieceScale.Z));
	const TArray<EBaseBuildingSnapSocketType> FoundationEdgeTargets = { EBaseBuildingSnapSocketType::FoundationEdge };
	const TArray<EBaseBuildingSnapSocketType> WallSideTargets = { EBaseBuildingSnapSocketType::WallSide };
	const TArray<EBaseBuildingSnapSocketType> RoofTargets =
	{
		EBaseBuildingSnapSocketType::WallTop,
		EBaseBuildingSnapSocketType::FoundationTop
	};

	switch (Category)
	{
	case EBaseBuildingPieceCategory::Foundation:
		AddSnapSocket(
			OutSockets,
			TEXT("Kenar_PX"),
			EBaseBuildingSnapSocketType::FoundationEdge,
			FVector(TileHalf, 0.0f, HalfZ),
			0.0f,
			true,
			true,
			FoundationEdgeTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Kenar_NX"),
			EBaseBuildingSnapSocketType::FoundationEdge,
			FVector(-TileHalf, 0.0f, HalfZ),
			180.0f,
			true,
			true,
			FoundationEdgeTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Kenar_PY"),
			EBaseBuildingSnapSocketType::FoundationEdge,
			FVector(0.0f, TileHalf, HalfZ),
			90.0f,
			true,
			true,
			FoundationEdgeTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Kenar_NY"),
			EBaseBuildingSnapSocketType::FoundationEdge,
			FVector(0.0f, -TileHalf, HalfZ),
			270.0f,
			true,
			true,
			FoundationEdgeTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Ust"),
			EBaseBuildingSnapSocketType::FoundationTop,
			FVector(0.0f, 0.0f, HalfZ),
			0.0f,
			false,
			true,
			TArray<EBaseBuildingSnapSocketType>());
		break;

	case EBaseBuildingPieceCategory::Wall:
		AddSnapSocket(
			OutSockets,
			TEXT("Alt"),
			EBaseBuildingSnapSocketType::WallBottom,
			FVector(0.0f, -HalfY, -HalfZ),
			270.0f,
			true,
			false,
			FoundationEdgeTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Yan_PX"),
			EBaseBuildingSnapSocketType::WallSide,
			FVector(TileHalf, 0.0f, -HalfZ),
			0.0f,
			true,
			true,
			WallSideTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Yan_NX"),
			EBaseBuildingSnapSocketType::WallSide,
			FVector(-TileHalf, 0.0f, -HalfZ),
			180.0f,
			true,
			true,
			WallSideTargets);
		AddSnapSocket(
			OutSockets,
			TEXT("Ust_Cati"),
			EBaseBuildingSnapSocketType::WallTop,
			FVector(0.0f, -(TileHalf + HalfY), HalfZ),
			0.0f,
			false,
			true,
			TArray<EBaseBuildingSnapSocketType>());
		break;

	case EBaseBuildingPieceCategory::Roof:
		AddSnapSocket(
			OutSockets,
			TEXT("Alt"),
			EBaseBuildingSnapSocketType::RoofBottom,
			FVector(0.0f, 0.0f, -HalfZ),
			0.0f,
			true,
			false,
			RoofTargets);
		break;

	default:
		break;
	}
}

void UBuildingPieceDefinition::GetEffectiveSnapSockets(TArray<FBaseBuildingSnapSocket>& OutSockets) const
{
	if (SnapSockets.Num() > 0)
	{
		OutSockets = SnapSockets;
		return;
	}

	BuildDefaultSnapSockets(OutSockets);
}
