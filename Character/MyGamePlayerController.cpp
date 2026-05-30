#include "MyGame/Character/MyGamePlayerController.h"

#include "Animation/AnimMontage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformTime.h"
#include "MyGame/Codex/UI/CodexDroneThreatIndicatorWidget.h"
#include "MyGame/Character/MyGASPCharacter.h"
#include "MyGame/Codex/UI/CodexMinimapHUDWidget.h"
#include "MyGame/Codex/UI/CodexMinimapMapDataAsset.h"
#include "MyGame/Codex/UI/CodexPoliceSurrenderChoiceWidget.h"
#include "MyGame/Codex/UI/CodexWantedStarsWidget.h"
#include "MyGame/Codex/UI/CodexWeaponHUDDataAsset.h"
#include "MyGame/Codex/UI/CodexWeaponHUDWidget.h"
#include "MyGame/Crime/CrimeSubsystem.h"
#include "MyGame/BaseBuilding/Placement/BaseBuildingPlacementComponent.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingHUDWidget.h"
#include "MyGame/BaseBuilding/UI/BaseProductionControlWidget.h"
#include "MyGame/Vehicle/VehicleInteractionDebug.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "TimerManager.h"
#include "UI/DamageDirectionIndicatorWidget.h"
#include "Util/CitySampleBlueprintLibrary.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/SoftObjectPath.h"
#include "Vehicles/CitySampleVehicleBase.h"
#include "Widgets/Layout/Anchors.h"
#include "MyGame/Character/MyGamePlayerCameraManager.h"

namespace MyGamePlayerControllerInputPaths
{
	static constexpr TCHAR DefaultInputMapping[] = TEXT("/GASP/GASPExtras/Input/IMC_Default.IMC_Default");
	static constexpr TCHAR MoveAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Move.IA_Move");
	static constexpr TCHAR LookAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Look.IA_Look");
	static constexpr TCHAR JumpAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Jump.IA_Jump");
	static constexpr TCHAR SprintAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Sprint.IA_Sprint");
	static constexpr TCHAR WalkAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Walk.IA_Walk");
	static constexpr TCHAR CrouchAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Crouch.IA_Crouch");
	static constexpr TCHAR AimAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Aim.IA_Aim");
	static constexpr TCHAR StrafeAction[] = TEXT("/GASP/GASPExtras/Input/Actions/IA_Strafe.IA_Strafe");
	static constexpr TCHAR FireAction[] = TEXT("/Game/GAME/Character/Input/IA_Fire.IA_Fire");
	static constexpr TCHAR ReloadAction[] = TEXT("/Game/GAME/Character/Input/IA_Reload.IA_Reload");
	static constexpr TCHAR SelectPistolAction[] = TEXT("/Game/GAME/Character/Input/IA_SelectPistol.IA_SelectPistol");
	static constexpr TCHAR SelectRifleAction[] = TEXT("/Game/GAME/Character/Input/IA_SelectRifle.IA_SelectRifle");
	static constexpr TCHAR SelectShotgunAction[] = TEXT("/Game/GAME/Character/Input/IA_SelectShotgun.IA_SelectShotgun");
	static constexpr TCHAR MineAction[] = TEXT("/Game/GAME/Character/Input/IA_Mine.IA_Mine");
	static constexpr TCHAR DetonateMineAction[] = TEXT("/Game/GAME/Character/Input/IA_DetonateMine.IA_DetonateMine");
	static constexpr TCHAR NextWeaponAction[] = TEXT("/Game/GAME/Character/Input/IA_NextWeapon.IA_NextWeapon");
	static constexpr TCHAR PreviousWeaponAction[] = TEXT("/Game/GAME/Character/Input/IA_PreviousWeapon.IA_PreviousWeapon");
	static constexpr TCHAR InteractAction[] = TEXT("/Game/Input/PlayerController/IA_PC_Interact.IA_PC_Interact");
	static constexpr TCHAR DefaultMovementContext[] = TEXT("/Game/Input/IMC_Default.IMC_Default");
	static constexpr TCHAR DefaultMouseLookContext[] = TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook");
	static constexpr TCHAR DamageDirectionIndicatorWidget[] = TEXT("/Game/GAME/Widget/WBP_DamageDirectionIndicatorWidget");
	static constexpr TCHAR BaseBuildingHUDWidget[] = TEXT("/Game/GAME/BaseBuilding/UI/WBP_BaseBuildingHUD");
	static constexpr TCHAR BaseProductionControlWidget[] = TEXT("/Game/GAME/BaseBuilding/UI/WBP_BaseProductionControl");
	static constexpr TCHAR DroneThreatIndicatorWidget[] = TEXT("/Game/GAME/Codex/UI/Drone/WBP_CodexDroneThreatIndicator");
	static constexpr TCHAR PoliceSurrenderChoiceWidgetClass[] = TEXT("/Game/GAME/Codex/UI/PoliceSurrender/WBP_CodexPoliceSurrenderChoice.WBP_CodexPoliceSurrenderChoice_C");
	static constexpr TCHAR PoliceSurrenderMuffleSoundClass[] = TEXT("/Game/Audio/Classes/Overall.Overall");
}

AMyGamePlayerController::AMyGamePlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;

	PlayerCameraManagerClass = AMyGamePlayerCameraManager::StaticClass();
	bEnableStreamingSource = true;
	BaseBuildingPlacementComponent = CreateDefaultSubobject<UBaseBuildingPlacementComponent>(TEXT("BaseBuildingPlacement"));
	AssignDefaultInputAssets();

	static ConstructorHelpers::FClassFinder<UCodexWantedStarsWidget> WantedStarsWidgetClassFinder(TEXT("/Game/GAME/Codex/UI/Wanted/WBP_CodexWantedStars"));
	if (WantedStarsWidgetClassFinder.Succeeded())
	{
		WantedStarsWidgetClass = WantedStarsWidgetClassFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCodexWeaponHUDWidget> WeaponHUDWidgetClassFinder(TEXT("/Game/GAME/Codex/UI/Weapon/WBP_CodexWeaponHUD"));
	if (WeaponHUDWidgetClassFinder.Succeeded())
	{
		WeaponHUDWidgetClass = WeaponHUDWidgetClassFinder.Class;
	}

	static ConstructorHelpers::FObjectFinder<UCodexWeaponHUDDataAsset> WeaponHUDDataFinder(TEXT("/Game/GAME/Codex/UI/Weapon/DA_CodexWeaponHUD.DA_CodexWeaponHUD"));
	if (WeaponHUDDataFinder.Succeeded())
	{
		WeaponHUDData = WeaponHUDDataFinder.Object;
	}

	static ConstructorHelpers::FClassFinder<UCodexMinimapHUDWidget> MinimapHUDWidgetClassFinder(TEXT("/Game/GAME/Codex/UI/Minimap/WBP_CodexMinimapHUD"));
	if (MinimapHUDWidgetClassFinder.Succeeded())
	{
		MinimapHUDWidgetClass = MinimapHUDWidgetClassFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UCodexDroneThreatIndicatorWidget> DroneThreatIndicatorWidgetClassFinder(MyGamePlayerControllerInputPaths::DroneThreatIndicatorWidget);
	if (DroneThreatIndicatorWidgetClassFinder.Succeeded())
	{
		DroneThreatIndicatorWidgetClass = DroneThreatIndicatorWidgetClassFinder.Class;
	}

	if (UClass* LoadedPoliceSurrenderChoiceWidgetClass =
		FSoftClassPath(MyGamePlayerControllerInputPaths::PoliceSurrenderChoiceWidgetClass).TryLoadClass<UCodexPoliceSurrenderChoiceWidget>())
	{
		PoliceSurrenderChoiceWidgetClass = LoadedPoliceSurrenderChoiceWidgetClass;
	}

	static ConstructorHelpers::FObjectFinder<USoundClass> PoliceSurrenderMuffleSoundClassFinder(MyGamePlayerControllerInputPaths::PoliceSurrenderMuffleSoundClass);
	if (PoliceSurrenderMuffleSoundClassFinder.Succeeded())
	{
		PoliceSurrenderMuffleSoundClass = PoliceSurrenderMuffleSoundClassFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UCodexMinimapMapDataAsset> MinimapMapDataFinder(TEXT("/Game/GAME/Codex/UI/Minimap/DA_CodexMinimap_MapData.DA_CodexMinimap_MapData"));
	if (MinimapMapDataFinder.Succeeded())
	{
		MinimapMapData = MinimapMapDataFinder.Object;
	}

	static ConstructorHelpers::FClassFinder<UDamageDirectionIndicatorWidget> DamageDirectionIndicatorWidgetClassFinder(MyGamePlayerControllerInputPaths::DamageDirectionIndicatorWidget);
	if (DamageDirectionIndicatorWidgetClassFinder.Succeeded())
	{
		DamageDirectionIndicatorWidgetClass = DamageDirectionIndicatorWidgetClassFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UBaseBuildingHUDWidget> BaseBuildingHUDWidgetClassFinder(MyGamePlayerControllerInputPaths::BaseBuildingHUDWidget);
	if (BaseBuildingHUDWidgetClassFinder.Succeeded())
	{
		BaseBuildingHUDWidgetClass = BaseBuildingHUDWidgetClassFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UBaseProductionControlWidget> BaseProductionControlWidgetClassFinder(MyGamePlayerControllerInputPaths::BaseProductionControlWidget);
	if (BaseProductionControlWidgetClassFinder.Succeeded())
	{
		BaseProductionControlWidgetClass = BaseProductionControlWidgetClassFinder.Class;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller Constructor controller=%s cameraManagerClass=%s defaultInput=%s move=%s look=%s"),
			*GetName(),
			PlayerCameraManagerClass ? *PlayerCameraManagerClass->GetName() : TEXT("None"),
			*VehicleInteractionDebug::GetObjectName(DefaultInputMapping),
			*VehicleInteractionDebug::GetObjectName(IA_Move),
			*VehicleInteractionDebug::GetObjectName(IA_Look)));
}

void AMyGamePlayerController::BeginPlay()
{
	Super::BeginPlay();
	UCitySampleBlueprintLibrary::ApplyDefaultLoadingSettings(this);
	SetCanPerformInteractions(!GetPawn() || !GetPawn()->IsA<AMyGASPCharacter>());
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Controller BeginPlay controller=%s pawn=%s cameraManager=%s canPerformInteractions=%d"), *GetName(), *VehicleInteractionDebug::GetObjectName(GetPawn()), *VehicleInteractionDebug::GetObjectName(PlayerCameraManager), CanPerformInteractions() ? 1 : 0));

	ConfigureGameplayInputMode();
	RefreshManagedInputForPawn();
	CreateCodexMinimapHUDUI();
	CreateCodexWantedStarsUI();
	CreateCodexWeaponHUDUI();
	CreateCodexDroneThreatIndicatorUI();
	CreatePoliceSurrenderChoiceUI();
	CreateDamageDirectionIndicatorUI();
	CreateBaseBuildingHUDUI();
	CreateBaseProductionControlUI();
}

void AMyGamePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HidePoliceSurrenderChoice(true);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PoliceSurrenderFadeTimerHandle);
		World->GetTimerManager().ClearTimer(PoliceSurrenderFinishTimerHandle);
	}
	ClearPoliceSurrenderAudioMuffle();
	bPoliceSurrenderSequenceActive = false;
	CleanupPoliceSurrenderSequenceCamera();

	if (PoliceSurrenderChoiceWidget)
	{
		PoliceSurrenderChoiceWidget->RemoveFromParent();
		PoliceSurrenderChoiceWidget = nullptr;
	}

	if (CodexDroneThreatIndicatorWidget)
	{
		CodexDroneThreatIndicatorWidget->RemoveFromParent();
		CodexDroneThreatIndicatorWidget = nullptr;
	}

	if (DamageDirectionIndicatorWidget)
	{
		DamageDirectionIndicatorWidget->RemoveFromParent();
		DamageDirectionIndicatorWidget = nullptr;
	}

	if (BaseBuildingHUDWidget)
	{
		BaseBuildingHUDWidget->RemoveFromParent();
		BaseBuildingHUDWidget = nullptr;
	}

	if (BaseProductionControlWidget)
	{
		BaseProductionControlWidget->RemoveFromParent();
		BaseProductionControlWidget = nullptr;
	}
	bBaseProductionControlInputModeApplied = false;

	if (CodexMinimapHUDWidget)
	{
		CodexMinimapHUDWidget->RemoveFromParent();
		CodexMinimapHUDWidget = nullptr;
	}

	if (CodexWeaponHUDWidget)
	{
		CodexWeaponHUDWidget->RemoveFromParent();
		CodexWeaponHUDWidget = nullptr;
	}

	if (CodexWantedStarsWidget)
	{
		CodexWantedStarsWidget->RemoveFromParent();
		CodexWantedStarsWidget = nullptr;
	}

	RemoveManagedInputMappingContexts();
	Super::EndPlay(EndPlayReason);
}

