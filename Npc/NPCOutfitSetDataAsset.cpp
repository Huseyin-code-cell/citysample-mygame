#include "MyGame/Npc/NPCOutfitSetDataAsset.h"

namespace
{
template <typename TObjectType>
TSoftObjectPtr<TObjectType> ResolveSoftObjectFromSlot(
	const TSoftObjectPtr<TObjectType>& SelectedMesh,
	const TArray<TSoftObjectPtr<TObjectType>>& MeshPool,
	const int32 FixedMeshIndex,
	const int32 Seed,
	const uint32 Salt)
{
	if (!SelectedMesh.IsNull())
	{
		return SelectedMesh;
	}

	if (MeshPool.IsEmpty())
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

bool FNPCOutfitSkeletalSlot::HasAnyMesh() const
{
	return !SelectedMesh.IsNull() || !MeshPool.IsEmpty();
}

void FNPCOutfitSkeletalSlot::Resolve(
	const int32 Seed,
	const uint32 Salt,
	FNPCResolvedOutfitSkeletalSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Mesh = ResolveSoftObjectFromSlot(SelectedMesh, MeshPool, FixedMeshIndex, Seed, Salt);
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
	OutResolvedSlot.AnimClass = AnimClass;
	OutResolvedSlot.ComponentTags = ComponentTags;
	OutResolvedSlot.bLeaderPoseFromBase = bLeaderPoseFromBase;
	OutResolvedSlot.bVisible = bVisible;
}

bool FNPCOutfitStaticSlot::HasAnyMesh() const
{
	return !SelectedMesh.IsNull() || !MeshPool.IsEmpty();
}

void FNPCOutfitStaticSlot::Resolve(
	const int32 Seed,
	const uint32 Salt,
	FNPCResolvedOutfitStaticSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Mesh = ResolveSoftObjectFromSlot(SelectedMesh, MeshPool, FixedMeshIndex, Seed, Salt);
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
}

void FNPCOutfitHeadFaceSlot::Resolve(FNPCResolvedOutfitSkeletalSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Mesh = Mesh;
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
	OutResolvedSlot.AnimClass = AnimClass;
	OutResolvedSlot.ComponentTags = ComponentTags;
	OutResolvedSlot.bLeaderPoseFromBase = bLeaderPoseFromBase;
	OutResolvedSlot.bVisible = bVisible;
}

void FNPCOutfitHeadGroomSlot::Resolve(FNPCResolvedOutfitGroomSlot& OutResolvedSlot) const
{
	OutResolvedSlot.Groom = Groom.Groom;
	OutResolvedSlot.GroomBinding = Groom.GroomBinding;
	OutResolvedSlot.PhysicsAsset = Groom.PhysicsAsset;
	OutResolvedSlot.AttachSocket = AttachSocket;
	OutResolvedSlot.AttachmentName = AttachmentName;
	OutResolvedSlot.RelativeLocation = RelativeLocation;
	OutResolvedSlot.RelativeRotation = RelativeRotation;
	OutResolvedSlot.RelativeScale = RelativeScale;
	OutResolvedSlot.bUseCards = bUseCards;
	OutResolvedSlot.bVisible = bVisible;
}

bool FNPCOutfitHeadOption::HasAnyAppearance() const
{
	return Face.HasMesh() ||
		HairGroom.HasGroom() ||
		EyebrowsGroom.HasGroom() ||
		FuzzGroom.HasGroom() ||
		EyelashesGroom.HasGroom() ||
		MustacheGroom.HasGroom() ||
		BeardGroom.HasGroom();
}

void FNPCOutfitHeadOption::Resolve(FNPCResolvedOutfit& OutResolvedOutfit) const
{
	OutResolvedOutfit.HeadOptionName = EntryName;
	Face.Resolve(OutResolvedOutfit.HeadMesh);
	HairGroom.Resolve(OutResolvedOutfit.HairGroom);
	EyebrowsGroom.Resolve(OutResolvedOutfit.EyebrowsGroom);
	FuzzGroom.Resolve(OutResolvedOutfit.FuzzGroom);
	EyelashesGroom.Resolve(OutResolvedOutfit.EyelashesGroom);
	MustacheGroom.Resolve(OutResolvedOutfit.MustacheGroom);
	BeardGroom.Resolve(OutResolvedOutfit.BeardGroom);
}

bool FNPCResolvedOutfit::HasAnyAppearance() const
{
	return BaseMesh.HasMesh() ||
		HeadMesh.HasMesh() ||
		TopMesh.HasMesh() ||
		BottomMesh.HasMesh() ||
		ShoesMesh.HasMesh() ||
		GlovesMesh.HasMesh() ||
		ChestMesh.HasMesh() ||
		HeadAccessory.HasMesh() ||
		FaceAccessory.HasMesh() ||
		BackAccessory.HasMesh() ||
		RightHandAccessory.HasMesh() ||
		HairGroom.HasGroom() ||
		EyebrowsGroom.HasGroom() ||
		FuzzGroom.HasGroom() ||
		EyelashesGroom.HasGroom() ||
		MustacheGroom.HasGroom() ||
		BeardGroom.HasGroom();
}

bool FNPCOutfitEntry::HasAnyAppearance() const
{
	return BaseMesh.HasAnyMesh() ||
		ResolveHeadOption(0) != nullptr ||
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

void FNPCOutfitEntry::Resolve(const int32 Seed, FNPCResolvedOutfit& OutResolvedOutfit) const
{
	OutResolvedOutfit = FNPCResolvedOutfit();
	OutResolvedOutfit.EntryName = EntryName;

	BaseMesh.Resolve(Seed, 0x0F170001u, OutResolvedOutfit.BaseMesh);
	if (const FNPCOutfitHeadOption* HeadOption = ResolveHeadOption(Seed))
	{
		HeadOption->Resolve(OutResolvedOutfit);
	}
	else
	{
		HeadMesh.Resolve(Seed, 0x0F170002u, OutResolvedOutfit.HeadMesh);
	}
	TopMesh.Resolve(Seed, 0x0F170003u, OutResolvedOutfit.TopMesh);
	BottomMesh.Resolve(Seed, 0x0F170004u, OutResolvedOutfit.BottomMesh);
	ShoesMesh.Resolve(Seed, 0x0F170005u, OutResolvedOutfit.ShoesMesh);
	GlovesMesh.Resolve(Seed, 0x0F170006u, OutResolvedOutfit.GlovesMesh);
	ChestMesh.Resolve(Seed, 0x0F170007u, OutResolvedOutfit.ChestMesh);
	HeadAccessory.Resolve(Seed, 0x0F171001u, OutResolvedOutfit.HeadAccessory);
	FaceAccessory.Resolve(Seed, 0x0F171002u, OutResolvedOutfit.FaceAccessory);
	BackAccessory.Resolve(Seed, 0x0F171003u, OutResolvedOutfit.BackAccessory);
	RightHandAccessory.Resolve(Seed, 0x0F171004u, OutResolvedOutfit.RightHandAccessory);
}

const FNPCOutfitHeadOption* FNPCOutfitEntry::ResolveHeadOption(const int32 Seed) const
{
	if (HeadOptions.IsEmpty())
	{
		return nullptr;
	}

	if (FixedHeadOptionIndex != INDEX_NONE)
	{
		return &HeadOptions[FMath::Clamp(FixedHeadOptionIndex, 0, HeadOptions.Num() - 1)];
	}

	int32 TotalWeight = 0;
	for (const FNPCOutfitHeadOption& HeadOption : HeadOptions)
	{
		if (HeadOption.HasAnyAppearance())
		{
			TotalWeight += FMath::Max(0, HeadOption.Weight);
		}
	}

	if (TotalWeight <= 0)
	{
		return nullptr;
	}

	const uint32 ResolvedSeed = HashCombineFast(static_cast<uint32>(Seed), 0x0F172000u);
	const int32 RandomValue = static_cast<int32>(ResolvedSeed % static_cast<uint32>(TotalWeight));

	int32 Threshold = 0;
	for (const FNPCOutfitHeadOption& HeadOption : HeadOptions)
	{
		if (!HeadOption.HasAnyAppearance())
		{
			continue;
		}

		Threshold += FMath::Max(0, HeadOption.Weight);
		if (RandomValue < Threshold)
		{
			return &HeadOption;
		}
	}

	return nullptr;
}

bool UNPCOutfitSetDataAsset::HasAnyOutfit() const
{
	for (const FNPCOutfitEntry& Outfit : Outfits)
	{
		if (Outfit.Weight > 0 && Outfit.HasAnyAppearance())
		{
			return true;
		}
	}

	return false;
}

bool UNPCOutfitSetDataAsset::ResolveOutfit(const int32 Seed, FNPCResolvedOutfit& OutResolvedOutfit) const
{
	OutResolvedOutfit = FNPCResolvedOutfit();

	int32 TotalWeight = 0;
	for (const FNPCOutfitEntry& Outfit : Outfits)
	{
		if (!Outfit.HasAnyAppearance())
		{
			continue;
		}

		TotalWeight += FMath::Max(0, Outfit.Weight);
	}

	if (TotalWeight <= 0)
	{
		return false;
	}

	const int32 RandomValue = static_cast<int32>(static_cast<uint32>(Seed) % static_cast<uint32>(TotalWeight));

	int32 Threshold = 0;
	for (const FNPCOutfitEntry& Outfit : Outfits)
	{
		if (!Outfit.HasAnyAppearance())
		{
			continue;
		}

		Threshold += FMath::Max(0, Outfit.Weight);
		if (RandomValue < Threshold)
		{
			Outfit.Resolve(Seed, OutResolvedOutfit);
			return true;
		}
	}

	return false;
}
