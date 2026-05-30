#include "MyGame/Weapon/Components/WeaponFireComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Actors/GASPCharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/GASPHeldObjectInterface.h"
#include "MyGame/Components/WeaponStateComponent.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/Npc/Combat/CombatNPCCharacter.h"
#include "MyGame/Weapon/Actors/WeaponProjectile.h"
#include "MyGame/Weapon/Components/WeaponInventoryComponent.h"
#include "MyGame/Weapon/Systems/ProjectilePoolSubsystem.h"
#include "MyGame/Weapon/WeaponDefinition.h"
#include "Sound/SoundBase.h"

namespace
{
	const FName NiagaraUserDirectionName(TEXT("User.Direction"));
	const FName NiagaraUserImpactPositionsName(TEXT("User.ImpactPositions"));
	const FName NiagaraUserMuzzlePositionName(TEXT("User.MuzzlePosition"));
	const FName NiagaraUserShellEjectStaticMeshName(TEXT("User.ShellEjectStaticMesh"));
	const FName NiagaraUserTriggerName(TEXT("User.Trigger"));

	FName ResolveRuntimeSlotName(const FName ConfiguredSlotName)
	{
		if (ConfiguredSlotName.IsNone())
		{
			return NAME_None;
		}

		FString SlotNameString = ConfiguredSlotName.ToString();
		FString LeftPart;
		FString RightPart;
		if (SlotNameString.Split(TEXT("."), &LeftPart, &RightPart, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
		{
			return FName(*RightPart);
		}

		return ConfiguredSlotName;
	}
}

UWeaponFireComponent::UWeaponFireComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWeaponFireComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	WeaponInventoryComponent = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponInventoryComponent>() : nullptr;
	WeaponStateComponent = GetOwner() ? GetOwner()->FindComponentByClass<UWeaponStateComponent>() : nullptr;

	if (WeaponInventoryComponent)
	{
		WeaponInventoryComponent->OnActiveWeaponChanged.AddDynamic(this, &ThisClass::HandleActiveWeaponChanged);
	}
}

void UWeaponFireComponent::StartFireInput()
{
	if (!WeaponInventoryComponent)
	{
		return;
	}

	if (IsMovementFireBlocked())
	{
		StopFireInput();
		return;
	}

	UWeaponDefinition* ActiveWeapon = WeaponInventoryComponent->GetActiveWeapon();
	if (!IsValid(ActiveWeapon) || !ActiveWeapon->IsFirearm())
	{
		return;
	}

	bFireHeld = true;
	TryFireShot();

	if (bFireHeld && ShouldUseAutomaticFire(*ActiveWeapon) && GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(
			AutomaticFireTimerHandle,
			this,
			&ThisClass::TryAutomaticFire,
			FMath::Max(0.01f, ActiveWeapon->FireInterval),
			true,
			FMath::Max(0.01f, ActiveWeapon->FireInterval));
	}
}

void UWeaponFireComponent::StopFireInput()
{
	bFireHeld = false;
	StopAutomaticFire();
}

void UWeaponFireComponent::SetForceAutomaticFireInput(const bool bNewForceAutomaticFireInput)
{
	if (bForceAutomaticFireInput == bNewForceAutomaticFireInput)
	{
		return;
	}

	bForceAutomaticFireInput = bNewForceAutomaticFireInput;
	if (!bForceAutomaticFireInput)
	{
		StopAutomaticFire();
	}
}

void UWeaponFireComponent::ReloadInput()
{
	StopAutomaticFire();

	if (bIsReloading || !WeaponInventoryComponent || !OwnerCharacter)
	{
		return;
	}

	if (WeaponStateComponent && WeaponStateComponent->IsWeaponTransitioning())
	{
		return;
	}

	if (!WeaponInventoryComponent->CanReloadActiveWeapon())
	{
		return;
	}

	UWeaponDefinition* ActiveWeapon = WeaponInventoryComponent->GetActiveWeapon();
	if (!IsValid(ActiveWeapon))
	{
		return;
	}

	if (!ActiveWeapon->IsFirearm())
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter->GetMesh() ? OwnerCharacter->GetMesh()->GetAnimInstance() : nullptr;
	UAnimMontage* ReloadMontage = PlayReloadAnimation(*ActiveWeapon, AnimInstance);
	PendingReloadWeapon = ActiveWeapon;

	if (IsValid(ReloadMontage) && IsValid(AnimInstance))
	{
		bIsReloading = true;
		OnReloadStateChanged.Broadcast(true);
		ActiveReloadMontage = ReloadMontage;

		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &ThisClass::OnReloadMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, ReloadMontage);
	}
	else
	{
		FinishReload(true);
	}

