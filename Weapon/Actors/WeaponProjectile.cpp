#include "MyGame/Weapon/Actors/WeaponProjectile.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Data/MyGameRuntimeFXDataAssets.h"
#include "MyGame/Data/MyGameRuntimeFXSettings.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/PoliceV2/PoliceVehicleAgentComponent.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "MyGame/Weapon/Systems/ProjectilePoolSubsystem.h"
#include "MyGame/Weapon/Systems/VehicleDamageBlueprintBridge.h"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace
{
	constexpr float MinimumNearMissDistance = 35.0f;
	const TCHAR* DefaultNearMissSoundPath = TEXT("/Game/Audio/MetaSounds/sfx_WhizBys_nl_meta.sfx_WhizBys_nl_meta");
	const TCHAR* DefaultNearMissAttenuationPath = TEXT("/Game/Audio/AttenuationPresets/ATT_WhizBy.ATT_WhizBy");

	USoundBase* ResolveDefaultNearMissSound()
	{
		static TWeakObjectPtr<USoundBase> CachedSound;
		if (!CachedSound.IsValid())
		{
			CachedSound = LoadObject<USoundBase>(nullptr, DefaultNearMissSoundPath);
		}

		return CachedSound.Get();
	}

	USoundAttenuation* ResolveDefaultNearMissAttenuation()
	{
		static TWeakObjectPtr<USoundAttenuation> CachedAttenuation;
		if (!CachedAttenuation.IsValid())
		{
			CachedAttenuation = LoadObject<USoundAttenuation>(nullptr, DefaultNearMissAttenuationPath);
		}

		return CachedAttenuation.Get();
	}

	bool ShouldUseBloodImpactForActor(const AActor* Actor)
	{
		if (!IsValid(Actor))
		{
			return false;
		}

		return Actor->IsA<ACharacter>() && !Actor->IsA<AMyGASPCharacter>();
	}

	bool IsLawEnforcementDamageSource(const AActor* Actor)
	{
		const AActor* Candidate = Actor;
		for (int32 Depth = 0; IsValid(Candidate) && Depth < 6; ++Depth)
		{
			if (const ACombatNPCCharacter* CombatNPC = Cast<ACombatNPCCharacter>(Candidate))
			{
				return CombatNPC->IsLawEnforcement();
			}

			if (const APawn* Pawn = Cast<APawn>(Candidate))
			{
				if (const ACombatNPCCharacter* CombatPawn = Cast<ACombatNPCCharacter>(Pawn))
				{
					return CombatPawn->IsLawEnforcement();
				}
			}

			const AActor* OwnerActor = Candidate->GetOwner();
			if (!IsValid(OwnerActor) || OwnerActor == Candidate)
			{
				break;
			}

			Candidate = OwnerActor;
		}

		return false;
	}

	bool IsLawEnforcementDamageTarget(const AActor* Actor)
	{
		if (const ACombatNPCCharacter* CombatNPC = Cast<ACombatNPCCharacter>(Actor))
		{
			return CombatNPC->IsLawEnforcement();
		}

		if (const ACitySampleVehicleBase* Vehicle = Cast<ACitySampleVehicleBase>(Actor))
		{
			if (const UPoliceVehicleAgentComponent* PoliceAgent = Vehicle->FindComponentByClass<UPoliceVehicleAgentComponent>())
			{
				return PoliceAgent->IsPoliceVehicle();
			}
		}

		return false;
	}

	FCollisionObjectQueryParams BuildWeaponProjectileObjectQueryParams()
	{
		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
		ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);
		ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);
		ObjectParams.AddObjectTypesToQuery(ECC_Destructible);
		return ObjectParams;
	}
}

AWeaponProjectile::AWeaponProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	SetRootComponent(CollisionComponent);
	CollisionComponent->InitSphereRadius(4.0f);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionComponent->SetGenerateOverlapEvents(true);
	CollisionComponent->SetHiddenInGame(true, true);
	CollisionComponent->SetVisibility(false, true);
	CollisionComponent->SetNotifyRigidBodyCollision(true);
	CollisionComponent->OnComponentHit.AddDynamic(this, &ThisClass::HandleProjectileHit);
	CollisionComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleProjectileOverlap);

	ProjectileMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMeshComponent"));
	ProjectileMeshComponent->SetupAttachment(CollisionComponent);
	ProjectileMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	NiagaraTrailComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraTrailComponent"));
	NiagaraTrailComponent->SetupAttachment(CollisionComponent);
	NiagaraTrailComponent->SetAutoActivate(false);

	CascadeTrailComponent = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("CascadeTrailComponent"));
	CascadeTrailComponent->SetupAttachment(CollisionComponent);
	CascadeTrailComponent->SetAutoActivate(false);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
	ProjectileMovementComponent->InitialSpeed = 24000.0f;
	ProjectileMovementComponent->MaxSpeed = 24000.0f;
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->bShouldBounce = false;
	ProjectileMovementComponent->ProjectileGravityScale = 0.0f;
	ProjectileMovementComponent->bAutoActivate = false;

	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
}

void AWeaponProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bIsActive)
	{
		return;
	}

	TraceForImpact();
}

void AWeaponProjectile::ActivateProjectile(
	const FWeaponProjectileLaunchParams& LaunchParams,
	UProjectilePoolSubsystem* InOwningPoolSubsystem)
{
	UWeaponDefinition* WeaponDefinition = LaunchParams.WeaponDefinition.Get();
	if (!IsValid(WeaponDefinition))
	{
		return;
	}

	OwningPoolSubsystem = InOwningPoolSubsystem;
	ActiveWeaponDefinition = WeaponDefinition;
	ActiveProjectileConfig = WeaponDefinition->ProjectileConfig;
	DamageCauserActor = LaunchParams.DamageCauser ? LaunchParams.DamageCauser : this;
	DamageInstigatorController = LaunchParams.InstigatorController;

	const FVector LaunchDirection = LaunchParams.LaunchDirection.GetSafeNormal();
	const FVector SpawnLocation = LaunchParams.SpawnLocation + (LaunchDirection * 8.0f);
	SetActorLocationAndRotation(SpawnLocation, LaunchDirection.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);

	CollisionComponent->ClearMoveIgnoreActors();
	if (IsValid(DamageCauserActor))
	{
		CollisionComponent->IgnoreActorWhenMoving(DamageCauserActor, true);
	}

	if (IsValid(OwningPoolSubsystem))
	{
		OwningPoolSubsystem->ConfigureProjectileCollisionIgnores(this);
	}

	ApplyPresentationFromConfig();

	CollisionComponent->SetSphereRadius(FMath::Max(0.1f, ActiveProjectileConfig.CollisionRadius));
	SetActorHiddenInGame(false);
	bIsActive = true;
	SetActorEnableCollision(true);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	ProjectileMovementComponent->StopMovementImmediately();
	ProjectileMovementComponent->InitialSpeed = ActiveProjectileConfig.InitialSpeed;
	ProjectileMovementComponent->MaxSpeed = ActiveProjectileConfig.InitialSpeed;
	ProjectileMovementComponent->ProjectileGravityScale = ActiveProjectileConfig.GravityScale;
	ProjectileMovementComponent->Velocity = LaunchDirection * ActiveProjectileConfig.InitialSpeed;
	ProjectileMovementComponent->Activate(true);

	PreviousTraceLocation = SpawnLocation;
	bHasPlayedNearMissAudio = false;
	SetActorTickEnabled(true);
	CollisionComponent->UpdateOverlaps();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LifetimeTimerHandle);
		World->GetTimerManager().SetTimer(
			LifetimeTimerHandle,
			this,
			&ThisClass::HandleLifetimeExpired,
			FMath::Max(0.05f, ActiveProjectileConfig.MaxLifetimeSeconds),
			false);
	}
}

void AWeaponProjectile::ReleaseToPool()
{
	if (!bIsActive)
	{
		return;
	}

	DeactivateProjectileInternal();

	if (IsValid(OwningPoolSubsystem))
	{
		OwningPoolSubsystem->ReleaseProjectile(this);
	}
	else
	{
		Destroy();
	}
}

void AWeaponProjectile::ApplyPresentationFromConfig()
{
	ProjectileMeshComponent->SetStaticMesh(ActiveProjectileConfig.ProjectileMesh);
	ProjectileMeshComponent->SetRelativeScale3D(ActiveProjectileConfig.MeshScale);

	if (NiagaraTrailComponent)
	{
		NiagaraTrailComponent->SetAsset(ActiveProjectileConfig.NiagaraTrailEffect);
		if (ActiveProjectileConfig.NiagaraTrailEffect)
		{
			NiagaraTrailComponent->Activate(true);
		}
		else
		{
			NiagaraTrailComponent->DeactivateImmediate();
		}
	}

	if (CascadeTrailComponent)
	{
		CascadeTrailComponent->SetTemplate(ActiveProjectileConfig.TrailEffect);
		if (ActiveProjectileConfig.TrailEffect)
		{
			CascadeTrailComponent->Activate(true);
		}
		else
		{
			CascadeTrailComponent->DeactivateSystem();
		}
	}
}

