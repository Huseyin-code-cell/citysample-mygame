#include "MyGame/Components/WeaponStateComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"

UWeaponStateComponent::UWeaponStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponStateComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	InitializeWeaponComponents();
	HideRifle();
}

void UWeaponStateComponent::RequestWeaponState(EWeaponState NewWeaponState)
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	if (bIsWeaponTransitioning)
	{
		return;
	}

	if (CurrentWeaponState == NewWeaponState)
	{
		return;
	}

	BeginWeaponTransition(NewWeaponState);
}

void UWeaponStateComponent::ForceWeaponState(EWeaponState NewWeaponState)
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	if (UAnimInstance* AnimInstance = OwnerCharacter->GetMesh() ? OwnerCharacter->GetMesh()->GetAnimInstance() : nullptr)
	{
		ClearWeaponTransitionEndDelegate(AnimInstance);
		if (ActiveWeaponTransitionMontage)
		{
			AnimInstance->Montage_Stop(0.0f, ActiveWeaponTransitionMontage);
		}
	}

	bIsWeaponTransitioning = false;
	ActiveWeaponTransitionMontage = nullptr;
	PendingWeaponState = NewWeaponState;
	CommitPendingWeaponState();
	FinishWeaponTransition();
}

void UWeaponStateComponent::BeginWeaponTransition(EWeaponState NewWeaponState)
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	PendingWeaponState = NewWeaponState;
	bIsWeaponTransitioning = true;

	UAnimMontage* MontageToPlay = nullptr;
	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh() ? OwnerCharacter->GetMesh()->GetAnimInstance() : nullptr;

	if (AnimInstance)
	{
		ClearWeaponTransitionEndDelegate(AnimInstance);
	}

	ActiveWeaponTransitionMontage = nullptr;

	switch (NewWeaponState)
	{
	case EWeaponState::Pistol:
		MontageToPlay = DrawPistolMontage;
		break;

	case EWeaponState::Rifle:
		MontageToPlay = DrawRifleMontage;
		break;

	case EWeaponState::Unarmed:
		CommitPendingWeaponState();
		FinishWeaponTransition();
		return;

	default:
		break;
	}

	if (MontageToPlay)
	{
		const float Duration = OwnerCharacter->PlayAnimMontage(MontageToPlay);

		if (Duration > 0.0f && AnimInstance)
		{
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &UWeaponStateComponent::OnWeaponMontageEnded);
			AnimInstance->Montage_SetEndDelegate(EndDelegate, MontageToPlay);
			ActiveWeaponTransitionMontage = MontageToPlay;
			return;
		}
	}

	CommitPendingWeaponState();
	FinishWeaponTransition();
}

void UWeaponStateComponent::OnWeaponMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	if (Montage != ActiveWeaponTransitionMontage)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = OwnerCharacter->GetMesh() ? OwnerCharacter->GetMesh()->GetAnimInstance() : nullptr)
	{
		ClearWeaponTransitionEndDelegate(AnimInstance);
	}

	if (!bIsWeaponTransitioning)
	{
		ActiveWeaponTransitionMontage = nullptr;
		return;
	}

	ActiveWeaponTransitionMontage = nullptr;
	CommitPendingWeaponState();
	FinishWeaponTransition();
}

void UWeaponStateComponent::CommitPendingWeaponState()
{
	const EWeaponState PreviousWeaponState = CurrentWeaponState;

	switch (PendingWeaponState)
	{
	case EWeaponState::Rifle:
		AttachRifleToHand();
		break;

	case EWeaponState::Pistol:
	case EWeaponState::Unarmed:
	default:
		HideRifle();
		break;
	}
	CurrentWeaponState = PendingWeaponState;

	if (CrosshairWidget)
	{
		CrosshairWidget->SetVisibility(CurrentWeaponState == EWeaponState::Rifle
			? ESlateVisibility::Visible
			: ESlateVisibility::Hidden);
	}

	OnWeaponStateChanged.Broadcast(PreviousWeaponState, CurrentWeaponState);
}


void UWeaponStateComponent::FinishWeaponTransition()
{
	bIsWeaponTransitioning = false;
	PendingWeaponState = CurrentWeaponState;
	ActiveWeaponTransitionMontage = nullptr;
}

void UWeaponStateComponent::ClearWeaponTransitionEndDelegate(UAnimInstance* AnimInstance)
{
	if (!AnimInstance || !ActiveWeaponTransitionMontage)
	{
		return;
	}

	FOnMontageEnded EmptyDelegate;
	AnimInstance->Montage_SetEndDelegate(EmptyDelegate, ActiveWeaponTransitionMontage);
}

void UWeaponStateComponent::InitializeWeaponComponents()
{
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	TArray<USkeletalMeshComponent*> SkeletalMeshComponents;
	OwnerCharacter->GetComponents<USkeletalMeshComponent>(SkeletalMeshComponents);

	for (USkeletalMeshComponent* MeshComponent : SkeletalMeshComponents)
	{
		if (!MeshComponent)
		{
			continue;
		}

		if (MeshComponent->GetFName() == RifleMeshComponentName)
		{
			RifleMeshComponent = MeshComponent;
			return;
		}
	}
}

void UWeaponStateComponent::AttachRifleToHand()
{
	if (!IsValid(OwnerCharacter) || !IsValid(RifleMeshComponent))
	{
		return;
	}

	ShowRifle();

	RifleMeshComponent->AttachToComponent(
		OwnerCharacter->GetMesh(),
		FAttachmentTransformRules::SnapToTargetNotIncludingScale,
		RifleHandSocketName);
}

void UWeaponStateComponent::HideRifle()
{
	if (!RifleMeshComponent)
	{
		return;
	}

	RifleMeshComponent->SetVisibility(false, true);
	RifleMeshComponent->SetHiddenInGame(true, true);
	RifleMeshComponent->SetComponentTickEnabled(false);
	RifleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UWeaponStateComponent::ShowRifle()
{
	if (!RifleMeshComponent)
	{
		return;
	}

	RifleMeshComponent->SetVisibility(true, true);
	RifleMeshComponent->SetHiddenInGame(false, true);
	RifleMeshComponent->SetComponentTickEnabled(true);
	RifleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

