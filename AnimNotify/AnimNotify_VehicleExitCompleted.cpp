#include "MyGame/AnimNotify/AnimNotify_VehicleExitCompleted.h"

#include "MyGame/Character/MyGASPCharacter.h"

FString UAnimNotify_VehicleExitCompleted::GetNotifyName_Implementation() const
{
	return TEXT("VehicleExitCompleted");
}

void UAnimNotify_VehicleExitCompleted::Notify(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AMyGASPCharacter* const Character = Cast<AMyGASPCharacter>(MeshComp->GetOwner()))
		{
			Character->HandleVehicleExitCompletedAnimNotify();
		}
	}

	Super::Notify(MeshComp, Animation, EventReference);
}