void AWeaponProjectile::DeactivateProjectileInternal()
{
	bIsActive = false;
	ActiveWeaponDefinition = nullptr;
	DamageCauserActor = nullptr;
	DamageInstigatorController = nullptr;
	ActiveProjectileConfig = FWeaponProjectileConfig();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LifetimeTimerHandle);
	}

	ProjectileMovementComponent->StopMovementImmediately();
	ProjectileMovementComponent->Deactivate();
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionComponent->ClearMoveIgnoreActors();
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	SetActorLocation(FVector(0.0f, 0.0f, -100000.0f));
	bHasPlayedNearMissAudio = false;

	if (NiagaraTrailComponent)
	{
		NiagaraTrailComponent->DeactivateImmediate();
	}

	if (CascadeTrailComponent)
	{
		CascadeTrailComponent->DeactivateSystem();
	}
}

void AWeaponProjectile::IgnoreProjectile(AWeaponProjectile* OtherProjectile, bool bShouldIgnore)
{
	if (!CollisionComponent || !IsValid(OtherProjectile) || OtherProjectile == this)
	{
		return;
	}

	CollisionComponent->IgnoreActorWhenMoving(OtherProjectile, bShouldIgnore);
}

void AWeaponProjectile::HandleLifetimeExpired()
{
	ReleaseToPool();
}

void AWeaponProjectile::TraceForImpact()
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

	TryPlayNearMissAudio(PreviousTraceLocation, CurrentLocation);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponProjectileSweep), true, this);
	QueryParams.AddIgnoredActor(this);
	if (IsValid(DamageCauserActor))
	{
		QueryParams.AddIgnoredActor(DamageCauserActor);
	}

	FHitResult HitResult;
	const FCollisionShape CollisionShape = FCollisionShape::MakeSphere(FMath::Max(0.1f, ActiveProjectileConfig.CollisionRadius));
	const bool bHit = World->SweepSingleByObjectType(
		HitResult,
		PreviousTraceLocation,
		CurrentLocation,
		FQuat::Identity,
		BuildWeaponProjectileObjectQueryParams(),
		CollisionShape,
		QueryParams);

	PreviousTraceLocation = CurrentLocation;

	if (!bHit)
	{
		return;
	}

	UPrimitiveComponent* HitComponent = HitResult.GetComponent();
	AActor* ResolvedHitActor = HitResult.GetActor();
	if (!IsValid(ResolvedHitActor) && IsValid(HitComponent))
	{
		ResolvedHitActor = HitComponent->GetOwner();
	}

	SetActorLocation(HitResult.ImpactPoint, false, nullptr, ETeleportType::TeleportPhysics);
	ResolveProjectileImpact(ResolvedHitActor, HitComponent, HitResult);
}

