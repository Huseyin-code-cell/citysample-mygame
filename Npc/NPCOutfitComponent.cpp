#include "MyGame/Npc/NPCOutfitComponent.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/PhysicsAsset.h"

namespace
{
FString FormatComponentTags(const TArray<FName>& ComponentTags)
{
	if (ComponentTags.IsEmpty())
	{
		return TEXT("None");
	}

	TArray<FString> TagNames;
	TagNames.Reserve(ComponentTags.Num());
	for (const FName& ComponentTag : ComponentTags)
	{
		TagNames.Add(ComponentTag.ToString());
	}
	return FString::Join(TagNames, TEXT(","));
}

FString FormatOutfitBool(const bool bValue)
{
	return bValue ? TEXT("1") : TEXT("0");
}

FString FormatOutfitSkeletalDebugState(const USkeletalMeshComponent* MeshComponent)
{
	if (!MeshComponent)
	{
		return TEXT("component=None");
	}

	const USkeletalMesh* SkeletalMesh = MeshComponent->GetSkeletalMeshAsset();
	const UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance();
	return FString(TEXT("component=")) + GetNameSafe(MeshComponent) +
		TEXT(" mesh=") + GetNameSafe(SkeletalMesh) +
		TEXT(" animClass=") + GetNameSafe(AnimInstance ? AnimInstance->GetClass() : nullptr) +
		TEXT(" animInstance=") + GetNameSafe(AnimInstance) +
		TEXT(" leader=") + GetNameSafe(MeshComponent->LeaderPoseComponent.Get()) +
		TEXT(" visible=") + FormatOutfitBool(MeshComponent->IsVisible()) +
		TEXT(" tick=") + FormatOutfitBool(MeshComponent->IsComponentTickEnabled()) +
		TEXT(" collision=") + FString::FromInt(static_cast<int32>(MeshComponent->GetCollisionEnabled())) +
		TEXT(" simPhysics=") + FormatOutfitBool(MeshComponent->IsSimulatingPhysics()) +
		TEXT(" updateRateOpt=") + FormatOutfitBool(MeshComponent->bEnableUpdateRateOptimizations);
}

void AppendPoliceDismountDeathVisualLog(const UObject* WorldContextObject, const FString& Message)
{
#if !UE_BUILD_SHIPPING
	const FString LogDir = FPaths::ProjectSavedDir() / TEXT("AI");
	IFileManager::Get().MakeDirectory(*LogDir, true);

	const AActor* OwnerActor = WorldContextObject ? WorldContextObject->GetTypedOuter<AActor>() : nullptr;
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const FString Line = FString::Printf(
		TEXT("[%s] worldTime=%.3f actor=%s %s%s"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		World ? World->GetTimeSeconds() : 0.0f,
		*GetNameSafe(OwnerActor),
		*Message,
		LINE_TERMINATOR);

	const FString DeathVisualLogFilePath = LogDir / TEXT("PoliceDismountDeathVisual.log");
	FFileHelper::SaveStringToFile(
		Line,
		*DeathVisualLogFilePath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(),
		FILEWRITE_Append);
#else
	(void)WorldContextObject;
	(void)Message;
#endif
}
}

UNPCOutfitComponent::UNPCOutfitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UNPCOutfitComponent::ApplyOutfitSet(
	UNPCOutfitSetDataAsset* OutfitSet,
	const int32 Seed,
	USkeletalMeshComponent* DriverMesh,
	USceneComponent* AttachParent,
	const FName AuditContext)
{
	if (!OutfitSet)
	{
		AppendAuditLog(this, FString::Printf(TEXT("mode=OutfitSet seed=%d result=failed reason=MissingOutfitSet"), Seed));
		ClearOutfit();
		return false;
	}

	FNPCResolvedOutfit ResolvedOutfit;
	if (!OutfitSet->ResolveOutfit(Seed, ResolvedOutfit))
	{
		AppendAuditLog(
			this,
			FString::Printf(
				TEXT("mode=OutfitSet outfitSet=%s seed=%d result=failed reason=NoWeightedOutfit"),
				*OutfitSet->GetPathName(),
				Seed));
		ClearOutfit();
		return false;
	}

	return ApplyResolvedOutfit(OutfitSet, ResolvedOutfit, Seed, DriverMesh, AttachParent, AuditContext);
}

bool UNPCOutfitComponent::ApplyResolvedOutfit(
	UNPCOutfitSetDataAsset* OutfitSet,
	const FNPCResolvedOutfit& ResolvedOutfit,
	const int32 Seed,
	USkeletalMeshComponent* DriverMesh,
	USceneComponent* AttachParent,
	const FName AuditContext)
{
	ClearOutfit();

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !DriverMesh)
	{
		AppendAuditLog(
			this,
			FString::Printf(
				TEXT("mode=OutfitSet seed=%d result=failed reason=%s"),
				Seed,
				OwnerActor ? TEXT("MissingDriverMesh") : TEXT("MissingOwner")));
		return false;
	}

