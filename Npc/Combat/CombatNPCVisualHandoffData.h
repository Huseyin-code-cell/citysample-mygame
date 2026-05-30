#pragma once

#include "CoreMinimal.h"
#include "Crowd/CrowdCharacterDefinition.h"
#include "GroomAssetPhysics.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"
#include "CombatNPCVisualHandoffData.generated.h"

class AActor;
class UCrowdCharacterDataAsset;
class UIKRetargeter;
class UAnimInstance;
class UGroomAsset;
class UGroomBindingAsset;
class UMaterialInterface;
class UNPCOutfitSetDataAsset;
class UNPCVisualProfileDataAsset;
class UPhysicsAsset;
class USkeletalMesh;
class UStaticMesh;

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCombatNPCSkeletalVisualHandoff
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName SourceComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachParentComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AnimationSourceComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName LeaderPoseComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TSubclassOf<UAnimInstance> AnimClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UIKRetargeter> IKRetargeterAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	int32 ForcedLOD = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bSyncAttachParentLOD = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bDisablePostProcessBlueprint = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bCastShadow = true;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCombatNPCStaticVisualHandoff
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName SourceComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachParentComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bCastShadow = true;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCombatNPCGroomVisualHandoff
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName SourceComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachParentComponentName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FName AttachSocketName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UGroomAsset> GroomAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UGroomBindingAsset> GroomBindingAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UPhysicsAsset> PhysicsAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FHairSimulationSettings SimulationSettings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bUseCards = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bCastShadow = true;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCombatNPCVisualHandoffData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FTransform WorldTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FVector SourceVelocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	ENPCVisualMode VisualMode = ENPCVisualMode::CrowdRandom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UNPCOutfitSetDataAsset> OutfitSet = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FNPCResolvedOutfit ResolvedOutfit;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bHasResolvedOutfit = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bOutfitPreservedByIdentity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deprecated", meta = (DeprecatedProperty, DeprecationMessage = "Use VisualMode + OutfitSet + ResolvedOutfit."))
	TObjectPtr<UNPCVisualProfileDataAsset> VisualProfile = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TObjectPtr<UCrowdCharacterDataAsset> CrowdCharacterData = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	int32 AppearanceSeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FCrowdCharacterOptions CrowdWardrobeOptions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	FCrowdCharacterDefinition CrowdWardrobeDefinition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<FCombatNPCSkeletalVisualHandoff> SkeletalVisuals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<FCombatNPCStaticVisualHandoff> StaticVisuals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	TArray<FCombatNPCGroomVisualHandoff> GroomVisuals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bHasCrowdWardrobeOptions = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bHasCrowdWardrobeDefinition = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Visual Handoff")
	bool bHideSourceActorAfterApply = true;

	bool HasVisualComponentSnapshots() const
	{
		return SkeletalVisuals.Num() > 0 || StaticVisuals.Num() > 0 || GroomVisuals.Num() > 0;
	}
};