	if (ActiveWeapon->ReloadSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			ActiveWeapon->ReloadSound,
			OwnerCharacter ? OwnerCharacter->GetActorLocation() : FVector::ZeroVector);
	}
}

void UWeaponFireComponent::TryAutomaticFire()
{
	if (!bFireHeld)
	{
		StopAutomaticFire();
		return;
	}

	if (IsMovementFireBlocked())
	{
		StopFireInput();
		return;
	}

	if (UWeaponDefinition* ActiveWeapon = WeaponInventoryComponent ? WeaponInventoryComponent->GetActiveWeapon() : nullptr)
	{
		if (!ShouldUseAutomaticFire(*ActiveWeapon))
		{
			StopAutomaticFire();
			return;
		}
	}
	else
	{
		StopAutomaticFire();
		return;
	}

	TryFireShot();
}

bool UWeaponFireComponent::TryFireShot()
{
	if (!WeaponInventoryComponent || !OwnerCharacter)
	{
		return false;
	}

	UWeaponDefinition* ActiveWeapon = WeaponInventoryComponent->GetActiveWeapon();
	if (!IsValid(ActiveWeapon) || !ActiveWeapon->IsFirearm() || !CanAttemptShot(*ActiveWeapon))
	{
		return false;
	}

	FVector SpawnLocation = FVector::ZeroVector;
	FVector ShotDirection = FVector::ForwardVector;
	FVector AimPoint = FVector::ZeroVector;
	if (!BuildShotTransform(*ActiveWeapon, SpawnLocation, ShotDirection, AimPoint))
	{
		return false;
	}

	UProjectilePoolSubsystem* ProjectilePoolSubsystem = GetWorld() ? GetWorld()->GetSubsystem<UProjectilePoolSubsystem>() : nullptr;
	if (!ProjectilePoolSubsystem)
	{
		return false;
	}

	UMeshComponent* HeldMesh = GetHeldMesh();
	const float SpreadRadians = FMath::DegreesToRadians(FMath::Max(0.0f, ActiveWeapon->SpreadAngleDegrees));
	const int32 ProjectileCount = FMath::Max(1, ActiveWeapon->ProjectilesPerShot);
	TArray<FVector> TracerImpactPoints;
	TracerImpactPoints.Reserve(ProjectileCount);

	AWeaponProjectile* FirstProjectile = ProjectilePoolSubsystem->AcquireProjectile();
	if (!FirstProjectile)
	{
		return false;
	}

	if (!WeaponInventoryComponent->ConsumeAmmoForShot())
	{
		return false;
	}

	int32 LaunchedProjectileCount = 0;
	auto LaunchProjectile = [&](AWeaponProjectile* Projectile)
	{
		if (!Projectile)
		{
			return;
		}

		const FVector LaunchDirection = SpreadRadians > 0.0f
			                                ? FMath::VRandCone(ShotDirection, SpreadRadians)
			                                : ShotDirection;

		FWeaponProjectileLaunchParams LaunchParams;
		LaunchParams.SpawnLocation = SpawnLocation;
		LaunchParams.LaunchDirection = LaunchDirection;
		LaunchParams.WeaponDefinition = ActiveWeapon;
		LaunchParams.DamageCauser = OwnerCharacter;
		LaunchParams.InstigatorController = OwnerCharacter->GetController();
		Projectile->ActivateProjectile(LaunchParams, ProjectilePoolSubsystem);
		TracerImpactPoints.Add(ResolveTracerImpactPoint(*ActiveWeapon, SpawnLocation, LaunchDirection));
		++LaunchedProjectileCount;
	};

	LaunchProjectile(FirstProjectile);

	for (int32 ProjectileIndex = 1; ProjectileIndex < ProjectileCount; ++ProjectileIndex)
	{
		AWeaponProjectile* Projectile = ProjectilePoolSubsystem->AcquireProjectile();
		if (!Projectile)
		{
			break;
		}

		LaunchProjectile(Projectile);
	}

	if (LaunchedProjectileCount <= 0)
	{
		return false;
	}

	PlayFireAnimation(*ActiveWeapon);
	PlayWeaponFeedback(*ActiveWeapon, HeldMesh, SpawnLocation, ShotDirection, TracerImpactPoints);

	if (OwnerCharacter->IsPlayerControlled())
	{
		if (UWorld* World = GetWorld())
		{
			if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
			{
				FCrimeEvent CrimeEvent;
				CrimeEvent.Type = ECrimeEventType::Gunshot;
				CrimeEvent.InstigatorActor = OwnerCharacter;
				CrimeEvent.Location = SpawnLocation;
				CrimeEvent.Severity = 8.0f;
				CrimeEvent.TimeSeconds = World->GetTimeSeconds();
				CrimeSubsystem->SubmitCrimeEvent(CrimeEvent);
			}
		}
	}

	return true;
}

