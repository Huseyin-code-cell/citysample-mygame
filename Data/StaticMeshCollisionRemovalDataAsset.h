#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "StaticMeshCollisionRemovalDataAsset.generated.h"

class UStaticMesh;

UCLASS(BlueprintType, DisplayName = "Static Mesh Collision Removal Data Asset")
class CITYSAMPLE_API UStaticMeshCollisionRemovalDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Static Mesh Collision")
	void RemoveCollisionFromStaticMeshes();

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Static Mesh Collision")
	void ClearStaticMeshList();
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category = "Static Mesh Collision")
	TArray<TSoftObjectPtr<UStaticMesh>> StaticMeshes;

	UPROPERTY(EditAnywhere, Category = "Static Mesh Collision")
	bool bRemoveSimpleCollision = true;

	UPROPERTY(EditAnywhere, Category = "Static Mesh Collision")
	bool bDisableCookedCollisionData = true;

	UPROPERTY(EditAnywhere, Category = "Static Mesh Collision")
	bool bResetCollisionComplexityToProjectDefault = true;

	UPROPERTY(EditAnywhere, Category = "Static Mesh Collision")
	bool bRemoveNavigationCollisionData = true;

	UPROPERTY(VisibleAnywhere, Transient, Category = "Last Run")
	int32 LastProcessedMeshCount = 0;

	UPROPERTY(VisibleAnywhere, Transient, Category = "Last Run")
	int32 LastModifiedMeshCount = 0;

	UPROPERTY(VisibleAnywhere, Transient, Category = "Last Run")
	int32 LastSkippedMeshCount = 0;

	UPROPERTY(VisibleAnywhere, Transient, Category = "Last Run", meta = (MultiLine = "true"))
	FString LastRunSummary;
#endif

private:
#if WITH_EDITOR
	void ResetLastRunStats();
#endif
};