void AMyGamePlayerController::PlayerTick(const float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdatePoliceSurrenderSequenceCamera(DeltaTime);
}

void AMyGamePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Controller SetupInputComponent controller=%s inputComponent=%s"), *GetName(), *VehicleInteractionDebug::GetObjectName(InputComponent)));

	BindManagedInputActions();
	if (BaseBuildingPlacementComponent)
	{
		BaseBuildingPlacementComponent->BindInput(Cast<UEnhancedInputComponent>(InputComponent));
	}
	ConfigureGameplayInputMode();
	RefreshManagedInputForPawn();
}

void AMyGamePlayerController::SetPawn(APawn* InPawn)
{
	APawn* PreviousPawn = GetPawn();

	if (InPawn != nullptr && GetPawn() == InPawn)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Controller SetPawn skipped controller=%s pawn=%s reason=SamePawn"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(InPawn)));
		RefreshManagedInputForPawn();
		return;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller SetPawn begin controller=%s prev=%s next=%s citySamplePC=1"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			*VehicleInteractionDebug::GetObjectName(InPawn)));

	Super::SetPawn(InPawn);

	if (PreviousPawn != GetPawn())
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderChoice pawnChangedPreserveEncounter controller=%s prev=%s next=%s consumed=%d nextAllowedReal=%.2f"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(PreviousPawn),
				*VehicleInteractionDebug::GetObjectName(GetPawn()),
				bPoliceSurrenderChoiceConsumedForCurrentWantedIncident ? 1 : 0,
				NextPoliceSurrenderChoiceAllowedRealSeconds));
	}

	SetCanPerformInteractions(!GetPawn() || !GetPawn()->IsA<AMyGASPCharacter>());

	ConfigureGameplayInputMode();
	RefreshManagedInputForPawn();

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller SetPawn end controller=%s pawn=%s cameraManager=%s viewTarget=%s ignoreMove=%d ignoreLook=%d canPerformInteractions=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			*VehicleInteractionDebug::GetObjectName(PlayerCameraManager),
			PlayerCameraManager ? *VehicleInteractionDebug::GetObjectName(PlayerCameraManager->GetViewTarget()) : TEXT("None"),
			IsMoveInputIgnored() ? 1 : 0,
			IsLookInputIgnored() ? 1 : 0,
			CanPerformInteractions() ? 1 : 0));
}

void AMyGamePlayerController::ShowDamageDirectionIndicator(
	const FDamageEvent& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser,
	const float AppliedDamage,
	const float MaxHealthForNormalization)
{
	if (!bEnableDamageDirectionIndicator || AppliedDamage <= 0.0f || !IsLocalPlayerController())
	{
		return;
	}

	CreateDamageDirectionIndicatorUI();
	if (!DamageDirectionIndicatorWidget)
	{
		return;
	}

	ApplyControllerWidgetViewportDefaults(DamageDirectionIndicatorWidget);

	FVector SourceLocation = FVector::ZeroVector;
	if (!ResolveDamageSourceLocation(DamageEvent, EventInstigator, DamageCauser, SourceLocation))
	{
		return;
	}

	AActor* SourceActor = ResolveDamageSourceActor(EventInstigator, DamageCauser);
	DamageDirectionIndicatorWidget->ShowDamageDirection(
		CalculateDamageDirectionAngleDegrees(SourceLocation),
		AppliedDamage,
		MaxHealthForNormalization > 0.0f ? AppliedDamage / MaxHealthForNormalization : 0.0f,
		SourceLocation,
		SourceActor);
}

bool AMyGamePlayerController::ShowPoliceSurrenderChoice(const float DurationRealSeconds)
{
	if (!bEnablePoliceSurrenderChoiceUI || !IsLocalPlayerController())
	{
		return false;
	}

	CreatePoliceSurrenderChoiceUI();
	if (!PoliceSurrenderChoiceWidget)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderChoice skipped controller=%s reason=NoWidget"),
				*GetName()));
		return false;
	}

	if (PoliceSurrenderChoiceWidget->IsPromptActive())
	{
		bPoliceSurrenderChoiceActive = true;
		return true;
	}

	const float PromptDuration = DurationRealSeconds > 0.0f
		? DurationRealSeconds
		: PoliceSurrenderChoiceDurationRealSeconds;

	if (UWorld* World = GetWorld())
	{
		PreviousPoliceSurrenderTimeDilation = UGameplayStatics::GetGlobalTimeDilation(World);
		UGameplayStatics::SetGlobalTimeDilation(
			World,
			FMath::Clamp(PoliceSurrenderChoiceTimeDilation, 0.01f, 1.0f));
	}

	ApplyPoliceSurrenderInputMode();
	PoliceSurrenderChoiceWidget->StartPrompt(PromptDuration);
	bPoliceSurrenderChoiceActive = true;
	bHasLastPoliceSurrenderChoiceResolution = false;

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderChoice opened controller=%s durationReal=%.2f timeDilation=%.2f previousTimeDilation=%.2f"),
			*GetName(),
			PromptDuration,
			PoliceSurrenderChoiceTimeDilation,
			PreviousPoliceSurrenderTimeDilation));

	return true;
}

bool AMyGamePlayerController::TryStartPoliceSurrenderChoiceEncounter(
	const float DurationRealSeconds,
	AActor* SourceActor)
{
	const double CurrentRealSeconds = FPlatformTime::Seconds();
	const int32 WantedLevel = ResolvePoliceSurrenderWantedLevel();
	if (WantedLevel <= 0)
	{
		ResetPoliceSurrenderChoiceEncounterState(TEXT("NoWanted"));
		return false;
	}

	if (IsPoliceSurrenderChoiceCooldownActive(CurrentRealSeconds))
	{
		return false;
	}

	if (IsPoliceSurrenderChoiceActive())
	{
		bPoliceSurrenderChoiceConsumedForCurrentWantedIncident = true;
		return true;
	}

	if (bPoliceSurrenderChoiceConsumedForCurrentWantedIncident)
	{
		return false;
	}

	if (!ShowPoliceSurrenderChoice(DurationRealSeconds))
	{
		return false;
	}

	bPoliceSurrenderChoiceConsumedForCurrentWantedIncident = true;
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderChoice encounter started controller=%s source=%s pawn=%s wanted=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(SourceActor),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			WantedLevel));
	return true;
}