	USceneComponent* RootAttachParent = AttachParent ? AttachParent : DriverMesh;
	if (!RootAttachParent)
	{
		RootAttachParent = OwnerActor->GetRootComponent();
	}

	if (!RootAttachParent)
	{
		AppendAuditLog(this, FString::Printf(TEXT("mode=OutfitSet seed=%d result=failed reason=MissingAttachParent"), Seed));
		return false;
	}

	TArray<FString> AppliedSkeletalSlots;
	TArray<FString> AppliedStaticSlots;
	TArray<FString> AppliedGroomSlots;
	TArray<FString> Warnings;

	BaseMeshComponent = CreateSkeletalSlotComponent(
		TEXT("Body"),
		ResolvedOutfit.BaseMesh,
		DriverMesh,
		nullptr,
		RootAttachParent,
		AppliedSkeletalSlots,
		Warnings);

	USkeletalMeshComponent* LeaderBaseMesh = BaseMeshComponent.Get();
	USceneComponent* OutfitAttachParent = LeaderBaseMesh ? LeaderBaseMesh : RootAttachParent;

	USkeletalMeshComponent* FaceMeshComponent = CreateSkeletalSlotComponent(TEXT("Face"), ResolvedOutfit.HeadMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);
	CreateSkeletalSlotComponent(TEXT("Torso"), ResolvedOutfit.TopMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);
	CreateSkeletalSlotComponent(TEXT("Legs"), ResolvedOutfit.BottomMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);
	CreateSkeletalSlotComponent(TEXT("Feet"), ResolvedOutfit.ShoesMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);
	CreateSkeletalSlotComponent(TEXT("Gloves"), ResolvedOutfit.GlovesMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);
	CreateSkeletalSlotComponent(TEXT("Chest"), ResolvedOutfit.ChestMesh, DriverMesh, LeaderBaseMesh, OutfitAttachParent, AppliedSkeletalSlots, Warnings);

	USceneComponent* GroomAttachParent = FaceMeshComponent ? FaceMeshComponent : OutfitAttachParent;
	CreateGroomSlotComponent(TEXT("Hair"), ResolvedOutfit.HairGroom, GroomAttachParent, AppliedGroomSlots, Warnings);
	CreateGroomSlotComponent(TEXT("Eyebrows"), ResolvedOutfit.EyebrowsGroom, GroomAttachParent, AppliedGroomSlots, Warnings);
	CreateGroomSlotComponent(TEXT("Fuzz"), ResolvedOutfit.FuzzGroom, GroomAttachParent, AppliedGroomSlots, Warnings);
	CreateGroomSlotComponent(TEXT("Eyelashes"), ResolvedOutfit.EyelashesGroom, GroomAttachParent, AppliedGroomSlots, Warnings);
	CreateGroomSlotComponent(TEXT("Mustache"), ResolvedOutfit.MustacheGroom, GroomAttachParent, AppliedGroomSlots, Warnings);
	CreateGroomSlotComponent(TEXT("Beard"), ResolvedOutfit.BeardGroom, GroomAttachParent, AppliedGroomSlots, Warnings);

	CreateStaticSlotComponent(TEXT("HeadAccessory"), ResolvedOutfit.HeadAccessory, OutfitAttachParent, AppliedStaticSlots, Warnings);
	CreateStaticSlotComponent(TEXT("FaceAccessory"), ResolvedOutfit.FaceAccessory, OutfitAttachParent, AppliedStaticSlots, Warnings);
	CreateStaticSlotComponent(TEXT("BackAccessory"), ResolvedOutfit.BackAccessory, OutfitAttachParent, AppliedStaticSlots, Warnings);
	CreateStaticSlotComponent(TEXT("RightHandAccessory"), ResolvedOutfit.RightHandAccessory, OutfitAttachParent, AppliedStaticSlots, Warnings);

