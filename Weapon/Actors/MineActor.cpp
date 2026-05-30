#include "MyGame/Weapon/Actors/MineActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AMineActor::AMineActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);
	CollisionComponent->InitSphereRadius(12.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComponent->SetGenerateOverlapEvents(false);

	MineMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MineMeshComponent"));
	MineMeshComponent->SetupAttachment(CollisionComponent);
	MineMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MineMeshComponent->SetGenerateOverlapEvents(false);

	FlightTrailComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FlightTrailComponent"));
	FlightTrailComponent->SetupAttachment(MineMeshComponent);
	FlightTrailComponent->SetAutoActivate(false);

	TriggerComponent = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerComponent"));
	TriggerComponent->SetupAttachment(CollisionComponent);
	TriggerComponent->InitSphereRadius(180.0f);
	TriggerComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriggerComponent->SetCollisionObjectType(ECC_WorldDynamic);
	TriggerComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerComponent->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	TriggerComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	TriggerComponent->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
	TriggerComponent->SetGenerateOverlapEvents(true);
	TriggerComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleTriggerOverlap);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
	ProjectileMovementComponent->InitialSpeed = 1800.0f;
	ProjectileMovementComponent->MaxSpeed = 1800.0f;
	ProjectileMovementComponent->ProjectileGravityScale = 1.0f;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->bShouldBounce = false;
	ProjectileMovementComponent->bAutoActivate = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMineMeshFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (DefaultMineMeshFinder.Succeeded())
	{
		MineMeshComponent->SetStaticMesh(DefaultMineMeshFinder.Object);
	}

	MineMeshComponent->SetRelativeScale3D(FVector(0.45f, 0.45f, 0.08f));
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void AMineActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsFlying && !bHasExploded)
	{
		TraceForPlacement();
	}
}

void AMineActor::InitializeMine(
	UWeaponDefinition* InWeaponDefinition,
	const FWeaponMineConfig& InConfig,
	const FVector& LaunchVelocity,
	AActor* InDamageCauser,
	AController* InInstigatorController)
{
	ActiveWeaponDefinition = InWeaponDefinition;
	ActiveConfig = InConfig;
	DamageCauserActor = InDamageCauser ? InDamageCauser : this;
	DamageInstigatorController = InInstigatorController;

	bIsFlying = true;
	bIsPlaced = false;
	bIsArmed = false;
	bHasExploded = false;

	ApplyPresentationFromConfig();
	ConfigureFlyingCollision();
	StartFlightTrail();

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);

	const FVector SafeLaunchVelocity = LaunchVelocity.IsNearlyZero()
		? GetActorForwardVector() * FMath::Max(100.0f, ActiveConfig.ThrowSpeed)
		: LaunchVelocity;
	SetActorRotation(SafeLaunchVelocity.Rotation());

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->InitialSpeed = SafeLaunchVelocity.Size();
		ProjectileMovementComponent->MaxSpeed = FMath::Max(ProjectileMovementComponent->InitialSpeed, ActiveConfig.ThrowSpeed);
		ProjectileMovementComponent->ProjectileGravityScale = ActiveConfig.GravityScale;
		ProjectileMovementComponent->Velocity = SafeLaunchVelocity;
		ProjectileMovementComponent->Activate(true);
	}

	PreviousTraceLocation = GetActorLocation();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ArmTimerHandle);
		World->GetTimerManager().ClearTimer(FlightTimeoutTimerHandle);
		World->GetTimerManager().ClearTimer(AutoExplosionTimerHandle);
		World->GetTimerManager().SetTimer(
			FlightTimeoutTimerHandle,
			this,
			&ThisClass::HandleFlightTimeout,
			FMath::Max(0.05f, ActiveConfig.MaxFlightSeconds),
			false);
	}
}

void AMineActor::ApplyPresentationFromConfig()
{
	if (!MineMeshComponent)
	{
		return;
	}

	if (ActiveConfig.MineMesh)
	{
		MineMeshComponent->SetStaticMesh(ActiveConfig.MineMesh);
	}

	MineMeshComponent->SetRelativeScale3D(ActiveConfig.MineMeshScale);
	MineMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MineMeshComponent->SetVisibility(true, true);
	MineMeshComponent->SetHiddenInGame(false, true);
}