bool UWeaponFireComponent::CanAttemptShot(const UWeaponDefinition& WeaponDefinition) const
{
	if (!OwnerCharacter || !WeaponInventoryComponent)
	{
		return false;
	}

	if (IsMovementFireBlocked())
	{
		return false;
	}

	if (WeaponStateComponent && WeaponStateComponent->IsWeaponTransitioning())
	{
		return false;
	}

	if (bIsReloading)
	{
		return false;
	}

	return WeaponInventoryComponent->GetActiveMagazineAmmo() > 0;
}

bool UWeaponFireComponent::ShouldUseAutomaticFire(const UWeaponDefinition& WeaponDefinition) const
{
	return bForceAutomaticFireInput || WeaponDefinition.IsAutomatic();
}

bool UWeaponFireComponent::BuildShotTransform(
	const UWeaponDefinition& WeaponDefinition,
	FVector& OutSpawnLocation,
	FVector& OutShotDirection,
	FVector& OutAimPoint) const
{
	if (!OwnerCharacter)
	{
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;

	if (APlayerController* PlayerController = Cast<APlayerController>(OwnerCharacter->GetController()))
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		OwnerCharacter->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FVector TraceStart = ViewLocation;
	const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * WeaponDefinition.MaxAimTraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponFireAimTrace), true, OwnerCharacter);
	QueryParams.AddIgnoredActor(OwnerCharacter);

	FHitResult AimHit;
	if (GetWorld())
	{
		GetWorld()->LineTraceSingleByChannel(AimHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
	}

	OutAimPoint = AimHit.bBlockingHit ? AimHit.ImpactPoint : TraceEnd;

	if (const ACombatNPCCharacter* CombatNPCCharacter = Cast<ACombatNPCCharacter>(OwnerCharacter))
	{
		OutAimPoint = CombatNPCCharacter->GetResolvedCombatFireAimPoint(OutAimPoint);
	}

	if (AimHit.bBlockingHit)
	{
			}

	if (!PassesFireAlignmentGate(WeaponDefinition, OutAimPoint))
	{
				return false;
	}

	if (UMeshComponent* HeldMesh = GetHeldMesh())
	{
		if (HeldMesh->DoesSocketExist(WeaponDefinition.MuzzleSocketName))
		{
			OutSpawnLocation = HeldMesh->GetSocketLocation(WeaponDefinition.MuzzleSocketName);
		}
		else
		{
			OutSpawnLocation = HeldMesh->GetComponentLocation() + (HeldMesh->GetForwardVector() * 60.0f);
		}
	}
	else
	{
		OutSpawnLocation = OwnerCharacter->GetActorLocation() + (OwnerCharacter->GetActorForwardVector() * 80.0f) + FVector(0.0f, 0.0f, 55.0f);
	}

	OutShotDirection = (OutAimPoint - OutSpawnLocation).GetSafeNormal();
	if (OutShotDirection.IsNearlyZero())
	{
		OutShotDirection = ViewRotation.Vector();
	}

	if (GetWorld())
	{
		FHitResult MuzzleHit;
		GetWorld()->LineTraceSingleByChannel(MuzzleHit, OutSpawnLocation, OutAimPoint, ECC_Visibility, QueryParams);
		if (MuzzleHit.bBlockingHit)
		{
			const float MuzzleHitDistance = FVector::Distance(OutSpawnLocation, MuzzleHit.ImpactPoint);
			if (MuzzleHitDistance <= 200.0f)
			{
							}
		}
	}

	return true;
}