bool AMyGamePlayerController::IsPoliceSurrenderChoiceActive() const
{
	return bPoliceSurrenderChoiceActive ||
		(PoliceSurrenderChoiceWidget && PoliceSurrenderChoiceWidget->IsPromptActive());
}

bool AMyGamePlayerController::GetLastPoliceSurrenderChoiceResolution(
	ECodexPoliceSurrenderChoice& OutChoice,
	bool& bOutTimedOut,
	double& OutResolvedRealSeconds) const
{
	if (!bHasLastPoliceSurrenderChoiceResolution)
	{
		return false;
	}

	OutChoice = LastPoliceSurrenderChoice;
	bOutTimedOut = bLastPoliceSurrenderChoiceTimedOut;
	OutResolvedRealSeconds = LastPoliceSurrenderChoiceResolvedRealSeconds;
	return true;
}

void AMyGamePlayerController::HidePoliceSurrenderChoice(const bool bRestoreTimeDilation)
{
	const bool bHadPoliceSurrenderInputMode = bPoliceSurrenderInputModeApplied;

	if (PoliceSurrenderChoiceWidget)
	{
		PoliceSurrenderChoiceWidget->StopPrompt();
	}

	if (bRestoreTimeDilation && bHadPoliceSurrenderInputMode)
	{
		if (UWorld* World = GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(
				World,
				FMath::Max(0.01f, PreviousPoliceSurrenderTimeDilation));
		}
	}

	bPoliceSurrenderChoiceActive = false;
	RestorePoliceSurrenderInputMode();
}

void AMyGamePlayerController::ConfigureGameplayInputMode()
{
	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	SetInputMode(InputMode);

	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;

	const AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	const bool bVehicleInputLocked = MyCharacter && MyCharacter->IsVehicleInteractionInputLocked();
	SetVehicleInteractionInputLock(bVehicleInputLocked);
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller ConfigureGameplayInputMode controller=%s pawn=%s showMouse=%d click=%d hover=%d vehicleInputLocked=%d ignoreMove=%d ignoreLook=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			bShowMouseCursor ? 1 : 0,
			bEnableClickEvents ? 1 : 0,
			bEnableMouseOverEvents ? 1 : 0,
			bVehicleInputLocked ? 1 : 0,
			IsMoveInputIgnored() ? 1 : 0,
			IsLookInputIgnored() ? 1 : 0));
}

