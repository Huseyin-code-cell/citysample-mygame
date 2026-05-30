#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "MassGASPCrowdHeadAnimInstance.generated.h"

class USkeletalMeshComponent;
struct FAnimInstanceProxy;

UCLASS(Blueprintable, Transient)
class CITYSAMPLE_API UMassGASPCrowdHeadAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UMassGASPCrowdHeadAnimInstance(const FObjectInitializer& ObjectInitializer);

	virtual void NativeInitializeAnimation() override;

	UFUNCTION(BlueprintCallable, Category = "NPC|Crowd Wardrobe")
	void SetSourceMeshComponent(USkeletalMeshComponent* InSourceMeshComponent);

	USkeletalMeshComponent* GetSourceMeshComponent() const { return SourceMeshComponent.Get(); }

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

	UPROPERTY(Transient)
	TWeakObjectPtr<USkeletalMeshComponent> SourceMeshComponent;
};