bool UWeaponFireComponent::PassesFireAlignmentGate(const UWeaponDefinition& WeaponDefinition, const FVector& AimPoint) const
{
	if (!OwnerCharacter)
	{
		return false;
	}

	const FVector Forward2D = OwnerCharacter->GetActorForwardVector().GetSafeNormal2D();
	const FVector AimDirection2D = (AimPoint - OwnerCharacter->GetActorLocation()).GetSafeNormal2D();
	if (AimDirection2D.IsNearlyZero())
	{
		return true;
	}

	const float Dot = FMath::Clamp(FVector::DotProduct(Forward2D, AimDirection2D), -1.0f, 1.0f);
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(Dot));
	return AngleDegrees <= WeaponDefinition.FireAlignmentHalfAngleDegrees;
}

void UWeaponFireComponent::PlayFireAnimation(const UWeaponDefinition& WeaponDefinition) const
{
	if (IsAirborne())
	{
		PlayAirborneFireAnimation(WeaponDefinition);
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter && OwnerCharacter->GetMesh()
		                             ? OwnerCharacter->GetMesh()->GetAnimInstance()
		                             : nullptr;
	if (!IsValid(AnimInstance))
	{
		return;
	}

	const float FirePlayRate = FMath::Max(0.01f, WeaponDefinition.FirePlayRate);
	if (IsValid(WeaponDefinition.FireMontage))
	{
		AnimInstance->Montage_Play(WeaponDefinition.FireMontage, FirePlayRate);
		return;
	}

	if (IsValid(WeaponDefinition.FireAnimation))
	{
		const FName SlotName = ResolveRuntimeSlotName(WeaponDefinition.FireSlotName);
		AnimInstance->PlaySlotAnimationAsDynamicMontage(
			WeaponDefinition.FireAnimation,
			SlotName.IsNone() ? FName(TEXT("DefaultSlot")) : SlotName,
			FMath::Max(0.0f, WeaponDefinition.FireBlendInTime),
			FMath::Max(0.0f, WeaponDefinition.FireBlendOutTime),
			FirePlayRate,
			1);
	}
}

void UWeaponFireComponent::ApplyProceduralRecoil(const UWeaponDefinition& WeaponDefinition) const
{
	if (!OwnerCharacter)
	{
		return;
	}

	AGASPCharacter* GASPCharacter = Cast<AGASPCharacter>(OwnerCharacter);
	if (!GASPCharacter)
	{
		return;
	}

	FRotator SpineRotationImpulse = WeaponDefinition.ProceduralRecoilSpineRotation;
	SpineRotationImpulse.Yaw += FMath::FRandRange(
		-WeaponDefinition.ProceduralRecoilSpineYawRandom,
		WeaponDefinition.ProceduralRecoilSpineYawRandom);

	FVector RightHandOffsetImpulse = WeaponDefinition.ProceduralRecoilRightHandOffset;
	RightHandOffsetImpulse.Y += FMath::FRandRange(
		-WeaponDefinition.ProceduralRecoilHandLateralRandom,
		WeaponDefinition.ProceduralRecoilHandLateralRandom);

	FVector LeftHandOffsetImpulse = WeaponDefinition.ProceduralRecoilLeftHandOffset;
	LeftHandOffsetImpulse.Y += FMath::FRandRange(
		-WeaponDefinition.ProceduralRecoilHandLateralRandom * 0.5f,
		WeaponDefinition.ProceduralRecoilHandLateralRandom * 0.5f);

	GASPCharacter->AddProceduralRecoil(
		SpineRotationImpulse,
		RightHandOffsetImpulse,
		LeftHandOffsetImpulse,
		WeaponDefinition.ProceduralRecoilReturnSpeed);
}

USoundBase* UWeaponFireComponent::ResolveFireSound(const UWeaponDefinition& WeaponDefinition) const
{
	TArray<USoundBase*, TInlineAllocator<8>> ValidVariants;
	ValidVariants.Reserve(WeaponDefinition.FireSoundVariants.Num());

	for (USoundBase* Candidate : WeaponDefinition.FireSoundVariants)
	{
		if (IsValid(Candidate))
		{
			ValidVariants.Add(Candidate);
		}
	}

	if (ValidVariants.Num() > 0)
	{
		return ValidVariants[FMath::RandHelper(ValidVariants.Num())];
	}

	return WeaponDefinition.FireSound;
}

FVector UWeaponFireComponent::ResolveTracerImpactPoint(
	const UWeaponDefinition& WeaponDefinition,
	const FVector& SpawnLocation,
	const FVector& ShotDirection) const
{
	const FVector ResolvedShotDirection = ShotDirection.GetSafeNormal();
	if (!GetWorld() || ResolvedShotDirection.IsNearlyZero())
	{
		return SpawnLocation;
	}

	const FVector TraceEnd = SpawnLocation + (ResolvedShotDirection * WeaponDefinition.MaxAimTraceDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponFireTracerTrace), true, OwnerCharacter);
	QueryParams.AddIgnoredActor(OwnerCharacter);

	FHitResult HitResult;
	if (GetWorld()->LineTraceSingleByChannel(HitResult, SpawnLocation, TraceEnd, ECC_Visibility, QueryParams))
	{
		return HitResult.ImpactPoint;
	}

	return TraceEnd;
}