void AWeaponProjectile::SpawnImpactEffects(const FHitResult& HitResult, AActor* DamageTargetActor) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector SpawnLocation = HitResult.ImpactPoint;
	const FRotator SpawnRotation = HitResult.ImpactNormal.Rotation();

	const bool bUseExplosionFx = ActiveProjectileConfig.bExplodesOnImpact || ActiveProjectileConfig.RadialDamage > 0.0f;
	const bool bUseBloodImpactFx = !bUseExplosionFx && ShouldUseBloodImpactForActor(DamageTargetActor);
	if (bUseExplosionFx)
	{
		if (ActiveProjectileConfig.NiagaraExplosionEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				ActiveProjectileConfig.NiagaraExplosionEffect,
				SpawnLocation,
				SpawnRotation);
		}
		else if (ActiveProjectileConfig.ExplosionEffect)
		{
			UGameplayStatics::SpawnEmitterAtLocation(
				World,
				ActiveProjectileConfig.ExplosionEffect,
				FTransform(SpawnRotation, SpawnLocation));
		}

		if (ActiveProjectileConfig.ExplosionSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, ActiveProjectileConfig.ExplosionSound, SpawnLocation);
		}
	}
	else if (bUseBloodImpactFx)
	{
		const UMyCombatImpactFXDataAsset* CombatImpactFX = nullptr;
		if (const UMyGameRuntimeFXSettings* RuntimeFXSettings = UMyGameRuntimeFXSettings::Get())
		{
			CombatImpactFX = RuntimeFXSettings->LoadCombatImpactFX();
		}

		const FVector ShotDirection = ProjectileMovementComponent
			? ProjectileMovementComponent->Velocity.GetSafeNormal()
			: FVector::ForwardVector;
		const FRotator BloodBurstRotation = ShotDirection.IsNearlyZero()
			? SpawnRotation
			: (-ShotDirection).Rotation();

		if (CombatImpactFX && CombatImpactFX->BloodImpactVFX)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				CombatImpactFX->BloodImpactVFX,
				SpawnLocation,
				BloodBurstRotation);
		}

		FCollisionQueryParams GroundTraceParams(SCENE_QUERY_STAT(WeaponProjectileBloodGroundTrace), true, this);
		GroundTraceParams.AddIgnoredActor(this);
		if (IsValid(DamageCauserActor))
		{
			GroundTraceParams.AddIgnoredActor(DamageCauserActor);
		}
		if (IsValid(DamageTargetActor))
		{
			GroundTraceParams.AddIgnoredActor(DamageTargetActor);
		}

		FHitResult GroundHit;
		const FVector GroundTraceStart = SpawnLocation + FVector(0.0f, 0.0f, 40.0f);
		const FVector GroundTraceEnd = SpawnLocation - FVector(0.0f, 0.0f, 500.0f);
		if (World->LineTraceSingleByChannel(GroundHit, GroundTraceStart, GroundTraceEnd, ECC_Visibility, GroundTraceParams))
		{
			if (CombatImpactFX && CombatImpactFX->BloodGroundVFX)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					World,
					CombatImpactFX->BloodGroundVFX,
					GroundHit.ImpactPoint,
					GroundHit.ImpactNormal.Rotation());
			}
		}
	}
	else
	{
		if (ActiveProjectileConfig.NiagaraImpactEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				ActiveProjectileConfig.NiagaraImpactEffect,
				SpawnLocation,
				SpawnRotation);
		}
		else if (ActiveProjectileConfig.ImpactEffect)
		{
			UGameplayStatics::SpawnEmitterAtLocation(
				World,
				ActiveProjectileConfig.ImpactEffect,
				FTransform(SpawnRotation, SpawnLocation));
		}

		if (ActiveProjectileConfig.ImpactSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, ActiveProjectileConfig.ImpactSound, SpawnLocation);
		}
	}
}

void AWeaponProjectile::ApplyDamageAndImpulse(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& HitResult) const
{
	AActor* DamageTargetActor = ResolveDamageTargetActor(OtherActor);
	if (!GetWorld() || !IsValid(DamageTargetActor))
	{
		return;
	}

	if (IsLawEnforcementDamageSource(DamageCauserActor) && IsLawEnforcementDamageTarget(DamageTargetActor))
	{
		return;
	}

	VehicleDamageBlueprintBridge::TryApplyVehicleWeaponTrace(
		GetWorld(),
		HitResult,
		ProjectileMovementComponent ? ProjectileMovementComponent->Velocity : FVector::ZeroVector);

	const bool bUseExplosionDamage = ActiveProjectileConfig.bExplodesOnImpact || ActiveProjectileConfig.RadialDamage > 0.0f;
	if (bUseExplosionDamage)
	{
		TArray<AActor*> IgnoredActors;
		if (IsValid(DamageCauserActor))
		{
			IgnoredActors.Add(DamageCauserActor);
		}

		UGameplayStatics::ApplyRadialDamageWithFalloff(
			GetWorld(),
			FMath::Max(ActiveProjectileConfig.RadialDamage, ActiveProjectileConfig.DirectDamage),
			0.0f,
			HitResult.ImpactPoint,
			ActiveProjectileConfig.InnerExplosionRadius,
			ActiveProjectileConfig.OuterExplosionRadius,
			FMath::Max(0.1f, ActiveProjectileConfig.ExplosionDamageFalloff),
			UDamageType::StaticClass(),
			IgnoredActors,
			DamageCauserActor,
			DamageInstigatorController,
			ECC_Visibility);

		if (HitResult.GetComponent() && ActiveProjectileConfig.PhysicsImpulseStrength > 0.0f && HitResult.GetComponent()->IsSimulatingPhysics())
		{
			HitResult.GetComponent()->AddRadialImpulse(
				HitResult.ImpactPoint,
				ActiveProjectileConfig.OuterExplosionRadius,
				ActiveProjectileConfig.PhysicsImpulseStrength,
				ERadialImpulseFalloff::RIF_Linear,
				true);
		}
	}
	else
	{
		UGameplayStatics::ApplyPointDamage(
			DamageTargetActor,
			ActiveProjectileConfig.DirectDamage,
			ProjectileMovementComponent->Velocity.GetSafeNormal(),
			HitResult,
			DamageInstigatorController,
			DamageCauserActor,
			UDamageType::StaticClass());

		if (OtherComp && ActiveProjectileConfig.PhysicsImpulseStrength > 0.0f && OtherComp->IsSimulatingPhysics())
		{
			OtherComp->AddImpulseAtLocation(
				ProjectileMovementComponent->Velocity.GetSafeNormal() * ActiveProjectileConfig.PhysicsImpulseStrength,
				HitResult.ImpactPoint);
		}
	}
}