void AMineActor::StartFlightTrail()
{
	if (!FlightTrailComponent)
	{
		return;
	}

	FlightTrailComponent->DeactivateImmediate();
	FlightTrailComponent->SetAsset(ActiveConfig.NiagaraFlightTrailEffect);
	if (ActiveConfig.NiagaraFlightTrailEffect)
	{
		FlightTrailComponent->Activate(true);
	}
}

void AMineActor::StopFlightTrail(const bool bImmediate)
{
	if (!FlightTrailComponent)
	{
		return;
	}

	if (bImmediate)
	{
		FlightTrailComponent->DeactivateImmediate();
		return;
	}

	FlightTrailComponent->Deactivate();
}

void AMineActor::ConfigureFlyingCollision()
{
	if (CollisionComponent)
	{
		CollisionComponent->SetSphereRadius(FMath::Max(0.1f, ActiveConfig.CollisionRadius));
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CollisionComponent->SetGenerateOverlapEvents(false);
		CollisionComponent->ClearMoveIgnoreActors();
		if (IsValid(DamageCauserActor))
		{
			CollisionComponent->IgnoreActorWhenMoving(DamageCauserActor, true);
		}
	}

	if (TriggerComponent)
	{
		TriggerComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AMineActor::ConfigurePlacedCollision()
{
	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CollisionComponent->SetGenerateOverlapEvents(false);
	}

	if (TriggerComponent)
	{
		TriggerComponent->SetSphereRadius(FMath::Max(1.0f, ActiveConfig.TriggerRadius));
		TriggerComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		TriggerComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
		TriggerComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		TriggerComponent->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
		TriggerComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
		TriggerComponent->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);
		TriggerComponent->SetGenerateOverlapEvents(true);
		TriggerComponent->UpdateOverlaps();
	}
}

void AMineActor::TraceForPlacement()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	if (CurrentLocation.Equals(PreviousTraceLocation, 0.01f))
	{
		return;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MinePlacementSweep), ActiveConfig.bTraceComplexTrajectory, this);
	QueryParams.AddIgnoredActor(this);
	if (IsValid(DamageCauserActor))
	{
		QueryParams.AddIgnoredActor(DamageCauserActor);
	}

	FHitResult HitResult;
	const FCollisionShape CollisionShape = FCollisionShape::MakeSphere(FMath::Max(0.1f, ActiveConfig.CollisionRadius));
	const bool bHit = World->SweepSingleByChannel(
		HitResult,
		PreviousTraceLocation,
		CurrentLocation,
		FQuat::Identity,
		ActiveConfig.TrajectoryTraceChannel,
		CollisionShape,
		QueryParams);

	PreviousTraceLocation = CurrentLocation;

	if (!bHit)
	{
		return;
	}

	const FVector PlacementLocation = HitResult.ImpactPoint + (HitResult.ImpactNormal.GetSafeNormal() * 2.0f);
	PlaceMine(PlacementLocation, HitResult.ImpactNormal);
}

void AMineActor::PlaceMine(const FVector& Location, const FVector& SurfaceNormal)
{
	if (!bIsFlying || bHasExploded)
	{
		return;
	}

	bIsFlying = false;
	bIsPlaced = true;
	StopFlightTrail(false);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FlightTimeoutTimerHandle);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->Deactivate();
	}

	const FVector SafeNormal = SurfaceNormal.IsNearlyZero() ? FVector::UpVector : SurfaceNormal.GetSafeNormal();
	const FRotator PlacementRotation = FRotationMatrix::MakeFromZ(SafeNormal).Rotator();
	SetActorLocationAndRotation(Location, PlacementRotation, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorTickEnabled(false);

	if (!GetWorld())
	{
		ArmMine();
		return;
	}

	GetWorld()->GetTimerManager().SetTimer(
		ArmTimerHandle,
		this,
		&ThisClass::ArmMine,
		FMath::Max(0.0f, ActiveConfig.ArmDelaySeconds),
		false);
}

