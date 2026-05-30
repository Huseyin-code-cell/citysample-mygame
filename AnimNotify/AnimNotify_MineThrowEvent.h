#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "AnimNotify_MineThrowEvent.generated.h"

UCLASS(meta = (DisplayName = "Mine Throw Event"))
class CITYSAMPLE_API UAnimNotify_MineThrowEvent : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mine")
	EMineThrowAnimNotifyEvent EventType = EMineThrowAnimNotifyEvent::Throw;

	virtual FString GetNotifyName_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
