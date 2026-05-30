#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "NPCOutfitSetDataAsset.generated.h"

class USkeletalMesh;
class UStaticMesh;
class UAnimInstance;
class UGroomAsset;
class UGroomBindingAsset;
class UPhysicsAsset;

UENUM(BlueprintType)
enum class ENPCVisualMode : uint8
{
	CrowdRandom UMETA(DisplayName = "Crowd Random"),
	OutfitSet   UMETA(DisplayName = "Outfit Set")
};

USTRUCT(BlueprintType)
struct FNPCResolvedOutfitSkeletalSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<USkeletalMesh> Mesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TSoftClassPtr<UAnimInstance> AnimClass = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TArray<FName> ComponentTags;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Animation", meta = (DisplayName = "Use Leader Pose"))
	bool bLeaderPoseFromBase = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (DisplayName = "Visible"))
	bool bVisible = true;

	bool HasMesh() const { return !Mesh.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCResolvedOutfitStaticSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<UStaticMesh> Mesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	bool HasMesh() const { return !Mesh.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCOutfitGroomOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName EntryName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<UGroomAsset> Groom = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<UGroomBindingAsset> GroomBinding = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<UPhysicsAsset> PhysicsAsset = nullptr;

	bool HasGroom() const { return !Groom.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCResolvedOutfitGroomSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<UGroomAsset> Groom = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<UGroomBindingAsset> GroomBinding = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	TSoftObjectPtr<UPhysicsAsset> PhysicsAsset = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachmentName = FName(TEXT("head"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	bool bUseCards = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (DisplayName = "Visible"))
	bool bVisible = true;

	bool HasGroom() const { return !Groom.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCOutfitHeadFaceSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<USkeletalMesh> Mesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TSoftClassPtr<UAnimInstance> AnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TArray<FName> ComponentTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation", meta = (DisplayName = "Use Leader Pose"))
	bool bLeaderPoseFromBase = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (DisplayName = "Visible"))
	bool bVisible = true;

	bool HasMesh() const { return !Mesh.IsNull(); }
	void Resolve(FNPCResolvedOutfitSkeletalSlot& OutResolvedSlot) const;
};

USTRUCT(BlueprintType)
struct FNPCOutfitHeadGroomSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	FNPCOutfitGroomOption Groom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachmentName = FName(TEXT("head"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	bool bUseCards = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (DisplayName = "Visible"))
	bool bVisible = true;

	bool HasGroom() const { return Groom.HasGroom(); }
	void Resolve(FNPCResolvedOutfitGroomSlot& OutResolvedSlot) const;
};

USTRUCT(BlueprintType)
struct FNPCOutfitHeadOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName EntryName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (ClampMin = "0"))
	int32 Weight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Face", meta = (DisplayName = "Face"))
	FNPCOutfitHeadFaceSlot Face;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot HairGroom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot EyebrowsGroom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot FuzzGroom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot EyelashesGroom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot MustacheGroom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCOutfitHeadGroomSlot BeardGroom;

	bool HasAnyAppearance() const;
	void Resolve(FNPCResolvedOutfit& OutResolvedOutfit) const;
};

USTRUCT(BlueprintType)
struct FNPCOutfitSkeletalSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<USkeletalMesh> SelectedMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TArray<TSoftObjectPtr<USkeletalMesh>> MeshPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (ClampMin = "-1"))
	int32 FixedMeshIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TSoftClassPtr<UAnimInstance> AnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation")
	TArray<FName> ComponentTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Animation", meta = (DisplayName = "Use Leader Pose"))
	bool bLeaderPoseFromBase = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (DisplayName = "Visible"))
	bool bVisible = true;

	bool HasAnyMesh() const;
	void Resolve(int32 Seed, uint32 Salt, FNPCResolvedOutfitSkeletalSlot& OutResolvedSlot) const;
};

USTRUCT(BlueprintType)
struct FNPCOutfitStaticSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TSoftObjectPtr<UStaticMesh> SelectedMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (AssetBundles = "Client"))
	TArray<TSoftObjectPtr<UStaticMesh>> MeshPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (ClampMin = "-1"))
	int32 FixedMeshIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FVector RelativeScale = FVector::OneVector;

	bool HasAnyMesh() const;
	void Resolve(int32 Seed, uint32 Salt, FNPCResolvedOutfitStaticSlot& OutResolvedSlot) const;
};

USTRUCT(BlueprintType)
struct FNPCResolvedOutfit
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName EntryName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Head")
	FName HeadOptionName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Body"))
	FNPCResolvedOutfitSkeletalSlot BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Face"))
	FNPCResolvedOutfitSkeletalSlot HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Torso"))
	FNPCResolvedOutfitSkeletalSlot TopMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Legs"))
	FNPCResolvedOutfitSkeletalSlot BottomMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Feet"))
	FNPCResolvedOutfitSkeletalSlot ShoesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal")
	FNPCResolvedOutfitSkeletalSlot GlovesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal")
	FNPCResolvedOutfitSkeletalSlot ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCResolvedOutfitStaticSlot HeadAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCResolvedOutfitStaticSlot FaceAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCResolvedOutfitStaticSlot BackAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCResolvedOutfitStaticSlot RightHandAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot HairGroom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot EyebrowsGroom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot FuzzGroom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot EyelashesGroom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot MustacheGroom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Outfit|Groom")
	FNPCResolvedOutfitGroomSlot BeardGroom;

	bool HasBaseMesh() const { return BaseMesh.HasMesh(); }
	bool HasAnyAppearance() const;
};

USTRUCT(BlueprintType)
struct FNPCOutfitEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	FName EntryName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit", meta = (ClampMin = "0"))
	int32 Weight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Body"))
	FNPCOutfitSkeletalSlot BaseMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Head")
	TArray<FNPCOutfitHeadOption> HeadOptions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Head", meta = (ClampMin = "-1"))
	int32 FixedHeadOptionIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Deprecated", meta = (DisplayName = "Deprecated Face Slot", DeprecatedProperty, DeprecationMessage = "Use HeadOptions so Face and groom bindings resolve together."))
	FNPCOutfitSkeletalSlot HeadMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Torso"))
	FNPCOutfitSkeletalSlot TopMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Legs"))
	FNPCOutfitSkeletalSlot BottomMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal", meta = (DisplayName = "Feet"))
	FNPCOutfitSkeletalSlot ShoesMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal")
	FNPCOutfitSkeletalSlot GlovesMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Skeletal")
	FNPCOutfitSkeletalSlot ChestMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCOutfitStaticSlot HeadAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCOutfitStaticSlot FaceAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCOutfitStaticSlot BackAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit|Static")
	FNPCOutfitStaticSlot RightHandAccessory;

	bool HasAnyAppearance() const;
	void Resolve(int32 Seed, FNPCResolvedOutfit& OutResolvedOutfit) const;

private:
	const FNPCOutfitHeadOption* ResolveHeadOption(int32 Seed) const;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UNPCOutfitSetDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit")
	TArray<FNPCOutfitEntry> Outfits;

	bool HasAnyOutfit() const;
	bool ResolveOutfit(int32 Seed, FNPCResolvedOutfit& OutResolvedOutfit) const;
};