void UWeaponFireComponent::ConfigureWeaponNiagaraTrigger(UNiagaraComponent* NiagaraComponent, const FVector& ShotDirection) const
{
	if (!NiagaraComponent)
	{
		return;
	}

	const FVector ResolvedDirection = ShotDirection.GetSafeNormal();
	if (!ResolvedDirection.IsNearlyZero())
	{
		NiagaraComponent->SetVariableVec3(NiagaraUserDirectionName, ResolvedDirection);
	}

	NiagaraComponent->SetVariableBool(NiagaraUserTriggerName, true);
	NiagaraComponent->SetVariableFloat(NiagaraUserTriggerName, 1.0f);
}

void UWeaponFireComponent::PlayWeaponFeedback(
	const UWeaponDefinition& WeaponDefinition,
	UMeshComponent* HeldMesh,
	const FVector& SpawnLocation,
	const FVector& ShotDirection,
	const TArray<FVector>& TracerImpactPoints) const
{
	if (!GetWorld())
	{
		return;
	}

	if (WeaponDefinition.NiagaraMuzzleFlash)
	{
		UNiagaraComponent* MuzzleNiagaraComponent = nullptr;
		if (HeldMesh)
		{
			MuzzleNiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
				WeaponDefinition.NiagaraMuzzleFlash,
				HeldMesh,
				WeaponDefinition.MuzzleSocketName,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget,
				true,
				false);
		}
		else
		{
			MuzzleNiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				WeaponDefinition.NiagaraMuzzleFlash,
				SpawnLocation,
				ShotDirection.Rotation(),
				FVector(1.0f),
				true,
				false);
		}

		if (MuzzleNiagaraComponent)
		{
			ConfigureWeaponNiagaraTrigger(MuzzleNiagaraComponent, ShotDirection);
			MuzzleNiagaraComponent->Activate(true);
		}
	}
	else if (WeaponDefinition.MuzzleFlash)
	{
		if (HeldMesh)
		{
			UGameplayStatics::SpawnEmitterAttached(
				WeaponDefinition.MuzzleFlash,
				HeldMesh,
				WeaponDefinition.MuzzleSocketName,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget,
				true);
		}
		else
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), WeaponDefinition.MuzzleFlash, FTransform(SpawnLocation));
		}
	}

	if (WeaponDefinition.NiagaraTracer && TracerImpactPoints.Num() > 0)
	{
		if (UNiagaraComponent* TracerNiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			WeaponDefinition.NiagaraTracer,
			SpawnLocation,
			ShotDirection.Rotation(),
			FVector(1.0f),
			true,
			false))
		{
			TracerNiagaraComponent->SetVariableVec3(NiagaraUserMuzzlePositionName, SpawnLocation);
			UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayVector(
				TracerNiagaraComponent,
				NiagaraUserImpactPositionsName,
				TracerImpactPoints);
			ConfigureWeaponNiagaraTrigger(TracerNiagaraComponent, ShotDirection);
			TracerNiagaraComponent->Activate(true);
		}
	}

	if (WeaponDefinition.NiagaraShellEject)
	{
		const FName ShellEjectSocketName = WeaponDefinition.ShellEjectSocketName.IsNone()
			                                   ? WeaponDefinition.MuzzleSocketName
			                                   : WeaponDefinition.ShellEjectSocketName;

		UNiagaraComponent* ShellEjectNiagaraComponent = nullptr;
		if (HeldMesh && HeldMesh->DoesSocketExist(ShellEjectSocketName))
		{
			ShellEjectNiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
				WeaponDefinition.NiagaraShellEject,
				HeldMesh,
				ShellEjectSocketName,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget,
				true,
				false);
		}
		else
		{
			ShellEjectNiagaraComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				GetWorld(),
				WeaponDefinition.NiagaraShellEject,
				SpawnLocation,
				ShotDirection.Rotation(),
				FVector(1.0f),
				true,
				false);
		}

		if (ShellEjectNiagaraComponent)
		{
			if (WeaponDefinition.ShellEjectStaticMesh)
			{
				ShellEjectNiagaraComponent->SetVariableStaticMesh(
					NiagaraUserShellEjectStaticMeshName,
					WeaponDefinition.ShellEjectStaticMesh);
			}

			ConfigureWeaponNiagaraTrigger(ShellEjectNiagaraComponent, ShotDirection);
			ShellEjectNiagaraComponent->Activate(true);
		}
	}

	if (USoundBase* FireSound = ResolveFireSound(WeaponDefinition))
	{
		const float PitchMin = FMath::Max(0.01f, WeaponDefinition.FireSoundPitchMin);
		const float PitchMax = FMath::Max(PitchMin, WeaponDefinition.FireSoundPitchMax);
		const float Pitch = FMath::FRandRange(PitchMin, PitchMax);
		const float Volume = FMath::Max(0.0f, WeaponDefinition.FireSoundVolumeMultiplier);

		UAudioComponent* FireAudioComponent = nullptr;
		if (HeldMesh && HeldMesh->DoesSocketExist(WeaponDefinition.MuzzleSocketName))
		{
			FireAudioComponent = UGameplayStatics::SpawnSoundAttached(
				FireSound,
				HeldMesh,
				WeaponDefinition.MuzzleSocketName,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::SnapToTarget,
				false,
				Volume,
				Pitch);
		}

		if (!FireAudioComponent)
		{
			const UObject* AudioWorldContext = OwnerCharacter ? static_cast<const UObject*>(OwnerCharacter.Get()) : GetWorld();
			FireAudioComponent = UGameplayStatics::SpawnSoundAtLocation(
				AudioWorldContext,
				FireSound,
				SpawnLocation,
				FRotator::ZeroRotator,
				Volume,
				Pitch);
		}

		if (FireAudioComponent && !WeaponDefinition.FireSoundTriggerParameter.IsNone())
		{
			FireAudioComponent->SetTriggerParameter(WeaponDefinition.FireSoundTriggerParameter);
		}
	}

	ApplyProceduralRecoil(WeaponDefinition);

	if (APlayerController* PlayerController = Cast<APlayerController>(OwnerCharacter->GetController()))
	{
		PlayerController->AddPitchInput(-WeaponDefinition.CameraPitchKick);
		PlayerController->AddYawInput(FMath::FRandRange(-WeaponDefinition.CameraYawKick, WeaponDefinition.CameraYawKick));

		if (WeaponDefinition.FireCameraShake && PlayerController->PlayerCameraManager)
		{
			PlayerController->PlayerCameraManager->StartCameraShake(WeaponDefinition.FireCameraShake, WeaponDefinition.FireCameraShakeScale);
		}
	}
}

