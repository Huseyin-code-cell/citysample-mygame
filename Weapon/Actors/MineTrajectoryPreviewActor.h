#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStaticsTypes.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "MineTrajectoryPreviewActor.generated.h"

class UInstancedStaticMeshComponent;
class UNiagaraComponent;
class USceneComponent;
class USplineMeshComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class CITYSAMPLE_API AMineTrajectoryPreviewActor : public AActor
{
	GENERATED_BODY()

public:
	AMineTrajectoryPreviewActor();

	UFUNCTION(BlueprintCallable, Category = "Mine|Preview")
	void UpdatePreview(const FWeaponMineConfig& Config, const FPredictProjectilePathResult& PathResult, bool bValidLanding);

	UFUNCTION(BlueprintCallable, Category = "Mine|Preview")
	void HidePreview();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UInstancedStaticMeshComponent> DotInstances = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|Preview")
	TObjectPtr<UStaticMeshComponent> LandingMarker = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	TObjectPtr<UNiagaraComponent> TrajectoryNiagaraComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mine|Preview|Niagara")
	TObjectPtr<UNiagaraComponent> LandingNiagaraComponent = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineMeshComponent>> RibbonSegments;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> DefaultRibbonMesh = nullptr;

private:
	void ApplyPreviewMeshes(const FWeaponMineConfig& Config);
	void UpdateMeshPreview(const FWeaponMineConfig& Config, const FPredictProjectilePathResult& PathResult, bool bValidLanding);
	bool UpdateSplineRibbonPreview(const FWeaponMineConfig& Config, const FPredictProjectilePathResult& PathResult, bool bValidLanding);
	void UpdateNiagaraPreview(const FWeaponMineConfig& Config, const FPredictProjectilePathResult& PathResult, bool bValidLanding);
	USplineMeshComponent* GetOrCreateRibbonSegment(int32 SegmentIndex);
	void HideDotPreview();
	void HideRibbonPreview();
	void HideMeshPreview();
	void HideNiagaraPreview();
	TArray<FVector> BuildSampledPathPoints(const FPredictProjectilePathResult& PathResult, int32 MaxPointCount) const;
};
