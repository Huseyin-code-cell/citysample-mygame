#include "MyGame/Actor/MoneyDropActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	static constexpr TCHAR DefaultDropVFXAssetPath[] =
		TEXT("/Game/Mixed_Magic_VFX_Pack/VFX/NS_Magic_Bubbles.NS_Magic_Bubbles");
}

AMoneyDropActor::AMoneyDropActor()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultDropMeshFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	DropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DropMesh"));
	SetRootComponent(DropMesh);
	DropMesh->SetCollisionObjectType(ECC_WorldDynamic);
	DropMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	DropMesh->SetCollisionResponseToAllChannels(ECR_Block);
	DropMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	DropMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	DropMesh->SetGenerateOverlapEvents(false);
	DropMesh->SetCanEverAffectNavigation(false);
	DropMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.12f));
	DropMesh->SetSimulatePhysics(false);
	DropMesh->SetLinearDamping(1.1f);
	DropMesh->SetAngularDamping(4.0f);
	DropMesh->BodyInstance.bGenerateWakeEvents = true;
	DropMesh->BodyInstance.bUseCCD = true;

	if (DefaultDropMeshFinder.Succeeded())
	{
		DropMesh->SetStaticMesh(DefaultDropMeshFinder.Object);
	}

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	PickupCollision->SetupAttachment(DropMesh);
	PickupCollision->SetSphereRadius(60.0f);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(false);
	PickupCollision->SetCanEverAffectNavigation(false);

	DropVFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("DropVFX"));
	DropVFX->SetupAttachment(DropMesh);
	DropVFX->SetRelativeLocation(VFXRelativeOffset);
	DropVFX->SetAutoActivate(true);
	DropVFX->SetCanEverAffectNavigation(false);

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
	RotatingMovement->RotationRate = FRotator(0.0f, SpinYawDegreesPerSecond, 0.0f);
	RotatingMovement->bRotationInLocalSpace = true;
	RotatingMovement->SetComponentTickEnabled(false);
}

void AMoneyDropActor::BeginPlay()
{
	Super::BeginPlay();

	if (RotatingMovement)
	{
		RotatingMovement->RotationRate = FRotator(0.0f, SpinYawDegreesPerSecond, 0.0f);
	}

	if (DropVFX)
	{
		if (DropVFX->GetAsset() == nullptr)
		{
			if (UNiagaraSystem* const DefaultDropVFX = LoadObject<UNiagaraSystem>(nullptr, DefaultDropVFXAssetPath))
			{
				DropVFX->SetAsset(DefaultDropVFX);
			}
		}

		DropVFX->SetRelativeLocation(VFXRelativeOffset);
	}

	if (PickupCollision)
	{
		PickupCollision->OnComponentBeginOverlap.AddDynamic(this, &AMoneyDropActor::HandlePickupOverlap);
	}

	if (DropMesh)
	{
		DropMesh->OnComponentSleep.AddDynamic(this, &AMoneyDropActor::HandleDropMeshSleep);
	}

	StartFalling();
}

void AMoneyDropActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ForcedSettleTimerHandle);
	}

	if (PickupCollision)
	{
		PickupCollision->OnComponentBeginOverlap.RemoveDynamic(this, &AMoneyDropActor::HandlePickupOverlap);
	}

	if (DropMesh)
	{
		DropMesh->OnComponentSleep.RemoveDynamic(this, &AMoneyDropActor::HandleDropMeshSleep);
	}

	Super::EndPlay(EndPlayReason);
}

void AMoneyDropActor::HandlePickupOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (DropState != EMoneyDropState::Settled)
	{
		return;
	}

	const APawn* CollectorPawn = Cast<APawn>(OtherActor);
	if (!IsValid(CollectorPawn) || !CollectorPawn->IsPlayerControlled())
	{
		return;
	}

	DropState = EMoneyDropState::Collected;
	SetActorEnableCollision(false);
	Destroy();
}

void AMoneyDropActor::HandleDropMeshSleep(UPrimitiveComponent* SleepingComponent, FName BoneName)
{
	SettleDrop();
}