void AMyGamePlayerController::CreateCodexWantedStarsUI()
{
	if (!bEnableCodexWantedStarsUI || CodexWantedStarsWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = WantedStarsWidgetClass
		? WantedStarsWidgetClass.Get()
		: UCodexWantedStarsWidget::StaticClass();

	CodexWantedStarsWidget = CreateWidget<UCodexWantedStarsWidget>(this, WidgetClass, TEXT("CodexWantedStars"));
	if (CodexWantedStarsWidget)
	{
		CodexWantedStarsWidget->AddToViewport(WantedStarsWidgetZOrder);
		ApplyControllerWidgetViewportDefaults(CodexWantedStarsWidget);
	}
}

void AMyGamePlayerController::CreateCodexWeaponHUDUI()
{
	if (!bEnableCodexWeaponHUD || CodexWeaponHUDWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = WeaponHUDWidgetClass
		? WeaponHUDWidgetClass.Get()
		: UCodexWeaponHUDWidget::StaticClass();

	CodexWeaponHUDWidget = CreateWidget<UCodexWeaponHUDWidget>(this, WidgetClass, TEXT("CodexWeaponHUD"));
	if (CodexWeaponHUDWidget)
	{
		CodexWeaponHUDWidget->SetWeaponHUDData(WeaponHUDData);
		CodexWeaponHUDWidget->AddToViewport(WeaponHUDWidgetZOrder);
		ApplyControllerWidgetViewportDefaults(CodexWeaponHUDWidget);
	}
}

void AMyGamePlayerController::CreateCodexMinimapHUDUI()
{
	if (!bEnableCodexMinimapHUD || CodexMinimapHUDWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = MinimapHUDWidgetClass
		? MinimapHUDWidgetClass.Get()
		: UCodexMinimapHUDWidget::StaticClass();

	CodexMinimapHUDWidget = CreateWidget<UCodexMinimapHUDWidget>(this, WidgetClass, TEXT("CodexMinimapHUD"));
	if (CodexMinimapHUDWidget)
	{
		if (!CodexMinimapHUDWidget->HasMinimapMapData())
		{
			CodexMinimapHUDWidget->SetMinimapMapData(MinimapMapData);
		}
		CodexMinimapHUDWidget->AddToViewport(MinimapHUDWidgetZOrder);
		ApplyControllerWidgetViewportDefaults(CodexMinimapHUDWidget);
	}
}

void AMyGamePlayerController::CreateCodexDroneThreatIndicatorUI()
{
	if (!bEnableCodexDroneThreatIndicator || CodexDroneThreatIndicatorWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = DroneThreatIndicatorWidgetClass
		? DroneThreatIndicatorWidgetClass.Get()
		: UCodexDroneThreatIndicatorWidget::StaticClass();

	CodexDroneThreatIndicatorWidget = CreateWidget<UCodexDroneThreatIndicatorWidget>(
		this,
		WidgetClass,
		TEXT("CodexDroneThreatIndicator"));
	if (CodexDroneThreatIndicatorWidget)
	{
		CodexDroneThreatIndicatorWidget->AddToViewport(DroneThreatIndicatorWidgetZOrder);
		ApplyControllerWidgetViewportDefaults(CodexDroneThreatIndicatorWidget);
	}
}

void AMyGamePlayerController::CreatePoliceSurrenderChoiceUI()
{
	if (!bEnablePoliceSurrenderChoiceUI || PoliceSurrenderChoiceWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = PoliceSurrenderChoiceWidgetClass
		? PoliceSurrenderChoiceWidgetClass.Get()
		: UCodexPoliceSurrenderChoiceWidget::StaticClass();

	PoliceSurrenderChoiceWidget = CreateWidget<UCodexPoliceSurrenderChoiceWidget>(
		this,
		WidgetClass,
		TEXT("CodexPoliceSurrenderChoice"));
	if (!PoliceSurrenderChoiceWidget)
	{
		return;
	}

	PoliceSurrenderChoiceWidget->AddToViewport(PoliceSurrenderChoiceWidgetZOrder);
	ApplyControllerWidgetViewportDefaults(PoliceSurrenderChoiceWidget);
	PoliceSurrenderChoiceWidget->SetVisibility(ESlateVisibility::Hidden);
	PoliceSurrenderChoiceWidget->OnChoiceResolved.AddUniqueDynamic(
		this,
		&AMyGamePlayerController::HandlePoliceSurrenderChoiceResolved);
}

void AMyGamePlayerController::CreateDamageDirectionIndicatorUI()
{
	if (!bEnableDamageDirectionIndicator || DamageDirectionIndicatorWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = DamageDirectionIndicatorWidgetClass
		? DamageDirectionIndicatorWidgetClass.Get()
		: UDamageDirectionIndicatorWidget::StaticClass();

	DamageDirectionIndicatorWidget = CreateWidget<UDamageDirectionIndicatorWidget>(
		this,
		WidgetClass,
		TEXT("DamageDirectionIndicator"));
	if (!DamageDirectionIndicatorWidget)
	{
		return;
	}

	if (!DamageDirectionIndicatorWidget->AddToPlayerScreen(DamageDirectionIndicatorWidgetZOrder))
	{
		DamageDirectionIndicatorWidget->AddToViewport(DamageDirectionIndicatorWidgetZOrder);
	}

	ApplyControllerWidgetViewportDefaults(DamageDirectionIndicatorWidget);
	DamageDirectionIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
}

void AMyGamePlayerController::CreateBaseBuildingHUDUI()
{
	if (!bEnableBaseBuildingHUD || BaseBuildingHUDWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = BaseBuildingHUDWidgetClass
		? BaseBuildingHUDWidgetClass.Get()
		: UBaseBuildingHUDWidget::StaticClass();

	BaseBuildingHUDWidget = CreateWidget<UBaseBuildingHUDWidget>(
		this,
		WidgetClass,
		TEXT("BaseBuildingHUD"));
	if (!BaseBuildingHUDWidget)
	{
		return;
	}

	BaseBuildingHUDWidget->AddToViewport(BaseBuildingHUDWidgetZOrder);
	ApplyControllerWidgetViewportDefaults(BaseBuildingHUDWidget);
}

void AMyGamePlayerController::CreateBaseProductionControlUI()
{
	if (!bEnableBaseProductionControlWidget || BaseProductionControlWidget || !IsLocalPlayerController())
	{
		return;
	}

	UClass* WidgetClass = BaseProductionControlWidgetClass
		? BaseProductionControlWidgetClass.Get()
		: UBaseProductionControlWidget::StaticClass();

	BaseProductionControlWidget = CreateWidget<UBaseProductionControlWidget>(
		this,
		WidgetClass,
		TEXT("BaseProductionControl"));
	if (!BaseProductionControlWidget)
	{
		return;
	}

	BaseProductionControlWidget->AddToViewport(BaseProductionControlWidgetZOrder);
	ApplyControllerWidgetViewportDefaults(BaseProductionControlWidget);
	BaseProductionControlWidget->SetVisibility(ESlateVisibility::Collapsed);
}

void AMyGamePlayerController::ToggleBaseProductionControlPanel()
{
	if (IsBaseProductionControlPanelVisible())
	{
		HideBaseProductionControlPanel();
		return;
	}

	ShowBaseProductionControlPanel();
}

void AMyGamePlayerController::ShowBaseProductionControlPanel()
{
	if (!bEnableBaseProductionControlWidget || !IsLocalPlayerController())
	{
		return;
	}

	CreateBaseProductionControlUI();
	if (!BaseProductionControlWidget)
	{
		return;
	}

	BaseProductionControlWidget->SetVisibility(ESlateVisibility::Visible);
	ApplyBaseProductionControlInputMode();
}

void AMyGamePlayerController::HideBaseProductionControlPanel()
{
	if (BaseProductionControlWidget)
	{
		BaseProductionControlWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	RestoreBaseProductionControlInputMode();
}

bool AMyGamePlayerController::IsBaseProductionControlPanelVisible() const
{
	return BaseProductionControlWidget && BaseProductionControlWidget->GetVisibility() == ESlateVisibility::Visible;
}

void AMyGamePlayerController::ApplyBaseProductionControlInputMode()
{
	if (!BaseProductionControlWidget)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(BaseProductionControlWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	bBaseProductionControlInputModeApplied = true;
}

void AMyGamePlayerController::RestoreBaseProductionControlInputMode()
{
	if (!bBaseProductionControlInputModeApplied)
	{
		return;
	}

	bBaseProductionControlInputModeApplied = false;
	if (BaseBuildingPlacementComponent && BaseBuildingPlacementComponent->IsCatalogWidgetOpen())
	{
		return;
	}

	ConfigureGameplayInputMode();
}

void AMyGamePlayerController::ApplyControllerWidgetViewportDefaults(UUserWidget* Widget) const
{
	if (!Widget)
	{
		return;
	}

	const FVector2D DefaultViewportSize(
		FMath::Max(1.0f, ControllerWidgetDefaultViewportSize.X),
		FMath::Max(1.0f, ControllerWidgetDefaultViewportSize.Y));

	Widget->SetAnchorsInViewport(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	Widget->SetAlignmentInViewport(FVector2D::ZeroVector);
	Widget->SetPositionInViewport(FVector2D::ZeroVector, false);
	Widget->SetDesiredSizeInViewport(DefaultViewportSize);
}

void AMyGamePlayerController::ApplyPoliceSurrenderInputMode()
{
	if (!PoliceSurrenderChoiceWidget)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(PoliceSurrenderChoiceWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	if (!bPoliceSurrenderInputModeApplied)
	{
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
		bPoliceSurrenderInputModeApplied = true;
	}
}

void AMyGamePlayerController::RestorePoliceSurrenderInputMode()
{
	if (bPoliceSurrenderInputModeApplied)
	{
		SetIgnoreMoveInput(false);
		SetIgnoreLookInput(false);
		bPoliceSurrenderInputModeApplied = false;
	}

	ConfigureGameplayInputMode();
}

int32 AMyGamePlayerController::ResolvePoliceSurrenderWantedLevel() const
{
	const UWorld* const World = GetWorld();
	const UCrimeSubsystem* const CrimeSubsystem = World ? World->GetSubsystem<UCrimeSubsystem>() : nullptr;
	return CrimeSubsystem ? CrimeSubsystem->GetWantedLevel() : 0;
}

bool AMyGamePlayerController::IsPoliceSurrenderChoiceCooldownActive(const double CurrentRealSeconds) const
{
	return CurrentRealSeconds < NextPoliceSurrenderChoiceAllowedRealSeconds;
}

void AMyGamePlayerController::ApplyPoliceSurrenderChoiceResolvedCooldown(const double CurrentRealSeconds)
{
	NextPoliceSurrenderChoiceAllowedRealSeconds =
		CurrentRealSeconds + FMath::Max(0.0f, PoliceSurrenderChoiceResolvedCooldownRealSeconds);
}

void AMyGamePlayerController::ResetPoliceSurrenderChoiceEncounterState(const FName Reason)
{
	const bool bHadEncounterState =
		bPoliceSurrenderChoiceConsumedForCurrentWantedIncident ||
		bHasLastPoliceSurrenderChoiceResolution ||
		LastPoliceSurrenderChoiceResolvedRealSeconds > -999999.0;

	bPoliceSurrenderChoiceConsumedForCurrentWantedIncident = false;
	bHasLastPoliceSurrenderChoiceResolution = false;
	bLastPoliceSurrenderChoiceTimedOut = false;
	LastPoliceSurrenderChoice = ECodexPoliceSurrenderChoice::Resist;
	LastPoliceSurrenderChoiceResolvedRealSeconds = -1000000.0;

	if (bHadEncounterState)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderChoice encounter reset controller=%s reason=%s pawn=%s"),
				*GetName(),
				*Reason.ToString(),
				*VehicleInteractionDebug::GetObjectName(GetPawn())));
	}
}

void AMyGamePlayerController::HandlePoliceSurrenderChoiceResolved(
	const ECodexPoliceSurrenderChoice Choice,
	const bool bTimedOut)
{
	bPoliceSurrenderChoiceActive = false;
	bPoliceSurrenderChoiceConsumedForCurrentWantedIncident = true;
	bHasLastPoliceSurrenderChoiceResolution = true;
	LastPoliceSurrenderChoice = Choice;
	bLastPoliceSurrenderChoiceTimedOut = bTimedOut;
	LastPoliceSurrenderChoiceResolvedRealSeconds = FPlatformTime::Seconds();
	ApplyPoliceSurrenderChoiceResolvedCooldown(LastPoliceSurrenderChoiceResolvedRealSeconds);

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderChoice resolved controller=%s choice=%s timedOut=%d nextAllowedReal=%.2f cooldown=%.2f"),
			*GetName(),
			Choice == ECodexPoliceSurrenderChoice::Surrender ? TEXT("Surrender") : TEXT("Resist"),
			bTimedOut ? 1 : 0,
			NextPoliceSurrenderChoiceAllowedRealSeconds,
			PoliceSurrenderChoiceResolvedCooldownRealSeconds));

	HidePoliceSurrenderChoice(true);
	if (Choice == ECodexPoliceSurrenderChoice::Surrender && !bTimedOut)
	{
		BeginPoliceSurrenderSequence();
	}

	OnPoliceSurrenderChoiceResolved(Choice, bTimedOut);
}

bool AMyGamePlayerController::HandlePoliceSurrenderDirectionalInput(const FInputActionValue& Value)
{
	if (!IsPoliceSurrenderChoiceActive() || !PoliceSurrenderChoiceWidget)
	{
		return false;
	}

	float HorizontalValue = 0.0f;
	switch (Value.GetValueType())
	{
	case EInputActionValueType::Axis1D:
		HorizontalValue = Value.Get<float>();
		break;
	case EInputActionValueType::Axis2D:
		HorizontalValue = Value.Get<FVector2D>().X;
		break;
	case EInputActionValueType::Axis3D:
		HorizontalValue = Value.Get<FVector>().X;
		break;
	default:
		return true;
	}

	if (FMath::Abs(HorizontalValue) < 0.35f)
	{
		return true;
	}

	const double CurrentRealSeconds = FPlatformTime::Seconds();
	if (CurrentRealSeconds - LastPoliceSurrenderDirectionalInputRealSeconds >= 0.18)
	{
		LastPoliceSurrenderDirectionalInputRealSeconds = CurrentRealSeconds;
		const ECodexPoliceSurrenderChoice NewChoice = HorizontalValue < 0.0f
			? ECodexPoliceSurrenderChoice::Surrender
			: ECodexPoliceSurrenderChoice::Resist;
		PoliceSurrenderChoiceWidget->SetSelectedChoice(NewChoice);
		ApplyPoliceSurrenderInputMode();

		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderChoice input direction controller=%s horizontal=%.2f choice=%s"),
				*GetName(),
				HorizontalValue,
				NewChoice == ECodexPoliceSurrenderChoice::Surrender ? TEXT("Surrender") : TEXT("Resist")));
	}

	return true;
}

bool AMyGamePlayerController::ConfirmPoliceSurrenderChoiceFromInput(const TCHAR* InputName)
{
	if (!IsPoliceSurrenderChoiceActive() || !PoliceSurrenderChoiceWidget)
	{
		return false;
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderChoice input confirm controller=%s input=%s"),
			*GetName(),
			InputName ? InputName : TEXT("None")));
	PoliceSurrenderChoiceWidget->ConfirmSelectedChoice();
	return true;
}

bool AMyGamePlayerController::ShouldBlockGameplayInputForPoliceSurrender() const
{
	return bPoliceSurrenderSequenceActive;
}

bool AMyGamePlayerController::IsBaseBuildingPlacementInputActive() const
{
	return BaseBuildingPlacementComponent && BaseBuildingPlacementComponent->IsPlacementActive();
}

void AMyGamePlayerController::BeginPoliceSurrenderSequence()
{
	if (bPoliceSurrenderSequenceActive)
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = ResolvePoliceSurrenderCharacter();
	if (!MyCharacter)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(TEXT("PoliceSurrenderSequence skipped controller=%s reason=NoMyGASPCharacter"), *GetName()));
		return;
	}

	UWorld* const World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!PreparePoliceSurrenderCharacterForSequence(MyCharacter))
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderSequence skipped controller=%s character=%s reason=PrepareFailed"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(MyCharacter)));
		return;
	}

	bPoliceSurrenderSequenceActive = true;
	World->GetTimerManager().ClearTimer(PoliceSurrenderFadeTimerHandle);
	World->GetTimerManager().ClearTimer(PoliceSurrenderFinishTimerHandle);

	MyCharacter->StopWeaponFireInput(FInputActionValue());
	if (UCharacterMovementComponent* MoveComp = MyCharacter->GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
	}
	MyCharacter->SetGameplayInputEnabled(false);
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	ApplyPoliceSurrenderAudioMuffle();

	float MontageDuration = 0.0f;
	if (PoliceSurrenderMontage)
	{
		MontageDuration = MyCharacter->PlayAnimMontage(PoliceSurrenderMontage.Get());
	}

	if (MontageDuration <= 0.0f)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderSequence montageMissingOrFailed controller=%s character=%s montage=%s fallback=%.2f"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(MyCharacter),
				*VehicleInteractionDebug::GetObjectName(PoliceSurrenderMontage.Get()),
				PoliceSurrenderFallbackDurationSeconds));
	}

	UpdatePoliceSurrenderSequenceCamera(0.0f);
	if (PoliceSurrenderCameraActor)
	{
		SetViewTargetWithBlend(
			PoliceSurrenderCameraActor,
			FMath::Max(0.0f, PoliceSurrenderCameraBlendInSeconds),
			EViewTargetBlendFunction::VTBlend_EaseInOut,
			2.0f,
			false);
	}

	World->GetTimerManager().SetTimer(
		PoliceSurrenderFadeTimerHandle,
		this,
		&ThisClass::BeginPoliceSurrenderFade,
		FMath::Max(0.0f, PoliceSurrenderFadeDelaySeconds),
		false);

	const float AnimationDuration = MontageDuration > 0.0f
		? MontageDuration
		: FMath::Max(0.1f, PoliceSurrenderFallbackDurationSeconds);
	const float FadeEndTime = FMath::Max(0.0f, PoliceSurrenderFadeDelaySeconds)
		+ FMath::Max(0.0f, PoliceSurrenderFadeDurationSeconds)
		+ 0.1f;
	const float FinishDelay = FMath::Max(AnimationDuration, FadeEndTime);

	World->GetTimerManager().SetTimer(
		PoliceSurrenderFinishTimerHandle,
		this,
		&ThisClass::FinishPoliceSurrenderSequence,
		FinishDelay,
		false);

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderSequence begin controller=%s character=%s montage=%s montageDuration=%.2f finishDelay=%.2f respawn=%d clearWanted=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(MyCharacter),
			*VehicleInteractionDebug::GetObjectName(PoliceSurrenderMontage.Get()),
			MontageDuration,
			FinishDelay,
			bRespawnAfterPoliceSurrender ? 1 : 0,
			bClearWantedAfterPoliceSurrender ? 1 : 0));
}

