#include "MyGame/BaseBuilding/Actors/BaseBuildingPreviewActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

ABaseBuildingPreviewActor::ABaseBuildingPreviewActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetCanBeDamaged(false);

	SceneRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRootComponent);

	PreviewMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PreviewMesh"));
	PreviewMeshComponent->SetupAttachment(SceneRootComponent);
	PreviewMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PreviewMeshComponent->SetGenerateOverlapEvents(false);
	PreviewMeshComponent->SetCastShadow(false);
	PreviewMeshComponent->SetForceDisableNanite(true);
	PreviewMeshComponent->bRenderCustomDepth = true;
}

void ABaseBuildingPreviewActor::SetPreviewMesh(UStaticMesh* InMesh)
{
	if (PreviewMeshComponent)
	{
		PreviewMeshComponent->SetStaticMesh(InMesh);
		PreviewMeshComponent->SetForceDisableNanite(true);
		PreviewMeshComponent->SetOverlayMaterial(nullptr);
		RuntimePreviewMaterials.Reset();
		RebuildPreviewMaterials();
	}
}

void ABaseBuildingPreviewActor::SetPreviewOverlayMaterial(UMaterialInterface* InOverlayMaterial)
{
	PreviewOverlayMaterial = InOverlayMaterial;
	RuntimePreviewMaterials.Reset();

	if (PreviewMeshComponent)
	{
		PreviewMeshComponent->SetForceDisableNanite(true);
		PreviewMeshComponent->SetOverlayMaterial(nullptr);
		PreviewMeshComponent->EmptyOverrideMaterials();
	}

	RebuildPreviewMaterials();
}

void ABaseBuildingPreviewActor::SetPreviewColor(const FLinearColor& InColor)
{
	if (!PreviewMeshComponent)
	{
		return;
	}

	CurrentPreviewColor = InColor;
	if (PreviewOverlayMaterial)
	{
		if (RuntimePreviewMaterials.Num() == 0)
		{
			RebuildPreviewMaterials();
		}

		if (RuntimePreviewMaterials.Num() > 0)
		{
			ApplyPreviewColorToRuntimeMaterials();
			return;
		}
	}

	PreviewMeshComponent->SetVectorParameterValueOnMaterials(TEXT("HologramColor"), FVector(InColor.R, InColor.G, InColor.B));
	PreviewMeshComponent->SetVectorParameterValueOnMaterials(TEXT("BaseColor"), FVector(InColor.R, InColor.G, InColor.B));
	PreviewMeshComponent->SetScalarParameterValueOnMaterials(TEXT("Opacity"), FMath::Clamp(InColor.A, 0.05f, 1.0f));
}

void ABaseBuildingPreviewActor::RebuildPreviewMaterials()
{
	if (!PreviewMeshComponent || !PreviewOverlayMaterial)
	{
		return;
	}

	RuntimePreviewMaterials.Reset();
	const int32 MaterialCount = PreviewMeshComponent->GetNumMaterials();
	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		UMaterialInstanceDynamic* RuntimeMaterial = UMaterialInstanceDynamic::Create(PreviewOverlayMaterial, this);
		if (!RuntimeMaterial)
		{
			continue;
		}

		RuntimePreviewMaterials.Add(RuntimeMaterial);
		PreviewMeshComponent->SetMaterial(MaterialIndex, RuntimeMaterial);
	}

	ApplyPreviewColorToRuntimeMaterials();
}

void ABaseBuildingPreviewActor::ApplyPreviewColorToRuntimeMaterials()
{
	const float Opacity = FMath::Clamp(CurrentPreviewColor.A, 0.05f, 1.0f);
	for (UMaterialInstanceDynamic* RuntimeMaterial : RuntimePreviewMaterials)
	{
		if (!RuntimeMaterial)
		{
			continue;
		}

		RuntimeMaterial->SetVectorParameterValue(TEXT("HologramColor"), CurrentPreviewColor);
		RuntimeMaterial->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	}
}
