#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_VehicleDoorClosed.generated.h"

UCLASS(meta = (DisplayName = "Vehicle Door Closed"))
class CITYSAMPLE_API UAnimNotify_VehicleDoorClosed : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