void UWeaponFireComponent::PlayAirborneFireAnimation(const UWeaponDefinition& WeaponDefinition) const
{
	if (!IsAirborne())
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter && OwnerCharacter->GetMesh()
		                             ? OwnerCharacter->GetMesh()->GetAnimInstance()
		                             : nullptr;
	if (!IsValid(AnimInstance))
	{
		return;
	}

	if (IsValid(WeaponDefinition.AirborneFireMontage))
	{
		AnimInstance->Montage_Play(WeaponDefinition.AirborneFireMontage, WeaponDefinition.AirborneFirePlayRate);
		return;
	}

	if (IsValid(WeaponDefinition.AirborneFireAnimation))
	{
		const FName SlotName = ResolveRuntimeSlotName(WeaponDefinition.AirborneFireSlotName);
		AnimInstance->PlaySlotAnimationAsDynamicMontage(
			WeaponDefinition.AirborneFireAnimation,
			SlotName.IsNone() ? FName(TEXT("DefaultSlot")) : SlotName,
			0.05f,
			0.1f,
			WeaponDefinition.AirborneFirePlayRate,
			1);
	}
}

bool UWeaponFireComponent::IsAirborne() const
{
	const UCharacterMovementComponent* CharacterMovement = OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;
	return CharacterMovement && CharacterMovement->IsFalling();
}