void AMyGamePlayerController::UpdatePoliceSurrenderSequenceCamera(const float DeltaTime)
{
	if (!bPoliceSurrenderSequenceActive)
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = ResolvePoliceSurrenderCharacter();
	UWorld* const World = GetWorld();
	if (!MyCharacter || !World)
	{
		return;
	}

	const FRotator PawnYawRotation(0.0f, MyCharacter->GetActorRotation().Yaw, 0.0f);
	const FRotationMatrix PawnYawMatrix(PawnYawRotation);
	const FVector Forward = PawnYawMatrix.GetUnitAxis(EAxis::X);
	const FVector Right = PawnYawMatrix.GetUnitAxis(EAxis::Y);
	const FVector DesiredLocation =
		MyCharacter->GetActorLocation()
		+ (Forward * PoliceSurrenderCameraRelativeOffset.X)
		+ (Right * PoliceSurrenderCameraRelativeOffset.Y)
		+ (FVector::UpVector * PoliceSurrenderCameraRelativeOffset.Z);
	const FVector FocusLocation = MyCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 95.0f);
	const FRotator DesiredRotation = (FocusLocation - DesiredLocation).Rotation();

	if (!PoliceSurrenderCameraActor)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParameters.ObjectFlags |= RF_Transient;
		PoliceSurrenderCameraActor = World->SpawnActor<ACameraActor>(
			ACameraActor::StaticClass(),
			DesiredLocation,
			DesiredRotation,
			SpawnParameters);
	}

	if (!PoliceSurrenderCameraActor)
	{
		return;
	}

	if (UCameraComponent* CameraComponent = PoliceSurrenderCameraActor->GetCameraComponent())
	{
		CameraComponent->SetFieldOfView(PoliceSurrenderCameraFov);
	}

	const FVector NewLocation = DeltaTime > 0.0f
		? FMath::VInterpTo(
			PoliceSurrenderCameraActor->GetActorLocation(),
			DesiredLocation,
			DeltaTime,
			FMath::Max(0.1f, PoliceSurrenderCameraMoveInterpSpeed))
		: DesiredLocation;
	const FRotator NewRotation = DeltaTime > 0.0f
		? FMath::RInterpTo(
			PoliceSurrenderCameraActor->GetActorRotation(),
			DesiredRotation,
			DeltaTime,
			FMath::Max(0.1f, PoliceSurrenderCameraMoveInterpSpeed * 2.0f))
		: DesiredRotation;

	PoliceSurrenderCameraActor->SetActorLocationAndRotation(NewLocation, NewRotation);
}

void AMyGamePlayerController::BeginPoliceSurrenderFade()
{
	if (!bPoliceSurrenderSequenceActive || !PlayerCameraManager)
	{
		return;
	}

	PlayerCameraManager->StartCameraFade(
		0.0f,
		1.0f,
		FMath::Max(0.0f, PoliceSurrenderFadeDurationSeconds),
		FLinearColor::Black,
		false,
		true);
}

void AMyGamePlayerController::FinishPoliceSurrenderSequence()
{
	if (!bPoliceSurrenderSequenceActive)
	{
		return;
	}

	UWorld* const World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(PoliceSurrenderFadeTimerHandle);
		World->GetTimerManager().ClearTimer(PoliceSurrenderFinishTimerHandle);
	}

	AMyGASPCharacter* const MyCharacter = ResolvePoliceSurrenderCharacter();
	if (bClearWantedAfterPoliceSurrender && World)
	{
		if (UCrimeSubsystem* CrimeSubsystem = World->GetSubsystem<UCrimeSubsystem>())
		{
			CrimeSubsystem->ClearWantedState(TEXT("PoliceSurrender"));
		}
	}

	if (MyCharacter)
	{
		if (bRespawnAfterPoliceSurrender)
		{
			MyCharacter->RespawnPlayer();
		}
		else
		{
			MyCharacter->SetGameplayInputEnabled(true);
			SetViewTarget(MyCharacter);
		}
	}

	ResetPoliceSurrenderChoiceEncounterState(TEXT("PoliceSurrenderSequenceFinished"));
	bPoliceSurrenderSequenceActive = false;
	ConfigureGameplayInputMode();
	CleanupPoliceSurrenderSequenceCamera();

	if (PlayerCameraManager)
	{
		PlayerCameraManager->StartCameraFade(
			1.0f,
			0.0f,
			FMath::Max(0.0f, PoliceSurrenderRespawnFadeInDurationSeconds),
			FLinearColor::Black,
			false,
			false);
	}

	ClearPoliceSurrenderAudioMuffle();

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderSequence finish controller=%s character=%s respawn=%d clearWanted=%d fadeIn=%.2f"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(MyCharacter),
			bRespawnAfterPoliceSurrender ? 1 : 0,
			bClearWantedAfterPoliceSurrender ? 1 : 0,
			PoliceSurrenderRespawnFadeInDurationSeconds));
}

void AMyGamePlayerController::CleanupPoliceSurrenderSequenceCamera()
{
	if (PoliceSurrenderCameraActor)
	{
		PoliceSurrenderCameraActor->Destroy();
		PoliceSurrenderCameraActor = nullptr;
	}
}