	LastOutfitSet = OutfitSet;
	LastResolvedOutfit = ResolvedOutfit;
	LastSeed = Seed;
	bOutfitApplied = BaseMeshComponent != nullptr || !SkeletalComponents.IsEmpty() || !StaticComponents.IsEmpty() || !GroomComponents.IsEmpty();

	LogApplyResult(OutfitSet, ResolvedOutfit, Seed, AuditContext, AppliedSkeletalSlots, AppliedStaticSlots, AppliedGroomSlots, Warnings);
	return bOutfitApplied;
}

void UNPCOutfitComponent::ClearOutfit()
{
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (MeshComponent)
		{
			MeshComponent->SetLeaderPoseComponent(nullptr);
			MeshComponent->DestroyComponent();
		}
	}
	SkeletalComponents.Reset();
	BaseMeshComponent = nullptr;

	for (UStaticMeshComponent* MeshComponent : StaticComponents)
	{
		if (MeshComponent)
		{
			MeshComponent->DestroyComponent();
		}
	}
	StaticComponents.Reset();

	for (UGroomComponent* GroomComponent : GroomComponents)
	{
		if (GroomComponent)
		{
			GroomComponent->SetGroomAsset(nullptr, nullptr);
			GroomComponent->DestroyComponent();
		}
	}
	GroomComponents.Reset();

	bOutfitApplied = false;
	LastOutfitSet = nullptr;
	LastResolvedOutfit = FNPCResolvedOutfit();
	LastSeed = 0;
}

void UNPCOutfitComponent::SetOutfitVisible(const bool bNewVisible)
{
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (!MeshComponent)
		{
			continue;
		}

		const bool bShowComponent = bNewVisible && MeshComponent->GetSkeletalMeshAsset() != nullptr;
		MeshComponent->SetVisibility(bShowComponent, true);
		MeshComponent->SetHiddenInGame(!bShowComponent, true);
	}

	for (UStaticMeshComponent* MeshComponent : StaticComponents)
	{
		if (!MeshComponent)
		{
			continue;
		}

		const bool bShowComponent = bNewVisible && MeshComponent->GetStaticMesh() != nullptr;
		MeshComponent->SetVisibility(bShowComponent, true);
		MeshComponent->SetHiddenInGame(!bShowComponent, true);
	}

	for (UGroomComponent* GroomComponent : GroomComponents)
	{
		if (!GroomComponent)
		{
			continue;
		}

		const bool bShowComponent = bNewVisible && GroomComponent->GroomAsset != nullptr;
		GroomComponent->SetVisibility(bShowComponent, true);
		GroomComponent->SetHiddenInGame(!bShowComponent, true);
	}
}

void UNPCOutfitComponent::SetOutfitCastShadow(const bool bCastShadow)
{
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (MeshComponent && MeshComponent->CastShadow != bCastShadow)
		{
			MeshComponent->SetCastShadow(bCastShadow);
		}
	}

	for (UStaticMeshComponent* MeshComponent : StaticComponents)
	{
		if (MeshComponent && MeshComponent->CastShadow != bCastShadow)
		{
			MeshComponent->SetCastShadow(bCastShadow);
		}
	}

	for (UGroomComponent* GroomComponent : GroomComponents)
	{
		if (GroomComponent && GroomComponent->CastShadow != bCastShadow)
		{
			GroomComponent->SetCastShadow(bCastShadow);
		}
	}
}

void UNPCOutfitComponent::ApplySkeletalPerformanceDefaults(
	const bool bUseUpdateRateOptimization,
	const bool bOnlyTickPoseWhenRendered)
{
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (!MeshComponent)
		{
			continue;
		}

		MeshComponent->bEnableUpdateRateOptimizations = bUseUpdateRateOptimization;
		MeshComponent->VisibilityBasedAnimTickOption = bOnlyTickPoseWhenRendered
			? EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered
			: EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	}
}

void UNPCOutfitComponent::SetForceAlwaysRefreshPose(const bool bEnable)
{
	const ETickingGroup DesiredTickGroup = bEnable ? TG_PostUpdateWork : TG_PrePhysics;
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (!MeshComponent)
		{
			continue;
		}

		MeshComponent->SetTickGroup(DesiredTickGroup);
		if (bEnable)
		{
			MeshComponent->SetComponentTickEnabled(true);
			MeshComponent->bEnableUpdateRateOptimizations = false;
			MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
	}
}

