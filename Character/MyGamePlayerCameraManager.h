#pragma once

#include "CoreMinimal.h"
#include "Camera/CitySamplePlayerCameraManager.h"
#include "MyGamePlayerCameraManager.generated.h"

class ACitySampleVehicleBase;
class UCitySampleCam_Driving;

UCLASS()
class CITYSAMPLE_API AMyGamePlayerCameraManager : public ACitySamplePlayerCameraManager
{
	GENERATED_BODY()

public:
	AMyGamePlayerCameraManager(const FObjectInitializer& ObjectInitializer);

	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

private:
	void UpdateVehicleViewTarget(ACitySampleVehicleBase& Vehicle, FTViewTarget& OutVT, float DeltaTime);
	void DeactivateVehicleCameraMode();

	UPROPERTY(Transient)
	TObjectPtr<UCitySampleCam_Driving> VehicleDrivingCameraMode = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> VehicleDrivingViewTarget = nullptr;

	UPROPERTY()
	TSubclassOf<UCitySampleCam_Driving> VehicleDrivingCameraModeClass;
};