void AMyGamePlayerController::ApplyPoliceSurrenderAudioMuffle()
{
	if (!bEnablePoliceSurrenderAudioMuffle || bPoliceSurrenderAudioMuffleActive)
	{
		return;
	}

	if (!PoliceSurrenderMuffleSoundClass)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(TEXT("PoliceSurrenderAudioMuffle skipped controller=%s reason=NoSoundClass"), *GetName()));
		return;
	}

	if (!RuntimePoliceSurrenderMuffleSoundMix)
	{
		RuntimePoliceSurrenderMuffleSoundMix = NewObject<USoundMix>(this, TEXT("RuntimePoliceSurrenderMuffleSoundMix"));
	}

	if (!RuntimePoliceSurrenderMuffleSoundMix)
	{
		return;
	}

	FSoundClassAdjuster MuffleAdjuster;
	MuffleAdjuster.SoundClassObject = PoliceSurrenderMuffleSoundClass;
	MuffleAdjuster.VolumeAdjuster = FMath::Clamp(PoliceSurrenderMuffleVolume, 0.0f, 1.0f);
	MuffleAdjuster.PitchAdjuster = 1.0f;
	MuffleAdjuster.LowPassFilterFrequency = FMath::Clamp(PoliceSurrenderMuffleLowPassFrequency, 300.0f, 20000.0f);
	MuffleAdjuster.bApplyToChildren = bPoliceSurrenderMuffleApplyToChildren;
	MuffleAdjuster.VoiceCenterChannelVolumeAdjuster = 1.0f;

	RuntimePoliceSurrenderMuffleSoundMix->InitialDelay = 0.0f;
	RuntimePoliceSurrenderMuffleSoundMix->FadeInTime = FMath::Max(0.0f, PoliceSurrenderMuffleFadeInSeconds);
	RuntimePoliceSurrenderMuffleSoundMix->Duration = -1.0f;
	RuntimePoliceSurrenderMuffleSoundMix->FadeOutTime = FMath::Max(0.0f, PoliceSurrenderMuffleFadeOutSeconds);
	RuntimePoliceSurrenderMuffleSoundMix->bApplyEQ = false;
	RuntimePoliceSurrenderMuffleSoundMix->SoundClassEffects.Reset();
	RuntimePoliceSurrenderMuffleSoundMix->SoundClassEffects.Add(MuffleAdjuster);

	UGameplayStatics::PushSoundMixModifier(this, RuntimePoliceSurrenderMuffleSoundMix);
	bPoliceSurrenderAudioMuffleActive = true;

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderAudioMuffle apply controller=%s soundClass=%s volume=%.2f lowPass=%.0f fadeIn=%.2f fadeOut=%.2f children=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(PoliceSurrenderMuffleSoundClass),
			MuffleAdjuster.VolumeAdjuster,
			MuffleAdjuster.LowPassFilterFrequency,
			RuntimePoliceSurrenderMuffleSoundMix->FadeInTime,
			RuntimePoliceSurrenderMuffleSoundMix->FadeOutTime,
			bPoliceSurrenderMuffleApplyToChildren ? 1 : 0));
}

void AMyGamePlayerController::ClearPoliceSurrenderAudioMuffle()
{
	if (!bPoliceSurrenderAudioMuffleActive || !RuntimePoliceSurrenderMuffleSoundMix)
	{
		return;
	}

	UGameplayStatics::PopSoundMixModifier(this, RuntimePoliceSurrenderMuffleSoundMix);
	bPoliceSurrenderAudioMuffleActive = false;

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("PoliceSurrenderAudioMuffle clear controller=%s fadeOut=%.2f"),
			*GetName(),
			FMath::Max(0.0f, PoliceSurrenderMuffleFadeOutSeconds)));
}