void AMineActor::ArmMine()
{
	if (!bIsPlaced || bHasExploded)
	{
		return;
	}

	bIsArmed = true;
	ConfigurePlacedCollision();

	if (ActiveConfig.AutoExplosionDelaySeconds > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				AutoExplosionTimerHandle,
				this,
				&ThisClass::Detonate,
				ActiveConfig.AutoExplosionDelaySeconds,
				false);
		}
	}
	else if (ActiveConfig.PlacedLifeSeconds > 0.0f)
	{
		SetLifeSpan(ActiveConfig.PlacedLifeSeconds);
	}
}

void AMineActor::HandleFlightTimeout()
{
	if (!bIsFlying || bHasExploded)
	{
		return;
	}

	PlaceMine(GetActorLocation(), FVector::UpVector);
}

void AMineActor::HandleTriggerOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!bIsArmed || bHasExploded || ShouldIgnoreTriggerActor(OtherActor))
	{
		return;
	}

	Detonate();
}

bool AMineActor::ShouldIgnoreTriggerActor(const AActor* OtherActor) const
{
	if (!IsValid(OtherActor) || OtherActor == this)
	{
		return true;
	}

	if (OtherActor->IsA<AMineActor>())
	{
		return true;
	}

	if (!ActiveConfig.bCanTriggerOnOwner && IsValid(DamageCauserActor) && OtherActor == DamageCauserActor)
	{
		return true;
	}

	return false;
}

void AMineActor::Detonate()
{
	if (bHasExploded)
	{
		return;
	}

	bHasExploded = true;
	bIsFlying = false;
	bIsPlaced = false;
	bIsArmed = false;
	StopFlightTrail(true);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ArmTimerHandle);
		World->GetTimerManager().ClearTimer(FlightTimeoutTimerHandle);
		World->GetTimerManager().ClearTimer(AutoExplosionTimerHandle);
	}

	const FVector ExplosionLocation = GetActorLocation();
	const FRotator ExplosionRotation = GetActorRotation();

	if (ActiveConfig.NiagaraExplosionEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			ActiveConfig.NiagaraExplosionEffect,
			ExplosionLocation,
			ExplosionRotation);
	}
	else if (ActiveConfig.ExplosionEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			ActiveConfig.ExplosionEffect,
			FTransform(ExplosionRotation, ExplosionLocation));
	}

	if (ActiveConfig.ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), ActiveConfig.ExplosionSound, ExplosionLocation);
	}

	ApplyExplosionDamageAndImpulse(ExplosionLocation);
	Destroy();
}

void AMineActor::ApplyExplosionDamageAndImpulse(const FVector& ExplosionLocation) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(const_cast<AMineActor*>(this));
	if (!ActiveConfig.bCanTriggerOnOwner && IsValid(DamageCauserActor))
	{
		IgnoredActors.Add(DamageCauserActor);
	}

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		World,
		FMath::Max(0.0f, ActiveConfig.ExplosionDamage),
		0.0f,
		ExplosionLocation,
		FMath::Max(0.0f, ActiveConfig.InnerExplosionRadius),
		FMath::Max(ActiveConfig.InnerExplosionRadius, ActiveConfig.OuterExplosionRadius),
		FMath::Max(0.1f, ActiveConfig.ExplosionDamageFalloff),
		UDamageType::StaticClass(),
		IgnoredActors,
		const_cast<AMineActor*>(this),
		DamageInstigatorController,
		ECC_Visibility);

	if (ActiveConfig.PhysicsImpulseStrength <= 0.0f)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MineExplosionImpulse), false, this);
	for (AActor* IgnoredActor : IgnoredActors)
	{
		QueryParams.AddIgnoredActor(IgnoredActor);
	}

	World->OverlapMultiByObjectType(
		Overlaps,
		ExplosionLocation,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(FMath::Max(0.0f, ActiveConfig.OuterExplosionRadius)),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* PrimitiveComponent = Overlap.GetComponent();
		if (PrimitiveComponent && PrimitiveComponent->IsSimulatingPhysics())
		{
			PrimitiveComponent->AddRadialImpulse(
				ExplosionLocation,
				FMath::Max(0.0f, ActiveConfig.OuterExplosionRadius),
				ActiveConfig.PhysicsImpulseStrength,
				ERadialImpulseFalloff::RIF_Linear,
				true);
		}
	}
}
