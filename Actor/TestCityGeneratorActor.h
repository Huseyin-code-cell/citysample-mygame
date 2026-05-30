#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TestCityGeneratorActor.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMesh;

UCLASS(Blueprintable)
class CITYSAMPLE_API ATestCityGeneratorActor : public AActor
{
	GENERATED_BODY()

public:
	ATestCityGeneratorActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Test City")
	void RegenerateCity();

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Test City")
	void RandomizeSeed();

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Test City")
	void ClearGeneratedCity();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BuildingInstances = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> RoadInstances = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Mesh")
	TObjectPtr<UStaticMesh> BuildingMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Mesh")
	TObjectPtr<UStaticMesh> RoadMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "0"))
	int32 Seed = 20260517;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "1", ClampMax = "32"))
	int32 BlocksX = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "1", ClampMax = "32"))
	int32 BlocksY = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "1", ClampMax = "12"))
	int32 LotsPerBlockX = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "1", ClampMax = "12"))
	int32 LotsPerBlockY = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "0.0", ClampMax = "0.85"))
	float EmptyLotChance = 0.12f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TallBuildingChance = 0.18f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "200.0", Units = "cm"))
	float LotSize = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "200.0", Units = "cm"))
	float StreetWidth = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "100.0", Units = "cm"))
	float MinBuildingFootprint = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "100.0", Units = "cm"))
	float MaxBuildingFootprint = 780.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "100.0", Units = "cm"))
	float MinBuildingHeight = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "100.0", Units = "cm"))
	float MaxBuildingHeight = 3200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Size", meta = (ClampMin = "1.0"))
	float TallBuildingHeightMultiplier = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Roads")
	bool bGenerateRoadVisuals = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Roads", meta = (ClampMin = "1.0", Units = "cm"))
	float RoadVisualHeight = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Placement")
	bool bCenterCityOnActor = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Generation")
	bool bGenerateOnConstruction = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Collision")
	bool bBuildingCollision = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Collision")
	bool bRoadCollision = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Test City|Collision")
	bool bAffectNavigation = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City|Stats")
	int32 LastGeneratedBuildingCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City|Stats")
	int32 LastGeneratedRoadCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Test City|Stats")
	FVector2D LastGeneratedCitySize = FVector2D::ZeroVector;

private:
	void RebuildCity();
	void ConfigureInstancedComponent(UHierarchicalInstancedStaticMeshComponent& Component, UStaticMesh* Mesh, bool bEnableCollision) const;
	void AddBuildingInstance(const FVector& LocalLocation, const FVector& DesiredSize);
	void AddRoadInstance(const FVector& LocalLocation, const FVector& DesiredSize);
	FVector BuildMeshScaleForSize(const UStaticMesh* Mesh, const FVector& DesiredSize) const;
};
