#include "MyGame/AnimNotify/AnimNotify_VehicleDoorClosed.h"

#include "MyGame/Character/MyGASPCharacter.h"

FString UAnimNotify_VehicleDoorClosed::GetNotifyName_Implementation() const
{
	return TEXT("VehicleDoorClosed");
}

void UAnimNotify_VehicleDoorClosed::Notify(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AMyGASPCharacter* const Character = Cast<AMyGASPCharacter>(MeshComp->GetOwner()))
		{
			Character->HandleVehicleDoorClosedAnimNotify();
		}
	}

	Super::Notify(MeshComp, Animation, EventReference);
}
