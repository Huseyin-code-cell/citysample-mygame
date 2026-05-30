#include "MyGame/Npc/MassGASPCrowdRetargetAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "Components/SkeletalMeshComponent.h"
#include "Retargeter/IKRetargeter.h"

namespace
{
namespace MassGASPCrowdRetargetPaths
{
	static constexpr TCHAR DefaultNormalWeightRetargeter[] =
		TEXT("/GASPALS/MetaHumans/Common/Common/Rigs/RTG_UEFN_to_Metahuman_nrw.RTG_UEFN_to_Metahuman_nrw");
}
}

struct FMassGASPCrowdRetargetAnimInstanceProxy final : public FAnimInstanceProxy
{
	FMassGASPCrowdRetargetAnimInstanceProxy() = default;

	explicit FMassGASPCrowdRetargetAnimInstanceProxy(UAnimInstance* InAnimInstance)
		: FAnimInstanceProxy(InAnimInstance)
	{
		RetargetNode.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
		RetargetNode.LODThreshold = -1;
		RetargetNode.LODThresholdForIK = -1;
	}

protected:
	virtual FAnimNode_Base* GetCustomRootNode() override
	{
		return &RetargetNode;
	}

	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override
	{
		OutNodes.Add(&RetargetNode);
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, const float DeltaSeconds) override
	{
		if (const UMassGASPCrowdRetargetAnimInstance* RetargetAnimInstance =
			Cast<UMassGASPCrowdRetargetAnimInstance>(InAnimInstance))
		{
			RetargetNode.IKRetargeterAsset = RetargetAnimInstance->GetIKRetargeterAsset();
			RetargetNode.LODThreshold = RetargetAnimInstance->GetRetargetLODThreshold();
			RetargetNode.LODThresholdForIK = RetargetAnimInstance->GetIKLODThreshold();
			RetargetNode.bSuppressWarnings = RetargetAnimInstance->ShouldSuppressRetargetWarnings();

			if (USkeletalMeshComponent* SourceMesh = RetargetAnimInstance->GetSourceMeshComponent())
			{
				RetargetNode.RetargetFrom = ERetargetSourceMode::CustomSkeletalMeshComponent;
				RetargetNode.SourceMeshComponent = SourceMesh;
			}
			else
			{
				RetargetNode.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
				RetargetNode.SourceMeshComponent.Reset();
			}
		}

		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	}

private:
	FAnimNode_RetargetPoseFromMesh RetargetNode;
};

UMassGASPCrowdRetargetAnimInstance::UMassGASPCrowdRetargetAnimInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UMassGASPCrowdRetargetAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	if (!IKRetargeterAsset)
	{
		IKRetargeterAsset = LoadObject<UIKRetargeter>(nullptr, MassGASPCrowdRetargetPaths::DefaultNormalWeightRetargeter);
	}
}

void UMassGASPCrowdRetargetAnimInstance::ConfigureRetargeter(
	UIKRetargeter* InRetargeterAsset,
	USkeletalMeshComponent* InSourceMeshComponent)
{
	if (InRetargeterAsset)
	{
		IKRetargeterAsset = InRetargeterAsset;
	}

	SourceMeshComponent = InSourceMeshComponent;
}

FAnimInstanceProxy* UMassGASPCrowdRetargetAnimInstance::CreateAnimInstanceProxy()
{
	return new FMassGASPCrowdRetargetAnimInstanceProxy(this);
}

void UMassGASPCrowdRetargetAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}
