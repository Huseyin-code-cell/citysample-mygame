#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGameRuntimeFXDataAssets.generated.h"

class AActor;
class UCameraShakeBase;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;

UCLASS(BlueprintType)
class CITYSAMPLE_API UMyCombatImpactFXDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood")
	TObjectPtr<UNiagaraSystem> BloodImpactVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood")
	TObjectPtr<UNiagaraSystem> BloodGroundVFX = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Blood", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float BloodGroundOffsetZ = 85.0f;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UMyVehicleGlassDamageDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Glass")
	TSubclassOf<AActor> WeaponTraceActorClass;
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FMyVehicleExplosionWreckMeshEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wreck")
	FName VehicleAssetId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wreck")
	TObjectPtr<UStaticMesh> WreckMesh = nullptr;
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UMyVehicleExplosionVisualsDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> SmokeEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> FireEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects")
	TObjectPtr<UNiagaraSystem> ExplosionEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> FireLoopSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ExplosionSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSubclassOf<UCameraShakeBase> ExplosionCameraShakeClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wreck")
	TArray<FMyVehicleExplosionWreckMeshEntry> WreckMeshes;

	UStaticMesh* ResolveWreckMesh(FName VehicleAssetId) const;
};
