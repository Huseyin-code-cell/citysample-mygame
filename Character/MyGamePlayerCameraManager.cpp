#include "MyGame/Character/MyGamePlayerCameraManager.h"

#include "Camera/CameraComponent.h"
#include "Camera/CitySampleCam_Driving.h"
#include "MyGame/Vehicle/VehicleInteractionDebug.h"
#include "UObject/ConstructorHelpers.h"
#include "Vehicles/CitySampleVehicleBase.h"

AMyGamePlayerCameraManager::AMyGamePlayerCameraManager(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FClassFinder<UCitySampleCam_Driving> DrivingCameraClassFinder(TEXT("/Game/Gameplay/Camera/Cam3P_Driving"));
	if (DrivingCameraClassFinder.Succeeded())
	{
		VehicleDrivingCameraModeClass = DrivingCameraClassFinder.Class;
	}
}

void AMyGamePlayerCameraManager::UpdateViewTarget(FTViewTarget& OutVT, const float DeltaTime)
{
	if (IsUsingAlternateCamera())
	{
		ACitySamplePlayerCameraManager::UpdateViewTarget(OutVT, DeltaTime);
		return;
	}

	if (ACitySampleVehicleBase* const Vehicle = Cast<ACitySampleVehicleBase>(OutVT.Target))
	{
		UpdateVehicleViewTarget(*Vehicle, OutVT, DeltaTime);
		return;
	}

	DeactivateVehicleCameraMode();
	APlayerCameraManager::UpdateViewTarget(OutVT, DeltaTime);
}

void AMyGamePlayerCameraManager::UpdateVehicleViewTarget(ACitySampleVehicleBase& Vehicle, FTViewTarget& OutVT, const float DeltaTime)
{
	TSubclassOf<UCitySampleCam_Driving> CameraModeClass = VehicleDrivingCameraModeClass;
	if (!CameraModeClass)
	{
		CameraModeClass = UCitySampleCam_Driving::StaticClass();
	}

	if (VehicleDrivingCameraMode == nullptr || VehicleDrivingCameraMode->GetClass() != CameraModeClass)
	{
		VehicleDrivingCameraMode = NewObject<UCitySampleCam_Driving>(this, CameraModeClass);
		if (VehicleDrivingCameraMode)
		{
			VehicleDrivingCameraMode->PlayerCamera = this;
		}
	}

	if (VehicleDrivingCameraMode == nullptr)
	{
		APlayerCameraManager::UpdateViewTarget(OutVT, DeltaTime);
		return;
	}

	if (VehicleDrivingViewTarget != &Vehicle)
	{
		if (VehicleDrivingViewTarget)
		{
			VehicleDrivingCameraMode->OnBecomeInactive(VehicleDrivingViewTarget, nullptr);
		}

		VehicleDrivingViewTarget = &Vehicle;
		VehicleDrivingCameraMode->PlayerCamera = this;
		VehicleDrivingCameraMode->OnBecomeActive(&Vehicle, nullptr);

		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("MyGameCamera vehicleModeActivated vehicle=%s mode=%s manager=%s vehicleInteractionCameraActive=%d"),
				*VehicleInteractionDebug::GetObjectName(&Vehicle),
				*VehicleInteractionDebug::GetObjectName(VehicleDrivingCameraMode),
				*VehicleInteractionDebug::GetObjectName(this),
				Vehicle.GetVehicleInteractionCamera() && Vehicle.GetVehicleInteractionCamera()->IsActive() ? 1 : 0));
	}

	const FMinimalViewInfo PreviousPOV = OutVT.POV;
	OutVT.POV = FMinimalViewInfo();
	OutVT.POV.Location = PreviousPOV.Location;
	OutVT.POV.Rotation = PreviousPOV.Rotation;
	OutVT.POV.AspectRatio = PreviousPOV.AspectRatio;

	VehicleDrivingCameraMode->UpdateCamera(&Vehicle, nullptr, DeltaTime, OutVT);
}

void AMyGamePlayerCameraManager::DeactivateVehicleCameraMode()
{
	if (VehicleDrivingCameraMode && VehicleDrivingViewTarget)
	{
		VehicleDrivingCameraMode->OnBecomeInactive(VehicleDrivingViewTarget, nullptr);
		VehicleDrivingViewTarget = nullptr;
	}
}
