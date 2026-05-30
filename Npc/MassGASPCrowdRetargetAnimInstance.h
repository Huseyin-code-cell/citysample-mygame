#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MassGASPCrowdRetargetAnimInstance.generated.h"

class UIKRetargeter;
class USkeletalMeshComponent;
struct FAnimInstanceProxy;

UCLASS(Blueprintable, Transient)
class CITYSAMPLE_API UMassGASPCrowdRetargetAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UMassGASPCrowdRetargetAnimInstance(const FObjectInitializer& ObjectInitializer);

	virtual void NativeInitializeAnimation() override;

	UFUNCTION(BlueprintCallable, Category = "NPC|GASP Retarget")
	void ConfigureRetargeter(UIKRetargeter* InRetargeterAsset, USkeletalMeshComponent* InSourceMeshComponent);

	UIKRetargeter* GetIKRetargeterAsset() const { return IKRetargeterAsset; }
	USkeletalMeshComponent* GetSourceMeshComponent() const { return SourceMeshComponent.Get(); }
	int32 GetRetargetLODThreshold() const { return RetargetLODThreshold; }
	int32 GetIKLODThreshold() const { return IKLODThreshold; }
	bool ShouldSuppressRetargetWarnings() const { return bSuppressRetargetWarnings; }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP Retarget")
	TObjectPtr<UIKRetargeter> IKRetargeterAsset = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP Retarget")
	int32 RetargetLODThreshold = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP Retarget")
	int32 IKLODThreshold = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|GASP Retarget")
	bool bSuppressRetargetWarnings = false;

	UPROPERTY(Transient)
	TWeakObjectPtr<USkeletalMeshComponent> SourceMeshComponent;
};
