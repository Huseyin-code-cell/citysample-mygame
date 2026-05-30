#pragma once

#include "Components/GASPCharacterMovementComponent.h"
#include "MyGASPCharacterMovementComponent.generated.h"

UCLASS()
class CITYSAMPLE_API UMyGASPCharacterMovementComponent : public UGASPCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Movement|Block React")
	bool WasSlideAlongSurfaceBlockedRecently(float Tolerance = 0.01f) const;

	UFUNCTION(BlueprintPure, Category = "Movement|Block React")
	float GetLastSlideAlongSurfaceBlockSide() const { return LastSlideAlongSurfaceBlockSide; }

	UFUNCTION(BlueprintPure, Category = "Movement|Block React")
	bool WasLastSlideAlongSurfaceCharacter() const { return bLastSurfaceWasCharacter; }

protected:
	virtual float SlideAlongSurface(const FVector& Delta, float Time, const FVector& Normal, FHitResult& Hit, bool bHandleImpact) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React", meta = (ClampMin = "0.0"))
	float MinHorizontalSurfaceSlideAngle = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React", meta = (ClampMin = "0.0"))
	float MinHorizontalSurfaceSlideAngleCharacter = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Block React", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinBlockSideMagnitude = 0.15f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Movement|Block React")
	bool bLastSurfaceWasCharacter = false;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Movement|Block React")
	float LastSlideAlongSurfaceBlockSide = 0.0f;

private:
	float TimeLastSlideAlongSurfaceBlock = -1000.0f;
};
