#include "MyGame/AnimNotify/AnimNotify_MineThrowEvent.h"

#include "MyGame/Character/MyGASPCharacter.h"

FString UAnimNotify_MineThrowEvent::GetNotifyName_Implementation() const
{
	switch (EventType)
	{
	case EMineThrowAnimNotifyEvent::HoldReady:
		return TEXT("MineHoldReady");
	case EMineThrowAnimNotifyEvent::End:
		return TEXT("MineThrowEnd");
	case EMineThrowAnimNotifyEvent::Throw:
	default:
		return TEXT("MineThrow");
	}
}

void UAnimNotify_MineThrowEvent::Notify(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AMyGASPCharacter* Character = Cast<AMyGASPCharacter>(MeshComp->GetOwner()))
		{
			Character->HandleMineThrowAnimNotify(EventType);
		}
	}

	Super::Notify(MeshComp, Animation, EventReference);
}
