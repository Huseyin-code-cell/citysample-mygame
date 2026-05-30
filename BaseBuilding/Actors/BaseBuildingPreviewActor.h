#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BaseBuildingPreviewActor.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(NotBlueprintable, meta = (DisplayName = "Us Bina Onizleme Aktoru"))
class CITYSAMPLE_API ABaseBuildingPreviewActor : public AActor
{
	GENERATED_BODY()

public:
	ABaseBuildingPreviewActor();

	void SetPreviewMesh(UStaticMesh* InMesh);
	void SetPreviewOverlayMaterial(UMaterialInterface* InOverlayMaterial);
	void SetPreviewColor(const FLinearColor& InColor);

	UStaticMeshComponent* GetPreviewMeshComponent() const { return PreviewMeshComponent; }

private:
	void RebuildPreviewMaterials();
	void ApplyPreviewColorToRuntimeMaterials();

	UPROPERTY(VisibleAnywhere, Category = "Bilesenler")
	TObjectPtr<USceneComponent> SceneRootComponent = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Bilesenler")
	TObjectPtr<UStaticMeshComponent> PreviewMeshComponent = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PreviewOverlayMaterial = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RuntimePreviewMaterials;

	UPROPERTY(Transient)
	FLinearColor CurrentPreviewColor = FLinearColor(0.0f, 0.86f, 1.0f, 0.35f);
};
