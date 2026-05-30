#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "VehicleBreakablePropManagerActor.generated.h"

class ACitySampleVehicleBase;
class AStaticMeshActor;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPrimitiveComponent;
class USkeletalMeshComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

struct FVehicleBreakablePropEntry
{
	TWeakObjectPtr<UPrimitiveComponent> Component;
	TWeakObjectPtr<UPrimitiveComponent> ProxyComponent;
	TWeakObjectPtr<AActor> Owner;
	TWeakObjectPtr<UStaticMesh> StaticMesh;
	FTransform WorldTransform = FTransform::Identity;
	FBox WorldBounds = FBox(ForceInit);
	int32 InstanceIndex = INDEX_NONE;
	bool bInstanced = false;
	bool bBroken = false;
};

USTRUCT()
struct FVehicleBreakablePropProxyRecord
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	TObjectPtr<UBoxComponent> ProxyComponent = nullptr;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	TObjectPtr<UPrimitiveComponent> SourceComponent = nullptr;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	FTransform SourceTransform = FTransform::Identity;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	FVector BoxExtent = FVector::ZeroVector;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	int32 SourceInstanceIndex = INDEX_NONE;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	bool bSourceInstanced = false;

	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props")
	bool bBroken = false;
};

UCLASS(Blueprintable)
class CITYSAMPLE_API AVehicleBreakablePropManagerActor : public AActor
{
	GENERATED_BODY()

public:
	AVehicleBreakablePropManagerActor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Vehicle Breakable Props")
	void GenerateBreakablePropCollisionProxies();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Vehicle Breakable Props")
	void ClearBreakablePropCollisionProxies();

	UFUNCTION(BlueprintPure, Category = "Vehicle Breakable Props")
	int32 GetRegisteredPropCount() const { return RegisteredProps.Num(); }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Scan", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float ScanRadius = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Scan", meta = (ClampMin = "100.0", ForceUnits = "cm"))
	float SpatialCellSize = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Editor Proxies", meta = (ClampMin = "1"))
	int32 MaxGeneratedProxyCount = 30000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Editor Proxies", meta = (ClampMin = "1.0"))
	float ProxyExtentPadding = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter")
	bool bAllowSmallMeshFallback = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float SmallPropMaxExtent = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float ExplicitPropMaxExtent = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float CollisionProxyMaxExtent = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter")
	TArray<FString> IncludeNameTokens;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Filter")
	TArray<FString> ExcludeNameTokens;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MinBreakSpeed = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float VehicleCheckIntervalSeconds = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float FrontProbeLength = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float LateralPadding = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float VerticalPadding = 55.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle")
	bool bOnlyPlayerDrivenVehicles = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Vehicle", meta = (ClampMin = "1"))
	int32 MaxBreaksPerTick = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debug")
	bool bLogProbeDiagnostics = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float DebrisLifetime = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0"))
	float LinearImpulseScale = 0.42f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MinLinearVelocityChange = 260.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MaxLinearVelocityChange = 1850.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0"))
	float UpwardVelocityChangeScale = 0.20f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float MaxUpwardVelocityChange = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vehicle Breakable Props|Debris", meta = (ClampMin = "0.0"))
	float AngularVelocityChange = 720.0f;

private:
	void ConfigureGeneratedProxyCollision(UBoxComponent* ProxyComponent) const;
	void RegisterGeneratedProxyRecordsForRuntime();
	bool TryCreateGeneratedProxyRecord(UStaticMeshComponent* SourceComponent, const FTransform& SourceTransform, const FBox& WorldBounds, int32 SourceInstanceIndex, bool bSourceInstanced);
	bool ShouldRegisterComponent(const UStaticMeshComponent* StaticMeshComponent, const UStaticMesh* StaticMesh, const FVector& WorldExtent) const;
	bool IsLikelyWorldCollisionProxy(const UPrimitiveComponent* Component) const;
	bool ContainsAnyToken(const FString& Value, const TArray<FString>& Tokens) const;
	FString BuildComponentSearchText(const UStaticMeshComponent* StaticMeshComponent, const UStaticMesh* StaticMesh) const;
	bool IsInsideScanRadius(const FVector& WorldLocation) const;
	FBox BuildStaticMeshWorldBounds(const UStaticMesh* StaticMesh, const FTransform& WorldTransform) const;

	void RebuildSpatialGrid();
	void AddEntryToSpatialGrid(const int32 EntryIndex);
	FIntVector ToGridCell(const FVector& WorldLocation) const;
	void GatherGridCandidates(const FBox& QueryBounds, TSet<int32>& OutCandidateIndices) const;

	void RunVehicleBreakableUpdate();
	void EvaluateVehicleImpacts(float DeltaSeconds);
	FVector ResolveVehicleVelocity(ACitySampleVehicleBase* Vehicle, float DeltaSeconds);
	bool ResolveVehicleProbeBounds(ACitySampleVehicleBase* Vehicle, const FVector& VehicleDirection, const FVector& VehicleRight, FVector& OutOrigin, float& OutHalfLength, float& OutHalfWidth, float& OutHalfHeight) const;
	bool IsEntryInsideVehicleProbe(const FVehicleBreakablePropEntry& Entry, const FVector& VehicleOrigin, const FVector& VehicleDirection, const FVector& VehicleRight, float VehicleHalfLength, float VehicleHalfWidth, float VehicleHalfHeight, float& OutForwardDistance) const;
	bool TryBreakEntry(const int32 EntryIndex, ACitySampleVehicleBase* Vehicle, const FVector& VehicleVelocity, bool& bOutNeedsRegistryRebuild);
	AStaticMeshActor* SpawnDebrisActor(UStaticMesh* StaticMesh, const FTransform& SourceTransform, const FVector& VehicleVelocity);
	float ProjectExtentOntoAxis(const FVector& Axis, const FVector& BoxExtent) const;

private:
	TArray<FVehicleBreakablePropEntry> RegisteredProps;
	UPROPERTY(VisibleInstanceOnly, Category = "Vehicle Breakable Props|Editor Proxies")
	TArray<FVehicleBreakablePropProxyRecord> GeneratedProxyRecords;

	TMap<FIntVector, TArray<int32>> SpatialGrid;
	TMap<TWeakObjectPtr<ACitySampleVehicleBase>, FVector> LastVehicleLocations;
	FTimerHandle VehicleBreakableUpdateTimerHandle;
	double LastVehicleUpdateTimeSeconds = -1000.0;
};