void AMyGamePlayerController::AssignDefaultInputAssets()
{
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultInputMappingFinder(MyGamePlayerControllerInputPaths::DefaultInputMapping);
	if (DefaultInputMappingFinder.Succeeded())
	{
		DefaultInputMapping = DefaultInputMappingFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionFinder(MyGamePlayerControllerInputPaths::MoveAction);
	if (MoveActionFinder.Succeeded())
	{
		IA_Move = MoveActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionFinder(MyGamePlayerControllerInputPaths::LookAction);
	if (LookActionFinder.Succeeded())
	{
		IA_Look = LookActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpActionFinder(MyGamePlayerControllerInputPaths::JumpAction);
	if (JumpActionFinder.Succeeded())
	{
		IA_Jump = JumpActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SprintActionFinder(MyGamePlayerControllerInputPaths::SprintAction);
	if (SprintActionFinder.Succeeded())
	{
		IA_Sprint = SprintActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> WalkActionFinder(MyGamePlayerControllerInputPaths::WalkAction);
	if (WalkActionFinder.Succeeded())
	{
		IA_Walk = WalkActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> CrouchActionFinder(MyGamePlayerControllerInputPaths::CrouchAction);
	if (CrouchActionFinder.Succeeded())
	{
		IA_Crouch = CrouchActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> AimActionFinder(MyGamePlayerControllerInputPaths::AimAction);
	if (AimActionFinder.Succeeded())
	{
		IA_Aim = AimActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> StrafeActionFinder(MyGamePlayerControllerInputPaths::StrafeAction);
	if (StrafeActionFinder.Succeeded())
	{
		IA_Strafe = StrafeActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> FireActionFinder(MyGamePlayerControllerInputPaths::FireAction);
	if (FireActionFinder.Succeeded())
	{
		IA_Fire = FireActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> ReloadActionFinder(MyGamePlayerControllerInputPaths::ReloadAction);
	if (ReloadActionFinder.Succeeded())
	{
		IA_Reload = ReloadActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SelectPistolActionFinder(MyGamePlayerControllerInputPaths::SelectPistolAction);
	if (SelectPistolActionFinder.Succeeded())
	{
		IA_SelectPistol = SelectPistolActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SelectRifleActionFinder(MyGamePlayerControllerInputPaths::SelectRifleAction);
	if (SelectRifleActionFinder.Succeeded())
	{
		IA_SelectRifle = SelectRifleActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> SelectShotgunActionFinder(MyGamePlayerControllerInputPaths::SelectShotgunAction);
	if (SelectShotgunActionFinder.Succeeded())
	{
		IA_SelectShotgun = SelectShotgunActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> MineActionFinder(MyGamePlayerControllerInputPaths::MineAction);
	if (MineActionFinder.Succeeded())
	{
		IA_Mine = MineActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> DetonateMineActionFinder(MyGamePlayerControllerInputPaths::DetonateMineAction);
	if (DetonateMineActionFinder.Succeeded())
	{
		IA_DetonateMine = DetonateMineActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> NextWeaponActionFinder(MyGamePlayerControllerInputPaths::NextWeaponAction);
	if (NextWeaponActionFinder.Succeeded())
	{
		IA_NextWeapon = NextWeaponActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> PreviousWeaponActionFinder(MyGamePlayerControllerInputPaths::PreviousWeaponAction);
	if (PreviousWeaponActionFinder.Succeeded())
	{
		IA_PreviousWeapon = PreviousWeaponActionFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UInputAction> InteractActionFinder(MyGamePlayerControllerInputPaths::InteractAction);
	if (InteractActionFinder.Succeeded())
	{
		IA_Interact = InteractActionFinder.Object;
	}
}

void AMyGamePlayerController::BindManagedInputActions()
{
	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInputComponent)
	{
		VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Controller BindManagedInputActions skipped controller=%s inputComponent=%s reason=NotEnhancedInput"), *GetName(), *VehicleInteractionDebug::GetObjectName(InputComponent)));
		return;
	}

	if (IA_Move)
	{
		EnhancedInputComponent->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ThisClass::MoveInput);
	}

	if (IA_Look)
	{
		EnhancedInputComponent->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ThisClass::LookInput);
	}

	if (IA_Jump)
	{
		EnhancedInputComponent->BindAction(IA_Jump, ETriggerEvent::Started, this, &ThisClass::StartJumpInput);
		EnhancedInputComponent->BindAction(IA_Jump, ETriggerEvent::Completed, this, &ThisClass::StopJumpInput);
		EnhancedInputComponent->BindAction(IA_Jump, ETriggerEvent::Canceled, this, &ThisClass::StopJumpInput);
	}

	if (IA_Sprint)
	{
		EnhancedInputComponent->BindAction(IA_Sprint, ETriggerEvent::Started, this, &ThisClass::StartSprintInput);
		EnhancedInputComponent->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &ThisClass::StopSprintInput);
		EnhancedInputComponent->BindAction(IA_Sprint, ETriggerEvent::Canceled, this, &ThisClass::StopSprintInput);
	}

	if (IA_Walk)
	{
		EnhancedInputComponent->BindAction(IA_Walk, ETriggerEvent::Started, this, &ThisClass::ToggleWalkInput);
	}

	if (IA_Crouch)
	{
		EnhancedInputComponent->BindAction(IA_Crouch, ETriggerEvent::Started, this, &ThisClass::ToggleCrouchInput);
	}

	if (IA_Aim)
	{
		EnhancedInputComponent->BindAction(IA_Aim, ETriggerEvent::Started, this, &ThisClass::StartAimInput);
		EnhancedInputComponent->BindAction(IA_Aim, ETriggerEvent::Completed, this, &ThisClass::StopAimInput);
		EnhancedInputComponent->BindAction(IA_Aim, ETriggerEvent::Canceled, this, &ThisClass::StopAimInput);
	}

	if (IA_Strafe)
	{
		EnhancedInputComponent->BindAction(IA_Strafe, ETriggerEvent::Started, this, &ThisClass::ToggleStrafeInput);
	}

	if (IA_Fire)
	{
		EnhancedInputComponent->BindAction(IA_Fire, ETriggerEvent::Started, this, &ThisClass::StartWeaponFireInput);
		EnhancedInputComponent->BindAction(IA_Fire, ETriggerEvent::Completed, this, &ThisClass::StopWeaponFireInput);
		EnhancedInputComponent->BindAction(IA_Fire, ETriggerEvent::Canceled, this, &ThisClass::StopWeaponFireInput);
	}

	if (IA_Interact)
	{
		EnhancedInputComponent->BindAction(IA_Interact, ETriggerEvent::Started, this, &ThisClass::InteractVehicleInput);
	}

	if (IA_Reload)
	{
		EnhancedInputComponent->BindAction(IA_Reload, ETriggerEvent::Started, this, &ThisClass::ReloadWeaponInput);
	}

	if (IA_SelectPistol)
	{
		EnhancedInputComponent->BindAction(IA_SelectPistol, ETriggerEvent::Started, this, &ThisClass::SelectPistolInput);
	}

	if (IA_SelectRifle)
	{
		EnhancedInputComponent->BindAction(IA_SelectRifle, ETriggerEvent::Started, this, &ThisClass::SelectRifleInput);
	}

	if (IA_SelectShotgun)
	{
		EnhancedInputComponent->BindAction(IA_SelectShotgun, ETriggerEvent::Started, this, &ThisClass::SelectShotgunInput);
	}

	if (IA_Mine)
	{
		EnhancedInputComponent->BindAction(IA_Mine, ETriggerEvent::Started, this, &ThisClass::SelectMineInput);
	}

	if (IA_DetonateMine)
	{
		EnhancedInputComponent->BindAction(IA_DetonateMine, ETriggerEvent::Started, this, &ThisClass::DetonateMineInput);
	}

	if (IA_NextWeapon)
	{
		EnhancedInputComponent->BindAction(IA_NextWeapon, ETriggerEvent::Started, this, &ThisClass::NextWeaponInput);
	}

	if (IA_PreviousWeapon)
	{
		EnhancedInputComponent->BindAction(IA_PreviousWeapon, ETriggerEvent::Started, this, &ThisClass::PreviousWeaponInput);
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller BindManagedInputActions complete controller=%s move=%s look=%s fire=%s interact=%s defaultInput=%s"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(IA_Move),
			*VehicleInteractionDebug::GetObjectName(IA_Look),
			*VehicleInteractionDebug::GetObjectName(IA_Fire),
			*VehicleInteractionDebug::GetObjectName(IA_Interact),
			*VehicleInteractionDebug::GetObjectName(DefaultInputMapping)));
}

void AMyGamePlayerController::RefreshManagedInputForPawn()
{
	if (AMyGASPCharacter* MyCharacter = GetMyGASPCharacter())
	{
		if (MyCharacter->IsVehicleInteractionInputLocked())
		{
			RemoveManagedInputMappingContexts();
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Controller RefreshManagedInputForPawn deferred controller=%s pawn=%s reason=VehicleInteractionInputLocked"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(MyCharacter)));
			return;
		}

		AddManagedInputMappingContexts();
		MyCharacter->RefreshDesiredGait();
		return;
	}

	RemoveManagedInputMappingContexts();
	if (GetPawn())
	{
		AddInputContext(true);
		AddPawnInputContext(GetPawn());
	}
}

void AMyGamePlayerController::RefreshManagedInputForCurrentPawn()
{
	RefreshManagedInputForPawn();
}

void AMyGamePlayerController::SetVehicleInteractionInputLock(const bool bLocked)
{
	if (bLocked)
	{
		if (!bVehicleInteractionInputLockApplied)
		{
			SetIgnoreMoveInput(true);
			SetIgnoreLookInput(true);
			bVehicleInteractionInputLockApplied = true;
			VehicleInteractionDebug::Write(
				this,
				FString::Printf(
					TEXT("Controller VehicleInteractionInputLock applied controller=%s pawn=%s ignoreMove=%d ignoreLook=%d"),
					*GetName(),
					*VehicleInteractionDebug::GetObjectName(GetPawn()),
					IsMoveInputIgnored() ? 1 : 0,
					IsLookInputIgnored() ? 1 : 0));
		}
		return;
	}

	if (bVehicleInteractionInputLockApplied)
	{
		ResetIgnoreMoveInput();
		ResetIgnoreLookInput();
		bVehicleInteractionInputLockApplied = false;
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Controller VehicleInteractionInputLock cleared controller=%s pawn=%s ignoreMove=%d ignoreLook=%d"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(GetPawn()),
				IsMoveInputIgnored() ? 1 : 0,
				IsLookInputIgnored() ? 1 : 0));
	}
}

void AMyGamePlayerController::AddManagedInputMappingContexts()
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetEnhancedInputSubsystem();
	if (!InputSubsystem || !DefaultInputMapping)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("Controller AddManagedInputMappingContexts skipped controller=%s inputSubsystem=%s defaultInput=%s reason=%s"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(InputSubsystem),
				*VehicleInteractionDebug::GetObjectName(DefaultInputMapping),
				InputSubsystem == nullptr ? TEXT("NoInputSubsystem") : TEXT("NoDefaultMapping")));
		return;
	}

	FModifyContextOptions Options;
	Options.bForceImmediately = true;

	RemoveConflictingInputMappingContexts();
	InputSubsystem->RemoveMappingContext(DefaultInputMapping, Options);
	InputSubsystem->AddMappingContext(DefaultInputMapping, ManagedInputMappingPriority, Options);

	bManagedInputMappingApplied = true;
	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller AddManagedInputMappingContexts end controller=%s pawn=%s defaultInput=%s applied=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			*VehicleInteractionDebug::GetObjectName(DefaultInputMapping),
			bManagedInputMappingApplied ? 1 : 0));
}

void AMyGamePlayerController::RemoveManagedInputMappingContexts()
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetEnhancedInputSubsystem();
	if (!InputSubsystem)
	{
		bManagedInputMappingApplied = false;
		return;
	}

	FModifyContextOptions Options;
	Options.bForceImmediately = true;

	if (DefaultInputMapping)
	{
		InputSubsystem->RemoveMappingContext(DefaultInputMapping, Options);
	}

	bManagedInputMappingApplied = false;
	VehicleInteractionDebug::Write(this, FString::Printf(TEXT("Controller RemoveManagedInputMappingContexts end controller=%s"), *GetName()));
}

void AMyGamePlayerController::RemoveConflictingInputMappingContexts() const
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetEnhancedInputSubsystem();
	if (!InputSubsystem)
	{
		return;
	}

	FModifyContextOptions Options;
	Options.bForceImmediately = true;

	if (UInputMappingContext* LegacyMovementContext = LoadObject<UInputMappingContext>(nullptr, MyGamePlayerControllerInputPaths::DefaultMovementContext))
	{
		InputSubsystem->RemoveMappingContext(LegacyMovementContext, Options);
	}

	if (UInputMappingContext* LegacyMouseLookContext = LoadObject<UInputMappingContext>(nullptr, MyGamePlayerControllerInputPaths::DefaultMouseLookContext))
	{
		InputSubsystem->RemoveMappingContext(LegacyMouseLookContext, Options);
	}
}

UEnhancedInputLocalPlayerSubsystem* AMyGamePlayerController::GetEnhancedInputSubsystem() const
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
}

AMyGASPCharacter* AMyGamePlayerController::GetMyGASPCharacter() const
{
	return Cast<AMyGASPCharacter>(GetPawn());
}

AMyGASPCharacter* AMyGamePlayerController::ResolvePoliceSurrenderCharacter() const
{
	if (AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter())
	{
		return MyCharacter;
	}

	const ACitySampleVehicleBase* const CurrentVehicle = Cast<ACitySampleVehicleBase>(GetPawn());
	return CurrentVehicle
		? Cast<AMyGASPCharacter>(CurrentVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver))
		: nullptr;
}

bool AMyGamePlayerController::PreparePoliceSurrenderCharacterForSequence(AMyGASPCharacter* TargetCharacter)
{
	if (!IsValid(TargetCharacter))
	{
		return false;
	}

	if (GetPawn() == TargetCharacter)
	{
		return true;
	}

	ACitySampleVehicleBase* const CurrentVehicle = Cast<ACitySampleVehicleBase>(GetPawn());
	if (!CurrentVehicle)
	{
		return TargetCharacter->GetController() == this;
	}

	if (CurrentVehicle->GetOccupantInSeat(ECitySampleVehicleSeat::Driver) != TargetCharacter)
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderSequence vehicleExit skipped controller=%s vehicle=%s character=%s reason=DriverMismatch"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(CurrentVehicle),
				*VehicleInteractionDebug::GetObjectName(TargetCharacter)));
		return false;
	}

	if (!CurrentVehicle->TryCompletePoliceSurrenderVehicleExit(TargetCharacter))
	{
		VehicleInteractionDebug::Write(
			this,
			FString::Printf(
				TEXT("PoliceSurrenderSequence vehicleExit skipped controller=%s vehicle=%s character=%s reason=ExitFailed"),
				*GetName(),
				*VehicleInteractionDebug::GetObjectName(CurrentVehicle),
				*VehicleInteractionDebug::GetObjectName(TargetCharacter)));
		return false;
	}

	return GetPawn() == TargetCharacter || TargetCharacter->GetController() == this;
}

