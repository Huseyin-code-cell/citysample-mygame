#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MazeGeneratorActor.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;
class UStaticMesh;

UENUM(BlueprintType)
enum class EMazeBoundarySide : uint8
{
	North UMETA(DisplayName = "North"),
	East UMETA(DisplayName = "East"),
	South UMETA(DisplayName = "South"),
	West UMETA(DisplayName = "West"),
	Random UMETA(DisplayName = "Random")
};

UENUM(BlueprintType)
enum class EMazeExitRule : uint8
{
	OppositeEntrance UMETA(DisplayName = "Opposite Entrance"),
	RandomDifferentSide UMETA(DisplayName = "Random Different Side"),
	North UMETA(DisplayName = "North"),
	East UMETA(DisplayName = "East"),
	South UMETA(DisplayName = "South"),
	West UMETA(DisplayName = "West")
};

UCLASS(Blueprintable)
class CITYSAMPLE_API AMazeGeneratorActor : public AActor
{
	GENERATED_BODY()

public:
	AMazeGeneratorActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Maze")
	void RegenerateMaze();

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Maze")
	void RandomizeSeed();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Maze")
	TObjectPtr<USceneComponent> SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Maze")
	TObjectPtr<UInstancedStaticMeshComponent> WallInstances = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Mesh")
	TObjectPtr<UStaticMesh> WallMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation", meta = (ClampMin = "0"))
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation", meta = (ClampMin = "2", ClampMax = "128"))
	int32 Rows = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation", meta = (ClampMin = "2", ClampMax = "128"))
	int32 Columns = 14;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation")
	EMazeBoundarySide EntranceSide = EMazeBoundarySide::Random;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation")
	EMazeExitRule ExitRule = EMazeExitRule::OppositeEntrance;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation", meta = (ClampMin = "0.0", ClampMax = "0.75"))
	float ExtraOpeningChance = 0.08f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Size", meta = (ClampMin = "50.0", Units = "cm"))
	float CellSize = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Size", meta = (ClampMin = "1.0", Units = "cm"))
	float WallThickness = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Size", meta = (ClampMin = "50.0", Units = "cm"))
	float WallHeight = 320.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Placement")
	bool bCenterMazeOnActor = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Maze|Generation")
	bool bGenerateOnConstruction = true;

private:
	void RebuildMaze();
	void AddWallInstance(const FVector& LocalLocation, const FVector& DesiredSize);
	FVector BuildMeshScaleForSize(const FVector& DesiredSize) const;
};
