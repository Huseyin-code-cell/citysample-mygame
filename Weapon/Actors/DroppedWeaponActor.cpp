#include "MyGame/Weapon/Actors/DroppedWeaponActor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"

ADroppedWeaponActor::ADroppedWeaponActor()
{
	PrimaryActorTick.bCanEverTick = false;

	PhysicsCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("PhysicsCollision"));
	SetRootComponent(PhysicsCollision);
	PhysicsCollision->SetMobility(EComponentMobility::Movable);
	PhysicsCollision->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
	PhysicsCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PhysicsCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	PhysicsCollision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	PhysicsCollision->SetSimulatePhysics(true);
	PhysicsCollision->SetEnableGravity(true);
	PhysicsCollision->SetCanEverAffectNavigation(false);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(PhysicsCollision);
	VisualMesh->SetMobility(EComponentMobility::Movable);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetCanEverAffectNavigation(false);
}

void ADroppedWeaponActor::InitializeDroppedWeapon(
	UStaticMesh* InStaticMesh,
	const FTransform& InVisualWorldTransform,
	const FVector& InLinearImpulse,
	const FVector& InAngularImpulseDegrees,
	const float InLifeSpanSeconds)
{
	if (!InStaticMesh || !PhysicsCollision || !VisualMesh)
	{
		Destroy();
		return;
	}

	const FBox MeshBounds = InStaticMesh->GetBoundingBox();
	const FVector BoundsCenter = MeshBounds.GetCenter();
	FVector BoundsExtent = MeshBounds.GetExtent() * 1.05f;
	BoundsExtent.X = FMath::Max(BoundsExtent.X, 2.0f);
	BoundsExtent.Y = FMath::Max(BoundsExtent.Y, 2.0f);
	BoundsExtent.Z = FMath::Max(BoundsExtent.Z, 2.0f);

	FTransform RootWorldTransform = InVisualWorldTransform;
	RootWorldTransform.SetLocation(InVisualWorldTransform.TransformPosition(BoundsCenter));

	PhysicsCollision->SetBoxExtent(BoundsExtent, false);
	VisualMesh->SetStaticMesh(InStaticMesh);
	VisualMesh->SetRelativeLocation(-BoundsCenter);
	VisualMesh->SetRelativeRotation(FRotator::ZeroRotator);
	VisualMesh->SetRelativeScale3D(FVector::OneVector);

	SetActorTransform(RootWorldTransform, false, nullptr, ETeleportType::TeleportPhysics);
	PhysicsCollision->WakeAllRigidBodies();
	PhysicsCollision->AddImpulse(InLinearImpulse, NAME_None, true);
	PhysicsCollision->AddAngularImpulseInDegrees(InAngularImpulseDegrees, NAME_None, true);

	SetLifeSpan(FMath::Max(0.1f, InLifeSpanSeconds));
}