void AMyGamePlayerController::LogManagedInputDispatch(
	const TCHAR* InputName,
	const TCHAR* Phase,
	const FInputActionValue& Value,
	const AMyGASPCharacter* TargetCharacter,
	const bool bContinuous) const
{
	const APawn* const CurrentPawn = GetPawn();
	const bool bPawnIsVehicle = CurrentPawn && CurrentPawn->IsA<ACitySampleVehicleBase>();
	const bool bInteresting = TargetCharacter == nullptr || bPawnIsVehicle || IsMoveInputIgnored() || IsLookInputIgnored();
	if (!bInteresting)
	{
		return;
	}

	const APlayerCameraManager* const CameraManager = PlayerCameraManager;
	const FString Message = FString::Printf(
		TEXT("ControllerInputDiag input=%s phase=%s controller=%s pawn=%s pawnClass=%s targetCharacter=%s valueType=%d magnitude=%.3f pawnIsVehicle=%d viewTarget=%s ignoreMove=%d ignoreLook=%d controlRot=%s"),
		InputName ? InputName : TEXT("None"),
		Phase ? Phase : TEXT("None"),
		*GetName(),
		*VehicleInteractionDebug::GetObjectName(CurrentPawn),
		*VehicleInteractionDebug::GetClassName(CurrentPawn),
		*VehicleInteractionDebug::GetObjectName(TargetCharacter),
		static_cast<int32>(Value.GetValueType()),
		Value.GetMagnitude(),
		bPawnIsVehicle ? 1 : 0,
		CameraManager ? *VehicleInteractionDebug::GetObjectName(CameraManager->GetViewTarget()) : TEXT("None"),
		IsMoveInputIgnored() ? 1 : 0,
		IsLookInputIgnored() ? 1 : 0,
		*VehicleInteractionDebug::GetRotatorString(GetControlRotation()));

	if (bContinuous)
	{
		VehicleInteractionDebug::WriteThrottled(
			this,
			FString::Printf(TEXT("%s.ControllerInputDiag.%s.%s"), *GetPathName(), InputName ? InputName : TEXT("None"), Phase ? Phase : TEXT("None")),
			0.25f,
			Message);
		return;
	}

	VehicleInteractionDebug::Write(this, Message);
}

bool AMyGamePlayerController::ResolveDamageSourceLocation(
	const FDamageEvent& DamageEvent,
	AController* EventInstigator,
	AActor* DamageCauser,
	FVector& OutSourceLocation) const
{
	if (DamageEvent.IsOfType(FRadialDamageEvent::ClassID))
	{
		const FRadialDamageEvent* RadialDamageEvent = static_cast<const FRadialDamageEvent*>(&DamageEvent);
		if (RadialDamageEvent && !RadialDamageEvent->Origin.IsNearlyZero())
		{
			OutSourceLocation = RadialDamageEvent->Origin;
			return true;
		}
	}

	if (AActor* SourceActor = ResolveDamageSourceActor(EventInstigator, DamageCauser))
	{
		OutSourceLocation = SourceActor->GetActorLocation();
		return true;
	}

	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointDamageEvent = static_cast<const FPointDamageEvent*>(&DamageEvent);
		if (PointDamageEvent && !PointDamageEvent->HitInfo.TraceStart.IsNearlyZero())
		{
			OutSourceLocation = PointDamageEvent->HitInfo.TraceStart;
			return true;
		}
	}

	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointDamageEvent = static_cast<const FPointDamageEvent*>(&DamageEvent);
		if (PointDamageEvent && !PointDamageEvent->ShotDirection.IsNearlyZero())
		{
			const FVector OriginLocation = GetPawn() ? GetPawn()->GetActorLocation() : GetFocalLocation();
			OutSourceLocation = OriginLocation - PointDamageEvent->ShotDirection.GetSafeNormal() * 1000.0f;
			return true;
		}
	}

	return false;
}

AActor* AMyGamePlayerController::ResolveDamageSourceActor(AController* EventInstigator, AActor* DamageCauser) const
{
	const APawn* ControlledPawn = GetPawn();
	if (EventInstigator)
	{
		APawn* InstigatorPawn = EventInstigator->GetPawn();
		if (IsValid(InstigatorPawn) && InstigatorPawn != ControlledPawn)
		{
			return InstigatorPawn;
		}
	}

	if (IsValid(DamageCauser) && DamageCauser != ControlledPawn)
	{
		return DamageCauser;
	}

	return nullptr;
}

float AMyGamePlayerController::CalculateDamageDirectionAngleDegrees(const FVector& SourceLocation) const
{
	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = GetControlRotation();
	GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FRotator PlanarViewRotation(0.0f, ViewRotation.Yaw, 0.0f);
	const FVector ViewForward = FRotationMatrix(PlanarViewRotation).GetUnitAxis(EAxis::X);
	const FVector ViewRight = FRotationMatrix(PlanarViewRotation).GetUnitAxis(EAxis::Y);

	const FVector OriginLocation = GetPawn() ? GetPawn()->GetActorLocation() : ViewLocation;
	FVector DirectionToSource = SourceLocation - OriginLocation;
	DirectionToSource.Z = 0.0f;

	if (DirectionToSource.IsNearlyZero())
	{
		return 180.0f;
	}

	DirectionToSource.Normalize();
	return FMath::RadiansToDegrees(FMath::Atan2(
		FVector::DotProduct(DirectionToSource, ViewRight),
		FVector::DotProduct(DirectionToSource, ViewForward)));
}

void AMyGamePlayerController::MoveInput(const FInputActionValue& Value)
{
	if (HandlePoliceSurrenderDirectionalInput(Value))
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Move"), TEXT("Triggered"), Value, MyCharacter, true);
	if (MyCharacter)
	{
		MyCharacter->MoveInput(Value);
	}
}

void AMyGamePlayerController::LookInput(const FInputActionValue& Value)
{
	if (IsPoliceSurrenderChoiceActive() || ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Look"), TEXT("Triggered"), Value, MyCharacter, true);
	if (MyCharacter)
	{
		MyCharacter->LookInput(Value);
	}
}

void AMyGamePlayerController::StartJumpInput(const FInputActionValue& Value)
{
	if (ConfirmPoliceSurrenderChoiceFromInput(TEXT("Jump")))
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Jump"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StartJumpInput(Value);
	}
}

void AMyGamePlayerController::StopJumpInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Jump"), TEXT("Completed"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StopJumpInput(Value);
	}
}

void AMyGamePlayerController::StartSprintInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Sprint"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StartSprintInput(Value);
	}
}

void AMyGamePlayerController::StopSprintInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Sprint"), TEXT("Completed"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StopSprintInput(Value);
	}
}

void AMyGamePlayerController::ToggleWalkInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	bWalkModeEnabled = !bWalkModeEnabled;

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Walk"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->RefreshDesiredGait();
	}

	VehicleInteractionDebug::Write(
		this,
		FString::Printf(
			TEXT("Controller WalkModeToggle controller=%s pawn=%s walkMode=%d"),
			*GetName(),
			*VehicleInteractionDebug::GetObjectName(GetPawn()),
			bWalkModeEnabled ? 1 : 0));
}

void AMyGamePlayerController::ToggleCrouchInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Crouch"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->ToggleCrouchInput(Value);
	}
}

void AMyGamePlayerController::StartAimInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Aim"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StartAimInput(Value);
	}
}

void AMyGamePlayerController::StopAimInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Aim"), TEXT("Completed"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StopAimInput(Value);
	}
}

void AMyGamePlayerController::ToggleStrafeInput(const FInputActionValue& Value)
{
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Strafe"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->ToggleStrafeInput(Value);
	}
}

void AMyGamePlayerController::StartWeaponFireInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ConfirmPoliceSurrenderChoiceFromInput(TEXT("Fire")))
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Fire"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StartWeaponFireInput(Value);
	}
}

void AMyGamePlayerController::StopWeaponFireInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (IsPoliceSurrenderChoiceActive() || ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Fire"), TEXT("Completed"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->StopWeaponFireInput(Value);
	}
}

void AMyGamePlayerController::ReloadWeaponInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Reload"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->ReloadWeaponInput(Value);
	}
}

void AMyGamePlayerController::SelectPistolInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("SelectPistol"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->SelectPistolInput(Value);
	}
}

void AMyGamePlayerController::SelectRifleInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("SelectRifle"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->SelectRifleInput(Value);
	}
}

void AMyGamePlayerController::SelectShotgunInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("SelectShotgun"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->SelectShotgunInput(Value);
	}
}

void AMyGamePlayerController::SelectMineInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("SelectMine"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->SelectMineInput(Value);
	}
}

void AMyGamePlayerController::DetonateMineInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("DetonateMine"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->DetonateMineInput(Value);
	}
}

void AMyGamePlayerController::NextWeaponInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("NextWeapon"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->NextWeaponInput(Value);
	}
}

void AMyGamePlayerController::PreviousWeaponInput(const FInputActionValue& Value)
{
	if (IsBaseBuildingPlacementInputActive())
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("PreviousWeapon"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->PreviousWeaponInput(Value);
	}
}

void AMyGamePlayerController::InteractVehicleInput(const FInputActionValue& Value)
{
	if (ConfirmPoliceSurrenderChoiceFromInput(TEXT("Interact")))
	{
		return;
	}
	if (ShouldBlockGameplayInputForPoliceSurrender())
	{
		return;
	}

	AMyGASPCharacter* const MyCharacter = GetMyGASPCharacter();
	LogManagedInputDispatch(TEXT("Interact"), TEXT("Started"), Value, MyCharacter);
	if (MyCharacter)
	{
		MyCharacter->InteractVehicleInput(Value);
	}
}