void AMoneyDropActor::AlignToGround()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector ActorLocation = GetActorLocation();
	const float TraceTopZ = FMath::Max(ActorLocation.Z, FallingStartLocation.Z) + GroundTraceStartOffset;
	const float TraceBottomZ = FMath::Min(ActorLocation.Z, FallingStartLocation.Z) - GroundTraceDistance;
	const FVector TraceStart(ActorLocation.X, ActorLocation.Y, TraceTopZ);
	const FVector TraceEnd(ActorLocation.X, ActorLocation.Y, TraceBottomZ);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MoneyDropGroundTrace), false, this);
	QueryParams.AddIgnoredActor(this);

	const bool bHitVisibility = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	if (!bHitVisibility)
	{
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);

		if (!World->LineTraceSingleByObjectType(HitResult, TraceStart, TraceEnd, ObjectQueryParams, QueryParams))
		{
			const FVector FallbackLocation = FVector(ActorLocation.X, ActorLocation.Y, FallingStartLocation.Z + GroundHoverOffset);
			SetActorLocation(FallbackLocation);
			return;
		}
	}

	const FVector GroundedLocation = HitResult.ImpactPoint + FVector(0.0f, 0.0f, GroundHoverOffset);
	SetActorLocation(GroundedLocation);
}

void AMoneyDropActor::StartFalling()
{
	DropState = EMoneyDropState::Falling;

	DisablePickup();

	if (RotatingMovement)
	{
		RotatingMovement->SetComponentTickEnabled(false);
	}

	FallingStartLocation = GetActorLocation();
	SetActorLocation(GetActorLocation() + FVector(0.0f, 0.0f, InitialDropHeight));

	if (DropMesh)
	{
		DropMesh->SetSimulatePhysics(true);
		DropMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		DropMesh->WakeRigidBody();
		DropMesh->AddImpulse(BuildInitialDropImpulse(), NAME_None, true);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ForcedSettleTimerHandle);
		World->GetTimerManager().SetTimer(
			ForcedSettleTimerHandle,
			this,
			&AMoneyDropActor::HandleForcedSettleTimerElapsed,
			MaxFallingTimeSeconds,
			false);
	}
}

void AMoneyDropActor::SettleDrop()
{
	if (DropState != EMoneyDropState::Falling)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ForcedSettleTimerHandle);
	}

	if (DropMesh)
	{
		DropMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		DropMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		DropMesh->SetSimulatePhysics(false);
		DropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	AlignToGround();

	const FRotator CurrentRotation = GetActorRotation();
	SetActorRotation(FRotator(0.0f, CurrentRotation.Yaw, 0.0f));

	DropState = EMoneyDropState::Settled;

	if (RotatingMovement)
	{
		RotatingMovement->RotationRate = FRotator(0.0f, SpinYawDegreesPerSecond, 0.0f);
		RotatingMovement->SetComponentTickEnabled(true);
	}

	EnablePickup();
}

void AMoneyDropActor::EnablePickup()
{
	if (!PickupCollision)
	{
		return;
	}

	PickupCollision->SetGenerateOverlapEvents(true);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AMoneyDropActor::DisablePickup()
{
	if (!PickupCollision)
	{
		return;
	}

	PickupCollision->SetGenerateOverlapEvents(false);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMoneyDropActor::HandleForcedSettleTimerElapsed()
{
	SettleDrop();
}

FVector AMoneyDropActor::BuildInitialDropImpulse() const
{
	const FVector RandomDirection = FVector(FMath::FRandRange(-1.0f, 1.0f), FMath::FRandRange(-1.0f, 1.0f), 0.0f).GetSafeNormal();
	const float HorizontalImpulse = FMath::FRandRange(HorizontalImpulseMin, HorizontalImpulseMax);
	const float UpwardImpulse = FMath::FRandRange(UpwardImpulseMin, UpwardImpulseMax);

	return (RandomDirection * HorizontalImpulse) + (FVector::UpVector * UpwardImpulse);
}