void UNPCOutfitComponent::BindSkeletalSlotsToLeaderPose(USkinnedMeshComponent* LeaderPoseComponent)
{
	if (!LeaderPoseComponent)
	{
		AppendPoliceDismountDeathVisualLog(this, TEXT("OUTFIT_DEATH_BIND_SKIPPED reason=MissingLeaderPose"));
		return;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("OUTFIT_DEATH_BIND_BEGIN leader=%s slotCount=%d"),
			*GetNameSafe(LeaderPoseComponent),
			SkeletalComponents.Num()));

	int32 BoundSlotCount = 0;
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (!MeshComponent || MeshComponent == LeaderPoseComponent)
		{
			continue;
		}

		AppendPoliceDismountDeathVisualLog(
			this,
			FString::Printf(TEXT("OUTFIT_DEATH_BIND_SLOT_BEFORE %s"), *FormatOutfitSkeletalDebugState(MeshComponent)));

		if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.0f);
		}

		MeshComponent->SetComponentTickEnabled(true);
		MeshComponent->bEnableUpdateRateOptimizations = false;
		MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		MeshComponent->SetLeaderPoseComponent(nullptr);
		MeshComponent->SetLeaderPoseComponent(LeaderPoseComponent, true);
		MeshComponent->AddTickPrerequisiteComponent(LeaderPoseComponent);
		++BoundSlotCount;

		AppendPoliceDismountDeathVisualLog(
			this,
			FString::Printf(TEXT("OUTFIT_DEATH_BIND_SLOT_AFTER %s"), *FormatOutfitSkeletalDebugState(MeshComponent)));
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("OUTFIT_DEATH_BIND_END leader=%s boundSlotCount=%d"),
			*GetNameSafe(LeaderPoseComponent),
			BoundSlotCount));
}

int32 UNPCOutfitComponent::StartOutfitDeathRagdoll(
	USkeletalMeshComponent* PoseSourceComponent,
	const FVector& InheritedVelocity)
{
	USkeletalMeshComponent* RagdollMeshComponent = BaseMeshComponent.Get();
	if (!RagdollMeshComponent)
	{
		for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
		{
			if (MeshComponent)
			{
				RagdollMeshComponent = MeshComponent;
				break;
			}
		}
	}

	if (!RagdollMeshComponent)
	{
		AppendPoliceDismountDeathVisualLog(this, TEXT("OUTFIT_DEATH_RAGDOLL_SKIPPED reason=MissingSkeletalOutfitMesh"));
		return 0;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("OUTFIT_DEATH_RAGDOLL_BEGIN poseSource=%s inheritedVelocity=%s ragdollMesh={%s} physicsAsset=%s"),
			*GetNameSafe(PoseSourceComponent),
			*InheritedVelocity.ToCompactString(),
			*FormatOutfitSkeletalDebugState(RagdollMeshComponent),
			*GetNameSafe(RagdollMeshComponent->GetPhysicsAsset())));

	if (PoseSourceComponent && PoseSourceComponent != RagdollMeshComponent)
	{
		RagdollMeshComponent->SetWorldTransform(
			PoseSourceComponent->GetComponentTransform(),
			false,
			nullptr,
			ETeleportType::TeleportPhysics);
	}

	if (UAnimInstance* AnimInstance = RagdollMeshComponent->GetAnimInstance())
	{
		AnimInstance->Montage_Stop(0.0f);
	}

	RagdollMeshComponent->SetLeaderPoseComponent(nullptr);
	RagdollMeshComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	RagdollMeshComponent->bUseAttachParentBound = false;
	RagdollMeshComponent->SetComponentTickEnabled(true);
	RagdollMeshComponent->bEnableUpdateRateOptimizations = false;
	RagdollMeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RagdollMeshComponent->SetCollisionObjectType(ECC_PhysicsBody);
	RagdollMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	RagdollMeshComponent->SetSimulatePhysics(true);

	const bool bRagdollPhysicsStarted = RagdollMeshComponent->IsSimulatingPhysics();
	if (bRagdollPhysicsStarted)
	{
		RagdollMeshComponent->SetPhysicsLinearVelocity(InheritedVelocity, false);
	}

	int32 BoundFollowerCount = 0;
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (!MeshComponent || MeshComponent == RagdollMeshComponent)
		{
			continue;
		}

		if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(0.0f);
		}

		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetComponentTickEnabled(true);
		MeshComponent->bEnableUpdateRateOptimizations = false;
		MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		MeshComponent->SetLeaderPoseComponent(nullptr);
		MeshComponent->SetLeaderPoseComponent(RagdollMeshComponent, true);
		MeshComponent->AddTickPrerequisiteComponent(RagdollMeshComponent);
		++BoundFollowerCount;
	}

	AppendPoliceDismountDeathVisualLog(
		this,
		FString::Printf(
			TEXT("OUTFIT_DEATH_RAGDOLL_END started=%s followerCount=%d ragdollMesh={%s} physicsAsset=%s"),
			bRagdollPhysicsStarted ? TEXT("1") : TEXT("0"),
			BoundFollowerCount,
			*FormatOutfitSkeletalDebugState(RagdollMeshComponent),
			*GetNameSafe(RagdollMeshComponent->GetPhysicsAsset())));

	return bRagdollPhysicsStarted ? 1 : 0;
}