AActor* AWeaponProjectile::ResolveDamageTargetActor(AActor* HitActor) const
{
	AActor* Candidate = HitActor;

	for (int32 Depth = 0; IsValid(Candidate) && Depth < 8; ++Depth)
	{
		if (Candidate->CanBeDamaged())
		{
			return Candidate;
		}

		if (AActor* OwnerActor = Candidate->GetOwner(); IsValid(OwnerActor) && OwnerActor != Candidate)
		{
			Candidate = OwnerActor;
			continue;
		}

		if (AActor* ParentActor = Candidate->GetAttachParentActor(); IsValid(ParentActor) && ParentActor != Candidate)
		{
			Candidate = ParentActor;
			continue;
		}

		break;
	}

	return HitActor;
}

bool AWeaponProjectile::TryResolvePreciseOverlapHit(AActor* OtherActor, UPrimitiveComponent* OtherComp, FHitResult& OutHit) const
{
	if (!IsValid(OtherComp))
	{
		return false;
	}

	const FVector TraceEnd = GetActorLocation();
	FVector TraceStart = PreviousTraceLocation;
	if (TraceStart.Equals(TraceEnd, 0.01f))
	{
		const FVector TravelDirection = ProjectileMovementComponent
			                               ? ProjectileMovementComponent->Velocity.GetSafeNormal()
			                               : FVector::ZeroVector;
		if (TravelDirection.IsNearlyZero())
		{
			return false;
		}

		TraceStart = TraceEnd - (TravelDirection * FMath::Max(30.0f, ActiveProjectileConfig.CollisionRadius * 4.0f));
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponProjectileOverlapResolve), true, this);
	QueryParams.AddIgnoredActor(this);
	if (IsValid(DamageCauserActor))
	{
		QueryParams.AddIgnoredActor(DamageCauserActor);
	}

	FHitResult PreciseHit(1.0f);
	PreciseHit.TraceStart = TraceStart;
	PreciseHit.TraceEnd = TraceEnd;
	if (OtherComp->LineTraceComponent(PreciseHit, TraceStart, TraceEnd, QueryParams))
	{
		OutHit = PreciseHit;
		return true;
	}

	FVector ClosestPoint = FVector::ZeroVector;
	const float DistanceToCollision = OtherComp->GetClosestPointOnCollision(TraceEnd, ClosestPoint);
	if (DistanceToCollision < 0.0f)
	{
		return false;
	}

	const FVector ImpactNormal = (TraceEnd - ClosestPoint).GetSafeNormal();
	FHitResult FallbackHit(OtherActor, OtherComp, ClosestPoint, ImpactNormal.IsNearlyZero() ? FVector::UpVector : ImpactNormal);
	FallbackHit.bBlockingHit = true;
	FallbackHit.TraceStart = TraceStart;
	FallbackHit.TraceEnd = TraceEnd;
	FallbackHit.Distance = FVector::Distance(TraceStart, ClosestPoint);

	const float TraceDistance = FVector::Distance(TraceStart, TraceEnd);
	if (TraceDistance > KINDA_SMALL_NUMBER)
	{
		FallbackHit.Time = FMath::Clamp(FallbackHit.Distance / TraceDistance, 0.0f, 1.0f);
	}

	OutHit = FallbackHit;
	return true;
}

