#include "MyGame/Weapon/Actors/WeaponPickupActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"

AWeaponPickupActor::AWeaponPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	SetRootComponent(PickupCollision);
	PickupCollision->InitSphereRadius(90.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandlePickupOverlap);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(PickupCollision);
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AWeaponPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshPickupVisuals();
}

void AWeaponPickupActor::InitializePickup(UWeaponDefinition* InWeaponDefinition, int32 InMagazineAmmo, int32 InReserveAmmo)
{
	WeaponDefinition = InWeaponDefinition;
	CurrentMagazineAmmo = FMath::Max(0, InMagazineAmmo);
	ReserveAmmo = FMath::Max(0, InReserveAmmo);
	RefreshPickupVisuals();
}

void AWeaponPickupActor::RefreshPickupVisuals()
{
	if (!PickupMesh)
	{
		return;
	}

	PickupMesh->SetStaticMesh(WeaponDefinition ? WeaponDefinition->PickupStaticMesh : nullptr);
}

void AWeaponPickupActor::HandlePickupOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !WeaponDefinition)
	{
		return;
	}

	UWeaponInventoryComponent* InventoryComponent = Pawn->FindComponentByClass<UWeaponInventoryComponent>();
	if (!InventoryComponent)
	{
		return;
	}

	if (InventoryComponent->TryAddWeaponDefinition(
		WeaponDefinition,
		CurrentMagazineAmmo,
		ReserveAmmo,
		WeaponDefinition->PreferredSlotIndex))
	{
		Destroy();
	}
}