void UNPCOutfitComponent::CollectPrimitiveComponents(TArray<UPrimitiveComponent*>& OutComponents) const
{
	for (USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (MeshComponent)
		{
			OutComponents.AddUnique(MeshComponent);
		}
	}

	for (UStaticMeshComponent* MeshComponent : StaticComponents)
	{
		if (MeshComponent)
		{
			OutComponents.AddUnique(MeshComponent);
		}
	}

	for (UGroomComponent* GroomComponent : GroomComponents)
	{
		if (GroomComponent)
		{
			OutComponents.AddUnique(GroomComponent);
		}
	}
}

bool UNPCOutfitComponent::OwnsComponent(const UActorComponent* Component) const
{
	if (!Component)
	{
		return false;
	}

	for (const USkeletalMeshComponent* MeshComponent : SkeletalComponents)
	{
		if (MeshComponent == Component)
		{
			return true;
		}
	}

	for (const UStaticMeshComponent* MeshComponent : StaticComponents)
	{
		if (MeshComponent == Component)
		{
			return true;
		}
	}

	for (const UGroomComponent* GroomComponent : GroomComponents)
	{
		if (GroomComponent == Component)
		{
			return true;
		}
	}

	return false;
}

bool UNPCOutfitComponent::OwnsMeshComponent(const UMeshComponent* MeshComponent) const
{
	return OwnsComponent(MeshComponent);
}

void UNPCOutfitComponent::AppendAuditLog(const UObject* WorldContextObject, const FString& Message)
{
	const FString AuditDir = FPaths::ProjectSavedDir() / TEXT("AI");
	IFileManager::Get().MakeDirectory(*AuditDir, true);

	const FString ActorName = WorldContextObject && WorldContextObject->GetTypedOuter<AActor>()
		? WorldContextObject->GetTypedOuter<AActor>()->GetName()
		: TEXT("None");
	const FString Line = FString::Printf(
		TEXT("[%s] actor=%s %s%s"),
		*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M:%S")),
		*ActorName,
		*Message,
		LINE_TERMINATOR);

	const FString AuditPath = AuditDir / TEXT("NPCOutfit_Audit.log");
	FFileHelper::SaveStringToFile(
		Line,
		*AuditPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(),
		FILEWRITE_Append);
}