void AWeaponProjectile::HandleProjectileHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& HitResult)
{
	AActor* ResolvedOtherActor = OtherActor;
	if (!IsValid(ResolvedOtherActor) && IsValid(OtherComp))
	{
		ResolvedOtherActor = OtherComp->GetOwner();
	}

	if (!bIsActive || (!IsValid(ResolvedOtherActor) && !IsValid(OtherComp)) || ResolvedOtherActor == DamageCauserActor)
	{
		return;
	}

	ResolveProjectileImpact(ResolvedOtherActor, OtherComp, HitResult);
}

void AWeaponProjectile::HandleProjectileOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	AActor* ResolvedOtherActor = OtherActor;
	if (!IsValid(ResolvedOtherActor) && IsValid(OtherComp))
	{
		ResolvedOtherActor = OtherComp->GetOwner();
	}

	if (!bIsActive || (!IsValid(ResolvedOtherActor) && !IsValid(OtherComp)) || ResolvedOtherActor == DamageCauserActor)
	{
		return;
	}

	FHitResult ResolvedHit = SweepResult;
	if (!ResolvedHit.bBlockingHit && !ResolvedHit.bStartPenetrating)
	{
		if (!TryResolvePreciseOverlapHit(ResolvedOtherActor, OtherComp, ResolvedHit))
		{
			const FVector FallbackNormal = ProjectileMovementComponent
				                              ? -ProjectileMovementComponent->Velocity.GetSafeNormal()
				                              : FVector::UpVector;
			ResolvedHit = FHitResult(OtherActor, OtherComp, GetActorLocation(), FallbackNormal.IsNearlyZero() ? FVector::UpVector : FallbackNormal);
			ResolvedHit.TraceStart = PreviousTraceLocation;
			ResolvedHit.TraceEnd = GetActorLocation();
		}
	}

	ResolveProjectileImpact(ResolvedOtherActor, OtherComp, ResolvedHit);
}

void AWeaponProjectile::ResolveProjectileImpact(AActor* OtherActor, UPrimitiveComponent* OtherComp, const FHitResult& HitResult)
{
	AActor* DamageTargetActor = ResolveDamageTargetActor(OtherActor);
	ApplyDamageAndImpulse(OtherActor, OtherComp, HitResult);
	SpawnImpactEffects(HitResult, DamageTargetActor);
	ReleaseToPool();
}

void AWeaponProjectile::TryPlayNearMissAudio(const FVector& SegmentStart, const FVector& SegmentEnd)
{
	if (bHasPlayedNearMissAudio || !bIsActive)
	{
		return;
	}

	if (DamageInstigatorController && DamageInstigatorController->IsPlayerController())
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PlayerController))
	{
		return;
	}

	const APawn* PlayerPawn = PlayerController->GetPawn();
	if (IsValid(PlayerPawn) && DamageCauserActor == PlayerPawn)
	{
		return;
	}

	const float NearMissDistance = FMath::Max(0.0f, ActiveProjectileConfig.NearMissDistance);
	if (NearMissDistance <= 0.0f)
	{
		return;
	}

	FVector ListenerLocation = FVector::ZeroVector;
	FRotator ListenerRotation = FRotator::ZeroRotator;
	PlayerController->GetPlayerViewPoint(ListenerLocation, ListenerRotation);

	const FVector ClosestPoint = FMath::ClosestPointOnSegment(ListenerLocation, SegmentStart, SegmentEnd);
	const float DistanceToListenerSquared = FVector::DistSquared(ClosestPoint, ListenerLocation);
	if (DistanceToListenerSquared < FMath::Square(MinimumNearMissDistance) || DistanceToListenerSquared > FMath::Square(NearMissDistance))
	{
		return;
	}

	USoundBase* NearMissSound = ActiveProjectileConfig.NearMissSound ? ActiveProjectileConfig.NearMissSound.Get() : ResolveDefaultNearMissSound();
	if (!IsValid(NearMissSound))
	{
		return;
	}

	USoundAttenuation* NearMissAttenuation = ActiveProjectileConfig.NearMissAttenuation ? ActiveProjectileConfig.NearMissAttenuation.Get() : ResolveDefaultNearMissAttenuation();
	UGameplayStatics::SpawnSoundAtLocation(
		this,
		NearMissSound,
		ClosestPoint,
		FRotator::ZeroRotator,
		1.0f,
		1.0f,
		0.0f,
		NearMissAttenuation);

	bHasPlayedNearMissAudio = true;
}

