#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CodexMinimapBoundsActor.generated.h"

class UBoxComponent;
class UCodexMinimapMapDataAsset;

UCLASS(Blueprintable)
class CITYSAMPLE_API ACodexMinimapBoundsActor : public AActor
{
	GENERATED_BODY()

public:
	ACodexMinimapBoundsActor();

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|Bounds")
	FVector2D GetBoundsCenter2D() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|Bounds")
	FVector2D GetBoundsSize2D() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|Bounds")
	FVector2D GetBoundsMin2D() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|Bounds")
	FVector2D GetBoundsMax2D() const;

	UFUNCTION(BlueprintPure, Category = "Codex|HUD|Minimap|Bounds")
	float GetSquareCaptureOrthoWidth() const;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Codex|HUD|Minimap|Bounds")
	void ApplyBoundsToMapData();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Bounds")
	TObjectPtr<UBoxComponent> BoundsBox = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|HUD|Minimap|Bounds")
	TObjectPtr<UCodexMinimapMapDataAsset> MapData = nullptr;
};