bool UWeaponFireComponent::IsMovementFireBlocked() const
{
	if (IsAirborne())
	{
		return true;
	}

	const AGASPCharacter* GASPCharacter = Cast<AGASPCharacter>(OwnerCharacter);
	return GASPCharacter && GASPCharacter->IsDoingTraversal();
}

UMeshComponent* UWeaponFireComponent::GetHeldMesh() const
{
	if (!OwnerCharacter || !OwnerCharacter->GetClass()->ImplementsInterface(UGASPHeldObjectInterface::StaticClass()))
	{
		return nullptr;
	}

	return IGASPHeldObjectInterface::Execute_GetHeldObject(OwnerCharacter);
}

void UWeaponFireComponent::StopAutomaticFire()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(AutomaticFireTimerHandle);
	}
}

void UWeaponFireComponent::FinishReload(const bool bApplyAmmo)
{
	const bool bWasReloading = bIsReloading;
	bIsReloading = false;
	ActiveReloadMontage = nullptr;
	UWeaponDefinition* ReloadWeapon = PendingReloadWeapon.Get();
	PendingReloadWeapon = nullptr;

	if (bWasReloading)
	{
		OnReloadStateChanged.Broadcast(false);
	}

	if (bApplyAmmo && WeaponInventoryComponent && (!ReloadWeapon || WeaponInventoryComponent->GetActiveWeapon() == ReloadWeapon))
	{
		WeaponInventoryComponent->ReloadActiveWeapon();
	}
}

void UWeaponFireComponent::ClearReloadEndDelegate(UAnimInstance* AnimInstance)
{
	if (!IsValid(AnimInstance) || !IsValid(ActiveReloadMontage))
	{
		return;
	}

	FOnMontageEnded EndDelegate;
	AnimInstance->Montage_SetEndDelegate(EndDelegate, ActiveReloadMontage);
}

UAnimMontage* UWeaponFireComponent::PlayReloadAnimation(const UWeaponDefinition& WeaponDefinition, UAnimInstance* AnimInstance)
{
	if (!IsValid(AnimInstance))
	{
		return nullptr;
	}

	if (IsValid(WeaponDefinition.ReloadMontage))
	{
		const float Duration = AnimInstance->Montage_Play(WeaponDefinition.ReloadMontage, WeaponDefinition.ReloadPlayRate);
		return Duration > 0.0f ? WeaponDefinition.ReloadMontage : nullptr;
	}

	if (IsValid(WeaponDefinition.ReloadAnimation))
	{
		const FName SlotName = ResolveRuntimeSlotName(WeaponDefinition.ReloadSlotName);
		return AnimInstance->PlaySlotAnimationAsDynamicMontage(
			WeaponDefinition.ReloadAnimation,
			SlotName.IsNone() ? FName(TEXT("DefaultSlot")) : SlotName,
			0.15f,
			0.15f,
			WeaponDefinition.ReloadPlayRate,
			1);
	}

	return nullptr;
}

void UWeaponFireComponent::OnReloadMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage != ActiveReloadMontage)
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter && OwnerCharacter->GetMesh()
		                             ? OwnerCharacter->GetMesh()->GetAnimInstance()
		                             : nullptr;
	if (AnimInstance)
	{
		ClearReloadEndDelegate(AnimInstance);
	}

	FinishReload(!bInterrupted);
}

void UWeaponFireComponent::HandleActiveWeaponChanged(UWeaponDefinition* OldWeapon, UWeaponDefinition* NewWeapon, int32 NewActiveSlotIndex)
{
	StopFireInput();

	if (!bIsReloading)
	{
		return;
	}

	UAnimInstance* AnimInstance = OwnerCharacter && OwnerCharacter->GetMesh()
		                             ? OwnerCharacter->GetMesh()->GetAnimInstance()
		                             : nullptr;
	if (AnimInstance)
	{
		ClearReloadEndDelegate(AnimInstance);

		if (IsValid(ActiveReloadMontage))
		{
			AnimInstance->Montage_Stop(0.15f, ActiveReloadMontage);
		}
	}

	FinishReload(false);
}

