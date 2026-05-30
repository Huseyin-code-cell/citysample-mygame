#include "MyGame/Npc/NPCModularAppearanceDataAsset.h"

namespace
{
template <typename TObjectType>
TSoftObjectPtr<TObjectType> ResolveSoftObjectFromPool(
	const TArray<TSoftObjectPtr<TObjectType>>& MeshPool,
	const int32 FixedMeshIndex,
	const int32 Seed,
	const uint32 Salt)
{
	if (MeshPool.Num() <= 0)
	{
		return nullptr;
	}

	if (FixedMeshIndex != INDEX_NONE)
	{
		return MeshPool[FMath::Clamp(FixedMeshIndex, 0, MeshPool.Num() - 1)];
	}

	const uint32 ResolvedSeed = HashCombineFast(static_cast<uint32>(Seed), Salt);
	const int32 ResolvedIndex = static_cast<int32>(ResolvedSeed % static_cast<uint32>(MeshPool.Num()));
	return MeshPool[ResolvedIndex];
}
}

bool FNPCModularSkeletalMeshSlot::HasAnyMesh() const
{
	return MeshPool.Num() > 0;
}

void FNPCModularSkeletalMeshSlot::Resolve(
	const int32 Seed,
	const uint32 Salt,
	FNPCResolvedModularSkeletalMeshSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Mesh = ResolveSoftObjectFromPool(MeshPool, FixedMeshIndex, Seed, Salt);
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
	OutResolvedSlot.bLeaderPoseFromBase = bLeaderPoseFromBase;
	OutResolvedSlot.bShowMesh = bShowMesh;
}

bool FNPCModularStaticMeshSlot::HasAnyMesh() const
{
	return MeshPool.Num() > 0;
}

void FNPCModularStaticMeshSlot::Resolve(
	const int32 Seed,
	const uint32 Salt,
	FNPCResolvedModularStaticMeshSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Mesh = ResolveSoftObjectFromPool(MeshPool, FixedMeshIndex, Seed, Salt);
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
}

bool UNPCModularAppearanceDataAsset::HasAnyAppearance() const
{
	return BaseMesh.HasAnyMesh() ||
		HeadMesh.HasAnyMesh() ||
		TopMesh.HasAnyMesh() ||
		BottomMesh.HasAnyMesh() ||
		ShoesMesh.HasAnyMesh() ||
		GlovesMesh.HasAnyMesh() ||
		ChestMesh.HasAnyMesh() ||
		HeadAccessory.HasAnyMesh() ||
		FaceAccessory.HasAnyMesh() ||
		BackAccessory.HasAnyMesh() ||
		RightHandAccessory.HasAnyMesh();
}

void UNPCModularAppearanceDataAsset::ResolveAppearance(
	const int32 Seed,
	FNPCResolvedModularAppearance& OutResolvedAppearance) const
{
	OutResolvedAppearance = FNPCResolvedModularAppearance();

	BaseMesh.Resolve(Seed, 0x0BACE001u, OutResolvedAppearance.BaseMesh);
	HeadMesh.Resolve(Seed, 0x0BACE002u, OutResolvedAppearance.HeadMesh);
	TopMesh.Resolve(Seed, 0x0BACE003u, OutResolvedAppearance.TopMesh);
	BottomMesh.Resolve(Seed, 0x0BACE004u, OutResolvedAppearance.BottomMesh);
	ShoesMesh.Resolve(Seed, 0x0BACE005u, OutResolvedAppearance.ShoesMesh);
	GlovesMesh.Resolve(Seed, 0x0BACE006u, OutResolvedAppearance.GlovesMesh);
	ChestMesh.Resolve(Seed, 0x0BACE007u, OutResolvedAppearance.ChestMesh);
	HeadAccessory.Resolve(Seed, 0x0BACE101u, OutResolvedAppearance.HeadAccessory);
	FaceAccessory.Resolve(Seed, 0x0BACE102u, OutResolvedAppearance.FaceAccessory);
	BackAccessory.Resolve(Seed, 0x0BACE103u, OutResolvedAppearance.BackAccessory);
	RightHandAccessory.Resolve(Seed, 0x0BACE104u, OutResolvedAppearance.RightHandAccessory);
	OutResolvedAppearance.AnimClassOverride = AnimClassOverride;
	OutResolvedAppearance.HeadAnimClassOverride = HeadAnimClassOverride;
	OutResolvedAppearance.IKRetargeterOverride = IKRetargeterOverride;
}
