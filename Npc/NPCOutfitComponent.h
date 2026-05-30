#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MyGame/Npc/NPCOutfitSetDataAsset.h"

#include "NPCOutfitComponent.generated.h"

class UPrimitiveComponent;
class USceneComponent;
class UMeshComponent;
class USkinnedMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UGroomComponent;

UCLASS(ClassGroup = (NPC), meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UNPCOutfitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNPCOutfitComponent();

	UFUNCTION(BlueprintCallable, Category = "NPC|Outfit")
	bool ApplyOutfitSet(
		UNPCOutfitSetDataAsset* OutfitSet,
		int32 Seed,
		USkeletalMeshComponent* DriverMesh,
		USceneComponent* AttachParent = nullptr,
		FName AuditContext = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "NPC|Outfit")
	bool ApplyResolvedOutfit(
		UNPCOutfitSetDataAsset* OutfitSet,
		const FNPCResolvedOutfit& ResolvedOutfit,
		int32 Seed,
		USkeletalMeshComponent* DriverMesh,
		USceneComponent* AttachParent = nullptr,
		FName AuditContext = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "NPC|Outfit")
	void ClearOutfit();

	UFUNCTION(BlueprintCallable, Category = "NPC|Outfit")
	void SetOutfitVisible(bool bNewVisible);

	void SetOutfitCastShadow(bool bCastShadow);
	void ApplySkeletalPerformanceDefaults(bool bUseUpdateRateOptimization, bool bOnlyTickPoseWhenRendered);
	void SetForceAlwaysRefreshPose(bool bEnable);
	void BindSkeletalSlotsToLeaderPose(USkinnedMeshComponent* LeaderPoseComponent);
	int32 StartOutfitDeathRagdoll(USkeletalMeshComponent* PoseSourceComponent, const FVector& InheritedVelocity);
	void CollectPrimitiveComponents(TArray<UPrimitiveComponent*>& OutComponents) const;
	bool OwnsComponent(const UActorComponent* Component) const;
	bool OwnsMeshComponent(const UMeshComponent* MeshComponent) const;

	bool IsOutfitApplied() const { return bOutfitApplied; }
	UNPCOutfitSetDataAsset* GetLastOutfitSet() const { return LastOutfitSet.Get(); }
	const FNPCResolvedOutfit& GetLastResolvedOutfit() const { return LastResolvedOutfit; }
	int32 GetLastSeed() const { return LastSeed; }

	static void AppendAuditLog(const UObject* WorldContextObject, const FString& Message);

private:
	USkeletalMeshComponent* CreateSkeletalSlotComponent(
		const TCHAR* SlotName,
		const FNPCResolvedOutfitSkeletalSlot& ResolvedSlot,
		USkeletalMeshComponent* DriverMesh,
		USkeletalMeshComponent* BaseMesh,
		USceneComponent* AttachParent,
		TArray<FString>& AppliedSlots,
		TArray<FString>& Warnings);

	UStaticMeshComponent* CreateStaticSlotComponent(
		const TCHAR* SlotName,
		const FNPCResolvedOutfitStaticSlot& ResolvedSlot,
		USceneComponent* AttachParent,
		TArray<FString>& AppliedSlots,
		TArray<FString>& Warnings);

	UGroomComponent* CreateGroomSlotComponent(
		const TCHAR* SlotName,
		const FNPCResolvedOutfitGroomSlot& ResolvedSlot,
		USceneComponent* AttachParent,
		TArray<FString>& AppliedSlots,
		TArray<FString>& Warnings);

	void TrackSkeletalComponent(USkeletalMeshComponent* MeshComponent);
	void TrackStaticComponent(UStaticMeshComponent* MeshComponent);
	void TrackGroomComponent(UGroomComponent* GroomComponent);
	void LogApplyResult(
		UNPCOutfitSetDataAsset* OutfitSet,
		const FNPCResolvedOutfit& ResolvedOutfit,
		int32 Seed,
		FName AuditContext,
		const TArray<FString>& SkeletalSlots,
		const TArray<FString>& StaticSlots,
		const TArray<FString>& GroomSlots,
		const TArray<FString>& Warnings) const;

	UPROPERTY(Transient)
	TObjectPtr<UNPCOutfitSetDataAsset> LastOutfitSet = nullptr;

	UPROPERTY(Transient)
	FNPCResolvedOutfit LastResolvedOutfit;

	UPROPERTY(Transient)
	int32 LastSeed = 0;

	UPROPERTY(Transient)
	bool bOutfitApplied = false;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> BaseMeshComponent = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> SkeletalComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> StaticComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGroomComponent>> GroomComponents;
};
