#include "MyGame/Actor/HealthPickupActor.h"

#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AHealthPickupActor::AHealthPickupActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	ItemMesh->SetupAttachment(SceneRoot);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	ItemMesh->SetGenerateOverlapEvents(false);
	ItemMesh->SetCanEverAffectNavigation(false);
	ItemMesh->SetRelativeScale3D(FVector(0.35f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMeshFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (DefaultMeshFinder.Succeeded())
	{
		ItemMesh->SetStaticMesh(DefaultMeshFinder.Object);
	}

	IdleNiagara = CreateDefaultSubobject<UNiagaraComponent>(TEXT("IdleNiagara"));
	IdleNiagara->SetupAttachment(SceneRoot);
	IdleNiagara->SetAutoActivate(true);
	IdleNiagara->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	IdleNiagara->SetCanEverAffectNavigation(false);

	PickupCollision = CreateDefaultSubobject<USphereComponent>(TEXT("PickupCollision"));
	PickupCollision->SetupAttachment(SceneRoot);
	PickupCollision->SetCanEverAffectNavigation(false);

	ConfigureCollision();
	ApplyEditableComponentSettings();
	ConfigureIdleAnimation();
}

void AHealthPickupActor::BeginPlay()
{
	Super::BeginPlay();

	bConsumed = false;
	AnimationTime = 0.0f;
	InitialActorLocation = GetActorLocation();

	ConfigureCollision();
	ApplyEditableComponentSettings();
	ConfigureIdleAnimation();

	if (PickupCollision)
	{
		PickupCollision->OnComponentBeginOverlap.AddDynamic(this, &AHealthPickupActor::HandlePickupOverlap);
		PickupCollision->UpdateOverlaps();
	}
}

void AHealthPickupActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PickupCollision)
	{
		PickupCollision->OnComponentBeginOverlap.RemoveDynamic(this, &AHealthPickupActor::HandlePickupOverlap);
	}

	Super::EndPlay(EndPlayReason);
}

void AHealthPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ConfigureCollision();
	ApplyEditableComponentSettings();
	ConfigureIdleAnimation();
}

void AHealthPickupActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateIdleAnimation(DeltaSeconds);
}

void AHealthPickupActor::HandlePickupOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bConsumed)
	{
		return;
	}

	AMyGASPCharacter* HealthTarget = ResolveHealthTarget(OtherActor);
	if (!HealthTarget)
	{
		return;
	}

	TryPickup(*HealthTarget);
}

AMyGASPCharacter* AHealthPickupActor::ResolveHealthTarget(AActor* OtherActor) const
{
	AMyGASPCharacter* HealthTarget = Cast<AMyGASPCharacter>(OtherActor);
	if (!HealthTarget)
	{
		return nullptr;
	}

	if (bOnlyPlayerCanPickup)
	{
		const APawn* Pawn = Cast<APawn>(HealthTarget);
		if (!Pawn || !Pawn->IsPlayerControlled())
		{
			return nullptr;
		}
	}

	return HealthTarget;
}

bool AHealthPickupActor::TryPickup(AMyGASPCharacter& HealthTarget)
{
	if (HealAmount <= 0.0f || HealthTarget.IsDead())
	{
		return false;
	}

	const float CurrentHealth = HealthTarget.GetCurrentHealth();
	const float MaxHealth = HealthTarget.GetMaxHealth();
	if (MaxHealth <= 0.0f || CurrentHealth >= MaxHealth - 0.01f)
	{
		return false;
	}

	const float AppliedHeal = HealthTarget.RestoreHealth(HealAmount);
	if (AppliedHeal <= 0.0f)
	{
		return false;
	}

	ConsumePickup();
	return true;
}

void AHealthPickupActor::ConsumePickup()
{
	if (bConsumed)
	{
		return;
	}

	bConsumed = true;
	SetActorEnableCollision(false);

	if (PickupCollision)
	{
		PickupCollision->SetGenerateOverlapEvents(false);
		PickupCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			PickupSound,
			GetActorLocation(),
			PickupSoundVolume,
			PickupSoundPitch);
	}

	if (ConsumedNiagaraSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			ConsumedNiagaraSystem,
			GetActorLocation(),
			GetActorRotation(),
			GetActorScale3D(),
			true,
			true,
			ENCPoolMethod::AutoRelease,
			true);
	}

	Destroy();
}

void AHealthPickupActor::ConfigureCollision()
{
	if (!PickupCollision)
	{
		return;
	}

	PickupCollision->SetSphereRadius(PickupCollisionRadius);
	PickupCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupCollision->SetCollisionObjectType(ECC_WorldDynamic);
	PickupCollision->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupCollision->SetGenerateOverlapEvents(true);
}

void AHealthPickupActor::ApplyEditableComponentSettings()
{
	if (IdleNiagara)
	{
		IdleNiagara->SetRelativeLocation(IdleNiagaraRelativeOffset);
	}
}

void AHealthPickupActor::ConfigureIdleAnimation()
{
	AnimationTime = 0.0f;

	const bool bShouldFloat = bEnableFloatingAnimation && FloatAmplitude > 0.01f;
	const bool bShouldRotate = bEnableRotationAnimation && !IdleRotationRate.IsNearlyZero();

	SetActorTickEnabled(bShouldFloat || bShouldRotate);
}

void AHealthPickupActor::UpdateIdleAnimation(float DeltaSeconds)
{
	AnimationTime += FMath::Max(0.0f, DeltaSeconds);

	const bool bShouldFloat = bEnableFloatingAnimation && FloatAmplitude > 0.01f;
	if (bShouldFloat)
	{
		const float CycleSeconds = FMath::Max(0.1f, FloatCycleSeconds);
		const float BobOffset = FMath::Sin((AnimationTime / CycleSeconds) * 2.0f * PI) * FloatAmplitude;
		SetActorLocation(InitialActorLocation + FVector(0.0f, 0.0f, BobOffset), false, nullptr, ETeleportType::None);
	}

	const bool bShouldRotate = bEnableRotationAnimation && !IdleRotationRate.IsNearlyZero();
	if (bShouldRotate)
	{
		AddActorLocalRotation(IdleRotationRate * DeltaSeconds, false, nullptr, ETeleportType::None);
	}
}
