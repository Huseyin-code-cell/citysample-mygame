#include "MyGame/Weapon/Systems/VehicleDamageBlueprintBridge.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "MyGame/Data/MyGameRuntimeFXDataAssets.h"
#include "MyGame/Data/MyGameRuntimeFXSettings.h"
#include "UObject/Class.h"
#include "Vehicles/CitySampleVehicleBase.h"

namespace VehicleDamageBlueprintBridge
{
namespace
{
	constexpr float WeaponTraceSpawnOffset = 50.0f;
	const FName ShootFunctionName(TEXT("Shoot"));

	ACitySampleVehicleBase* ResolveVehicleActor(AActor* HitActor)
	{
		AActor* Candidate = HitActor;

		for (int32 Depth = 0; IsValid(Candidate) && Depth < 8; ++Depth)
		{
			if (ACitySampleVehicleBase* VehicleActor = Cast<ACitySampleVehicleBase>(Candidate))
			{
				return VehicleActor;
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

		return nullptr;
	}

	bool IsSpawnableWeaponTraceClass(const UClass* WeaponTraceClass)
	{
		return IsValid(WeaponTraceClass) &&
			WeaponTraceClass->IsChildOf(AActor::StaticClass()) &&
			!WeaponTraceClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists);
	}

	UClass* ResolveWeaponTraceClass()
	{
		const UMyGameRuntimeFXSettings* RuntimeFXSettings = UMyGameRuntimeFXSettings::Get();
		const UMyVehicleGlassDamageDataAsset* GlassDamageData = RuntimeFXSettings
			? RuntimeFXSettings->LoadVehicleGlassDamage()
			: nullptr;
		UClass* WeaponTraceClass = GlassDamageData ? GlassDamageData->WeaponTraceActorClass.Get() : nullptr;
		return IsSpawnableWeaponTraceClass(WeaponTraceClass) ? WeaponTraceClass : nullptr;
	}

	bool CanCallShootFunction(const UFunction* ShootFunction)
	{
		return ShootFunction && ShootFunction->NumParms == 0 && ShootFunction->ParmsSize == 0;
	}
}

bool TryApplyVehicleWeaponTrace(UWorld* World, const FHitResult& HitResult, const FVector& ShotDirection)
{
	if (!World)
	{
		return false;
	}

	ACitySampleVehicleBase* VehicleActor = ResolveVehicleActor(HitResult.GetActor());
	if (!VehicleActor && HitResult.GetComponent())
	{
		VehicleActor = ResolveVehicleActor(HitResult.GetComponent()->GetOwner());
	}

	if (!IsValid(VehicleActor))
	{
		return false;
	}

	UClass* WeaponTraceClass = ResolveWeaponTraceClass();
	if (!IsValid(WeaponTraceClass))
	{
		return false;
	}

	FVector TraceDirection = ShotDirection.GetSafeNormal();
	if (TraceDirection.IsNearlyZero())
	{
		TraceDirection = (HitResult.TraceEnd - HitResult.TraceStart).GetSafeNormal();
	}
	if (TraceDirection.IsNearlyZero())
	{
		TraceDirection = -HitResult.ImpactNormal.GetSafeNormal();
	}
	if (TraceDirection.IsNearlyZero())
	{
		return false;
	}

	const FVector SpawnLocation = HitResult.ImpactPoint - (TraceDirection * WeaponTraceSpawnOffset);
	const FRotator SpawnRotation = TraceDirection.Rotation();
	if (SpawnLocation.ContainsNaN() || SpawnRotation.ContainsNaN())
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = VehicleActor;
	APawn* InstigatorPawn = VehicleActor->GetInstigator();
	SpawnParams.Instigator = IsValid(InstigatorPawn) ? InstigatorPawn : nullptr;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.ObjectFlags |= RF_Transient;

	AActor* WeaponTraceActor = World->SpawnActor<AActor>(WeaponTraceClass, SpawnLocation, SpawnRotation, SpawnParams);
	if (!IsValid(WeaponTraceActor))
	{
		return false;
	}

	if (UFunction* ShootFunction = WeaponTraceActor->FindFunction(ShootFunctionName))
	{
		if (CanCallShootFunction(ShootFunction))
		{
			WeaponTraceActor->ProcessEvent(ShootFunction, nullptr);
			WeaponTraceActor->Destroy();
			return true;
		}
	}

	WeaponTraceActor->Destroy();
	return false;
}
}
