#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "NPCModularAppearanceDataAsset.generated.h"

class UAnimInstance;
class UIKRetargeter;
class USkeletalMesh;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FNPCResolvedModularSkeletalMeshSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	TSoftObjectPtr<USkeletalMesh> Mesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FName AttachSocket = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	bool bLeaderPoseFromBase = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (DisplayName = "Visible"))
	bool bShowMesh = true;

	bool HasMesh() const { return !Mesh.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCResolvedModularStaticMeshSlot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	TSoftObjectPtr<UStaticMesh> Mesh = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FName AttachSocket = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeScale = FVector::OneVector;

	bool HasMesh() const { return !Mesh.IsNull(); }
};

USTRUCT(BlueprintType)
struct FNPCResolvedModularAppearance
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot TopMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot BottomMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot ShoesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot GlovesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularSkeletalMeshSlot ChestMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularStaticMeshSlot HeadAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularStaticMeshSlot FaceAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularStaticMeshSlot BackAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	FNPCResolvedModularStaticMeshSlot RightHandAccessory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimClassOverride = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> HeadAnimClassOverride = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UIKRetargeter> IKRetargeterOverride = nullptr;
};

USTRUCT(BlueprintType)
struct FNPCModularSkeletalMeshSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TArray<TSoftObjectPtr<USkeletalMesh>> MeshPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (ClampMin = "-1"))
	int32 FixedMeshIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	bool bLeaderPoseFromBase = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (DisplayName = "Visible"))
	bool bShowMesh = true;

	bool HasAnyMesh() const;
	void Resolve(int32 Seed, uint32 Salt, FNPCResolvedModularSkeletalMeshSlot& OutResolvedSlot) const;
};

USTRUCT(BlueprintType)
struct FNPCModularStaticMeshSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TArray<TSoftObjectPtr<UStaticMesh>> MeshPool;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (ClampMin = "-1"))
	int32 FixedMeshIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FName AttachSocket = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector RelativeScale = FVector::OneVector;

	bool HasAnyMesh() const;
	void Resolve(int32 Seed, uint32 Salt, FNPCResolvedModularStaticMeshSlot& OutResolvedSlot) const;
};

// Deprecated compatibility asset for the old nested modular visual path.
// New custom outfits should be authored as UNPCOutfitSetDataAsset.
UCLASS(BlueprintType)
class CITYSAMPLE_API UNPCModularAppearanceDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot BaseMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot HeadMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot TopMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot BottomMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot ShoesMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot GlovesMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Skeletal")
	FNPCModularSkeletalMeshSlot ChestMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Static")
	FNPCModularStaticMeshSlot HeadAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Static")
	FNPCModularStaticMeshSlot FaceAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Static")
	FNPCModularStaticMeshSlot BackAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance|Static")
	FNPCModularStaticMeshSlot RightHandAccessory;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> AnimClassOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UAnimInstance> HeadAnimClassOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UIKRetargeter> IKRetargeterOverride = nullptr;

	bool HasAnyAppearance() const;
	void ResolveAppearance(int32 Seed, FNPCResolvedModularAppearance& OutResolvedAppearance) const;
};