USkeletalMeshComponent* UNPCOutfitComponent::CreateSkeletalSlotComponent(
	const TCHAR* SlotName,
	const FNPCResolvedOutfitSkeletalSlot& ResolvedSlot,
	USkeletalMeshComponent* DriverMesh,
	USkeletalMeshComponent* BaseMesh,
	USceneComponent* AttachParent,
	TArray<FString>& AppliedSlots,
	TArray<FString>& Warnings)
{
	if (!ResolvedSlot.HasMesh())
	{
		return nullptr;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	USkeletalMesh* ResolvedMesh = ResolvedSlot.Mesh.LoadSynchronous();
	if (!ResolvedMesh)
	{
		Warnings.Add(FString::Printf(TEXT("%s=MissingMesh"), SlotName));
		return nullptr;
	}

	UClass* ResolvedAnimClass = nullptr;
	if (!ResolvedSlot.AnimClass.IsNull())
	{
		ResolvedAnimClass = ResolvedSlot.AnimClass.LoadSynchronous();
		if (!ResolvedAnimClass)
		{
			Warnings.Add(FString::Printf(TEXT("%s=MissingAnimClass(%s)"), SlotName, *ResolvedSlot.AnimClass.ToSoftObjectPath().ToString()));
		}
		else if (ResolvedSlot.ComponentTags.IsEmpty())
		{
			Warnings.Add(FString::Printf(TEXT("%s=AnimClassWithoutComponentTags(%s)"), SlotName, *ResolvedAnimClass->GetPathName()));
		}
	}

	const FName ComponentName = MakeUniqueObjectName(
		OwnerActor,
		USkeletalMeshComponent::StaticClass(),
		FName(SlotName));
	USkeletalMeshComponent* MeshComponent = NewObject<USkeletalMeshComponent>(OwnerActor, ComponentName);
	if (!MeshComponent)
	{
		return nullptr;
	}

	MeshComponent->CreationMethod = EComponentCreationMethod::Instance;
	MeshComponent->SetupAttachment(AttachParent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetSkeletalMesh(ResolvedMesh);
	MeshComponent->ComponentTags = ResolvedSlot.ComponentTags;
	MeshComponent->SetCastShadow(true);
	MeshComponent->bUseAttachParentBound = true;
	MeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	MeshComponent->AttachToComponent(
		AttachParent,
		FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
		ResolvedSlot.AttachSocket);
	MeshComponent->SetRelativeLocation(ResolvedSlot.RelativeLocation);
	MeshComponent->SetRelativeRotation(ResolvedSlot.RelativeRotation);
	MeshComponent->SetRelativeScale3D(ResolvedSlot.RelativeScale);

	USkinnedMeshComponent* LeaderPoseComponent = nullptr;
	if (ResolvedAnimClass)
	{
		MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		MeshComponent->SetAnimInstanceClass(ResolvedAnimClass);
		if (DriverMesh)
		{
			MeshComponent->AddTickPrerequisiteComponent(DriverMesh);
		}
	}
	else if (ResolvedSlot.bLeaderPoseFromBase)
	{
		LeaderPoseComponent = BaseMesh ? BaseMesh : DriverMesh;
		const USkeletalMeshComponent* LeaderSkeletalMeshComponent = Cast<USkeletalMeshComponent>(LeaderPoseComponent);
		if (const USkeletalMesh* LeaderSkeletalMesh = LeaderSkeletalMeshComponent ? LeaderSkeletalMeshComponent->GetSkeletalMeshAsset() : nullptr)
		{
			if (LeaderSkeletalMesh->GetSkeleton() && ResolvedMesh->GetSkeleton() &&
				LeaderSkeletalMesh->GetSkeleton() != ResolvedMesh->GetSkeleton())
			{
				Warnings.Add(FString::Printf(TEXT("%s=LeaderSkeletonMismatch(%s)"), SlotName, *ResolvedMesh->GetPathName()));
			}
		}
	}

	if (!ResolvedAnimClass)
	{
		MeshComponent->SetLeaderPoseComponent(LeaderPoseComponent);
		if (LeaderPoseComponent)
		{
			MeshComponent->AddTickPrerequisiteComponent(LeaderPoseComponent);
		}
	}

	const bool bShowComponent = ResolvedSlot.bVisible && ResolvedMesh != nullptr;
	MeshComponent->SetVisibility(bShowComponent, true);
	MeshComponent->SetHiddenInGame(!bShowComponent, true);

	OwnerActor->AddInstanceComponent(MeshComponent);
	MeshComponent->RegisterComponent();

	TrackSkeletalComponent(MeshComponent);
	if (ResolvedAnimClass)
	{
		const FString TagsText = FormatComponentTags(ResolvedSlot.ComponentTags);
		AppliedSlots.Add(FString::Printf(TEXT("%s=%s,anim=%s,tags=%s"), SlotName, *ResolvedMesh->GetPathName(), *ResolvedAnimClass->GetPathName(), *TagsText));
	}
	else
	{
		AppliedSlots.Add(FString::Printf(TEXT("%s=%s"), SlotName, *ResolvedMesh->GetPathName()));
	}
	return MeshComponent;
}

UStaticMeshComponent* UNPCOutfitComponent::CreateStaticSlotComponent(
	const TCHAR* SlotName,
	const FNPCResolvedOutfitStaticSlot& ResolvedSlot,
	USceneComponent* AttachParent,
	TArray<FString>& AppliedSlots,
	TArray<FString>& Warnings)
{
	if (!ResolvedSlot.HasMesh())
	{
		return nullptr;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	UStaticMesh* ResolvedMesh = ResolvedSlot.Mesh.LoadSynchronous();
	if (!ResolvedMesh)
	{
		Warnings.Add(FString::Printf(TEXT("%s=MissingMesh"), SlotName));
		return nullptr;
	}

	const FName ComponentName = MakeUniqueObjectName(
		OwnerActor,
		UStaticMeshComponent::StaticClass(),
		FName(*FString::Printf(TEXT("NPCOutfit_%s"), SlotName)));
	UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>(OwnerActor, ComponentName);
	if (!MeshComponent)
	{
		return nullptr;
	}

	MeshComponent->CreationMethod = EComponentCreationMethod::Instance;
	MeshComponent->SetupAttachment(AttachParent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetStaticMesh(ResolvedMesh);
	MeshComponent->SetCastShadow(true);
	MeshComponent->bUseAttachParentBound = true;
	MeshComponent->AttachToComponent(
		AttachParent,
		FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
		ResolvedSlot.AttachSocket);
	MeshComponent->SetRelativeLocation(ResolvedSlot.RelativeLocation);
	MeshComponent->SetRelativeRotation(ResolvedSlot.RelativeRotation);
	MeshComponent->SetRelativeScale3D(ResolvedSlot.RelativeScale);
	MeshComponent->SetVisibility(true, true);
	MeshComponent->SetHiddenInGame(false, true);

	OwnerActor->AddInstanceComponent(MeshComponent);
	MeshComponent->RegisterComponent();

	TrackStaticComponent(MeshComponent);
	AppliedSlots.Add(FString::Printf(TEXT("%s=%s"), SlotName, *ResolvedMesh->GetPathName()));
	return MeshComponent;
}

UGroomComponent* UNPCOutfitComponent::CreateGroomSlotComponent(
	const TCHAR* SlotName,
	const FNPCResolvedOutfitGroomSlot& ResolvedSlot,
	USceneComponent* AttachParent,
	TArray<FString>& AppliedSlots,
	TArray<FString>& Warnings)
{
	if (!ResolvedSlot.HasGroom())
	{
		return nullptr;
	}

	AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return nullptr;
	}

	UGroomAsset* ResolvedGroom = ResolvedSlot.Groom.LoadSynchronous();
	if (!ResolvedGroom)
	{
		Warnings.Add(FString::Printf(TEXT("%s=MissingGroom"), SlotName));
		return nullptr;
	}

	UGroomBindingAsset* ResolvedBinding = nullptr;
	if (!ResolvedSlot.GroomBinding.IsNull())
	{
		ResolvedBinding = ResolvedSlot.GroomBinding.LoadSynchronous();
		if (!ResolvedBinding)
		{
			Warnings.Add(FString::Printf(TEXT("%s=MissingGroomBinding(%s)"), SlotName, *ResolvedSlot.GroomBinding.ToSoftObjectPath().ToString()));
		}
	}
	else
	{
		Warnings.Add(FString::Printf(TEXT("%s=NoGroomBinding(%s)"), SlotName, *ResolvedGroom->GetPathName()));
	}

	UPhysicsAsset* ResolvedPhysicsAsset = nullptr;
	if (!ResolvedSlot.PhysicsAsset.IsNull())
	{
		ResolvedPhysicsAsset = ResolvedSlot.PhysicsAsset.LoadSynchronous();
		if (!ResolvedPhysicsAsset)
		{
			Warnings.Add(FString::Printf(TEXT("%s=MissingGroomPhysicsAsset(%s)"), SlotName, *ResolvedSlot.PhysicsAsset.ToSoftObjectPath().ToString()));
		}
	}

	if (!Cast<USkeletalMeshComponent>(AttachParent))
	{
		Warnings.Add(FString::Printf(TEXT("%s=GroomAttachParentNotSkeletal"), SlotName));
	}

	const FName ComponentName = MakeUniqueObjectName(
		OwnerActor,
		UGroomComponent::StaticClass(),
		FName(SlotName));
	UGroomComponent* GroomComponent = NewObject<UGroomComponent>(OwnerActor, ComponentName);
	if (!GroomComponent)
	{
		return nullptr;
	}

	GroomComponent->CreationMethod = EComponentCreationMethod::Instance;
	GroomComponent->SetupAttachment(AttachParent);
	GroomComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GroomComponent->SetUseCards(ResolvedSlot.bUseCards);
	GroomComponent->SetGroomAsset(ResolvedGroom, ResolvedBinding);
	GroomComponent->PhysicsAsset = ResolvedPhysicsAsset;
	GroomComponent->AttachmentName = ResolvedSlot.AttachmentName.IsNone() ? FString(TEXT("head")) : ResolvedSlot.AttachmentName.ToString();
	GroomComponent->SetCastShadow(true);
	GroomComponent->bUseAttachParentBound = true;
	GroomComponent->AttachToComponent(
		AttachParent,
		FAttachmentTransformRules(EAttachmentRule::KeepRelative, false),
		ResolvedSlot.AttachSocket);
	GroomComponent->SetRelativeLocation(ResolvedSlot.RelativeLocation);
	GroomComponent->SetRelativeRotation(ResolvedSlot.RelativeRotation);
	GroomComponent->SetRelativeScale3D(ResolvedSlot.RelativeScale);

	const bool bShowComponent = ResolvedSlot.bVisible && ResolvedGroom != nullptr;
	GroomComponent->SetVisibility(bShowComponent, true);
	GroomComponent->SetHiddenInGame(!bShowComponent, true);

	OwnerActor->AddInstanceComponent(GroomComponent);
	GroomComponent->RegisterComponent();

	TrackGroomComponent(GroomComponent);
	AppliedSlots.Add(FString::Printf(
		TEXT("%s=%s,binding=%s,cards=%s"),
		SlotName,
		*ResolvedGroom->GetPathName(),
		ResolvedBinding ? *ResolvedBinding->GetPathName() : TEXT("None"),
		ResolvedSlot.bUseCards ? TEXT("true") : TEXT("false")));
	return GroomComponent;
}

void UNPCOutfitComponent::TrackSkeletalComponent(USkeletalMeshComponent* MeshComponent)
{
	if (MeshComponent)
	{
		SkeletalComponents.Add(MeshComponent);
	}
}

void UNPCOutfitComponent::TrackStaticComponent(UStaticMeshComponent* MeshComponent)
{
	if (MeshComponent)
	{
		StaticComponents.Add(MeshComponent);
	}
}

void UNPCOutfitComponent::TrackGroomComponent(UGroomComponent* GroomComponent)
{
	if (GroomComponent)
	{
		GroomComponents.Add(GroomComponent);
	}
}

void UNPCOutfitComponent::LogApplyResult(
	UNPCOutfitSetDataAsset* OutfitSet,
	const FNPCResolvedOutfit& ResolvedOutfit,
	const int32 Seed,
	const FName AuditContext,
	const TArray<FString>& SkeletalSlots,
	const TArray<FString>& StaticSlots,
	const TArray<FString>& GroomSlots,
	const TArray<FString>& Warnings) const
{
	const FString OutfitSetName = OutfitSet ? OutfitSet->GetPathName() : TEXT("None");
	const FString ContextText = AuditContext.IsNone() ? TEXT("None") : AuditContext.ToString();
	const FString SkeletalText = SkeletalSlots.IsEmpty() ? TEXT("None") : FString::Join(SkeletalSlots, TEXT("|"));
	const FString StaticText = StaticSlots.IsEmpty() ? TEXT("None") : FString::Join(StaticSlots, TEXT("|"));
	const FString GroomText = GroomSlots.IsEmpty() ? TEXT("None") : FString::Join(GroomSlots, TEXT("|"));
	const FString WarningText = Warnings.IsEmpty() ? TEXT("None") : FString::Join(Warnings, TEXT("|"));

	AppendAuditLog(
		this,
		FString::Printf(
			TEXT("mode=OutfitSet context=%s outfitSet=%s outfitEntry=%s headOption=%s seed=%d skeletalSlots=%s staticAccessories=%s grooms=%s warnings=%s result=%s"),
			*ContextText,
			*OutfitSetName,
			*ResolvedOutfit.EntryName.ToString(),
			*ResolvedOutfit.HeadOptionName.ToString(),
			Seed,
			*SkeletalText,
			*StaticText,
			*GroomText,
			*WarningText,
			bOutfitApplied ? TEXT("applied") : TEXT("failed")));
}
