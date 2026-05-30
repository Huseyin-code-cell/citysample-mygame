#include "MyGame/Npc/MassGASPCrowdHeadAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_CopyPoseFromMesh.h"
#include "Components/SkeletalMeshComponent.h"

struct FMassGASPCrowdHeadAnimInstanceProxy final : public FAnimInstanceProxy
{
	FMassGASPCrowdHeadAnimInstanceProxy() = default;

	explicit FMassGASPCrowdHeadAnimInstanceProxy(UAnimInstance* InAnimInstance)
		: FAnimInstanceProxy(InAnimInstance)
	{
		CopyPoseNode.bUseAttachedParent = false;
		CopyPoseNode.bCopyCurves = false;
		CopyPoseNode.bCopyCustomAttributes = false;
		CopyPoseNode.bUseMeshPose = false;
	}

protected:
	virtual FAnimNode_Base* GetCustomRootNode() override
	{
		return &CopyPoseNode;
	}

	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override
	{
		OutNodes.Add(&CopyPoseNode);
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, const float DeltaSeconds) override
	{
		if (const UMassGASPCrowdHeadAnimInstance* HeadAnimInstance = Cast<UMassGASPCrowdHeadAnimInstance>(InAnimInstance))
		{
			CopyPoseNode.SourceMeshComponent = HeadAnimInstance->GetSourceMeshComponent();
		}

		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	}

private:
	FAnimNode_CopyPoseFromMesh CopyPoseNode;
};

UMassGASPCrowdHeadAnimInstance::UMassGASPCrowdHeadAnimInstance(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UMassGASPCrowdHeadAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	if (!SourceMeshComponent.IsValid())
	{
		if (USkeletalMeshComponent* MeshComponent = GetSkelMeshComponent())
		{
			SourceMeshComponent = Cast<USkeletalMeshComponent>(MeshComponent->GetAttachParent());
		}
	}
}

void UMassGASPCrowdHeadAnimInstance::SetSourceMeshComponent(USkeletalMeshComponent* InSourceMeshComponent)
{
	SourceMeshComponent = InSourceMeshComponent;
}

FAnimInstanceProxy* UMassGASPCrowdHeadAnimInstance::CreateAnimInstanceProxy()
{
	return new FMassGASPCrowdHeadAnimInstanceProxy(this);
}

void UMassGASPCrowdHeadAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}
