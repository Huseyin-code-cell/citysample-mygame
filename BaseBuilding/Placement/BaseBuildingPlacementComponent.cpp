#include "MyGame/BaseBuilding/Placement/BaseBuildingPlacementComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Blueprint/UserWidget.h"
#include "Engine/CollisionProfile.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingActor.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingPieceActor.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingPreviewActor.h"
#include "MyGame/BaseBuilding/Data/BuildingCatalogDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingDefinition.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "MyGame/BaseBuilding/Runtime/BaseBuildingSubsystem.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingCatalogWidget.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingDemolishHintWidget.h"
#include "MyGame/BaseBuilding/UI/BaseBuildingPlacementHintWidget.h"
#include "MyGame/Character/MyGamePlayerController.h"

namespace
{
	constexpr TCHAR GlobalInputContextPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IMC_BaseBuilding_Global.IMC_BaseBuilding_Global");
	constexpr TCHAR PlacementInputContextPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IMC_BaseBuilding_Placement.IMC_BaseBuilding_Placement");
	constexpr TCHAR InteractionInputContextPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IMC_BaseBuilding_Interaction.IMC_BaseBuilding_Interaction");
	constexpr TCHAR ToggleActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildMode.IA_BuildMode");
	constexpr TCHAR DemolishActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildDemolish.IA_BuildDemolish");
	constexpr TCHAR ProductionControlActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BaseProductionPanel.IA_BaseProductionPanel");
	constexpr TCHAR ConfirmActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildConfirm.IA_BuildConfirm");
	constexpr TCHAR CancelActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildCancel.IA_BuildCancel");
	constexpr TCHAR RotateActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildRotate.IA_BuildRotate");
	constexpr TCHAR RotateAxisActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildRotateWheel.IA_BuildRotateWheel");
	constexpr TCHAR SelectPieceSlot1ActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildPieceSlot1.IA_BuildPieceSlot1");
	constexpr TCHAR SelectPieceSlot2ActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildPieceSlot2.IA_BuildPieceSlot2");
	constexpr TCHAR SelectPieceSlot3ActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildPieceSlot3.IA_BuildPieceSlot3");
	constexpr TCHAR ContributeActionPath[] = TEXT("/Game/GAME/BaseBuilding/Input/IA_BuildContribute.IA_BuildContribute");
	constexpr TCHAR HologramMaterialPath[] = TEXT("/Game/GAME/BaseBuilding/Materials/M_BaseBuildingHologram.M_BaseBuildingHologram");
	constexpr TCHAR CatalogDefinitionPath[] = TEXT("/Game/GAME/BaseBuilding/DataAssets/Kataloglar/DA_BinaKatalogu_Varsayilan.DA_BinaKatalogu_Varsayilan");
	constexpr TCHAR CatalogWidgetClassPath[] = TEXT("/Game/GAME/BaseBuilding/UI/WBP_BinaKatalogu.WBP_BinaKatalogu_C");
	constexpr TCHAR PlacementHintWidgetClassPath[] = TEXT("/Game/GAME/BaseBuilding/UI/WBP_BinaYerlestirmeBilgi.WBP_BinaYerlestirmeBilgi_C");
	constexpr TCHAR DemolishHintWidgetClassPath[] = TEXT("/Game/GAME/BaseBuilding/UI/WBP_BinaYikmaBilgi.WBP_BinaYikmaBilgi_C");

	TAutoConsoleVariable<int32> CVarLogStairsPlacement(
		TEXT("CitySample.BaseBuilding.LogStairsPlacement"),
		0,
		TEXT("Merdiven yerlestirme debug loglarini acar. 0=Kapali, 1=Ozet log."));

	const TCHAR* DefaultBuildingDefinitionCandidates[] =
	{
		TEXT("/Game/GAME/BaseBuilding/DataAssets/Binalar/DA_Bina_GeriDonusumTezgahi.DA_Bina_GeriDonusumTezgahi"),
		TEXT("/Game/GAME/BaseBuilding/DataAssets/Kaynaklar/DA_Bina_GeriDonusumTezgahi.DA_Bina_GeriDonusumTezgahi"),
		TEXT("/Game/GAME/BaseBuilding/DataAssets/Binalar/DA_Bina_DeneyMasasi.DA_Bina_DeneyMasasi")
	};

	const TCHAR* DefaultPieceDefinitionCandidates[] =
	{
		TEXT("/Game/GAME/BaseBuilding/DataAssets/YapiParcalari/DA_YapiParcasi_Zemin.DA_YapiParcasi_Zemin"),
		TEXT("/Game/GAME/BaseBuilding/DataAssets/YapiParcalari/DA_YapiParcasi_Duvar.DA_YapiParcasi_Duvar"),
		TEXT("/Game/GAME/BaseBuilding/DataAssets/YapiParcalari/DA_YapiParcasi_Cati.DA_YapiParcasi_Cati"),
		TEXT("/Game/GAME/BaseBuilding/DataAssets/YapiParcalari/DA_YapiParcasi_Merdiven.DA_YapiParcasi_Merdiven")
	};

	float GetMeshBottomOffsetZ(const UStaticMesh* Mesh, const FVector& Scale)
	{
		if (!Mesh)
		{
			return 0.0f;
		}

		const FBoxSphereBounds MeshBounds = Mesh->GetBounds();
		return -(MeshBounds.Origin.Z - MeshBounds.BoxExtent.Z) * FMath::Abs(Scale.Z);
	}

	float GetMeshTopOffsetZ(const UStaticMesh* Mesh, const FVector& Scale)
	{
		if (!Mesh)
		{
			return 0.0f;
		}

		const FBoxSphereBounds MeshBounds = Mesh->GetBounds();
		return (MeshBounds.Origin.Z + MeshBounds.BoxExtent.Z) * FMath::Abs(Scale.Z);
	}

	struct FBaseBuildingSnapCandidate
	{
		FTransform PlacementTransform = FTransform::Identity;
		TWeakObjectPtr<const ABaseBuildingPieceActor> TargetPiece;
		FName SourceSocketId = NAME_None;
		FName TargetSocketId = NAME_None;
		float Score = TNumericLimits<float>::Max();
	};

	struct FBaseBuildingWallEdgeCandidate
	{
		FTransform PlacementTransform = FTransform::Identity;
		FVector EdgeAnchorWorldLocation = FVector::ZeroVector;
		TWeakObjectPtr<const ABaseBuildingPieceActor> FoundationPiece;
		float Score = TNumericLimits<float>::Max();
	};

	struct FBaseBuildingFoundationEdgeCandidate
	{
		int32 OffsetX = 0;
		int32 OffsetY = 0;
		float Score = TNumericLimits<float>::Max();
	};

	struct FBaseBuildingFoundationGridCandidate
	{
		FTransform PlacementTransform = FTransform::Identity;
		TWeakObjectPtr<const ABaseBuildingPieceActor> SupportPiece;
		FVector GridOriginLocation = FVector::ZeroVector;
		int32 GridX = 0;
		int32 GridY = 0;
		int32 GridLevel = 0;
		float GridYawDegrees = 0.0f;
		float GridSize = 400.0f;
		float GridLevelHeight = 240.0f;
		float Score = TNumericLimits<float>::Max();
	};

	struct FBaseBuildingStairsCandidate
	{
		FTransform PlacementTransform = FTransform::Identity;
		TWeakObjectPtr<const ABaseBuildingPieceActor> SupportPiece;
		FVector GridOriginLocation = FVector::ZeroVector;
		int32 BaseGridX = 0;
		int32 BaseGridY = 0;
		int32 BaseGridLevel = 0;
		int32 ExitGridX = 0;
		int32 ExitGridY = 0;
		int32 ExitGridLevel = 1;
		int32 ForwardX = 1;
		int32 ForwardY = 0;
		int32 FootprintLengthCells = 2;
		int32 FootprintWidthCells = 1;
		float GridYawDegrees = 0.0f;
		float GridSize = 400.0f;
		float GridLevelHeight = 240.0f;
		float Score = TNumericLimits<float>::Max();
	};

	struct FBaseBuildingStairLayout
	{
		int32 FootprintLengthCells = 2;
		int32 FootprintWidthCells = 1;
		int32 ExitForwardCells = 1;
		int32 ExitRightCells = 0;
		int32 RiseLevels = 1;
		FVector ScaledBaseSocketLocation = FVector::ZeroVector;
		bool bHasBaseSocket = false;
		bool bHasExitSocket = false;
	};

	bool ShouldFlipSocketFacing(const FBaseBuildingSnapSocket& SourceSocket)
	{
		return SourceSocket.SocketType == EBaseBuildingSnapSocketType::FoundationEdge ||
			SourceSocket.SocketType == EBaseBuildingSnapSocketType::WallBottom ||
			SourceSocket.SocketType == EBaseBuildingSnapSocketType::WallSide;
	}

	bool IsEdgeLikeSnapPair(const FBaseBuildingSnapSocket& SourceSocket, const FBaseBuildingSnapSocket& TargetSocket)
	{
		return SourceSocket.SocketType == EBaseBuildingSnapSocketType::FoundationEdge ||
			SourceSocket.SocketType == EBaseBuildingSnapSocketType::WallBottom ||
			SourceSocket.SocketType == EBaseBuildingSnapSocketType::WallSide ||
			TargetSocket.SocketType == EBaseBuildingSnapSocketType::FoundationEdge ||
			TargetSocket.SocketType == EBaseBuildingSnapSocketType::WallSide;
	}

	FVector GetScaledWallBaseAnchorOffset(const UStaticMesh* Mesh, const FVector& Scale)
	{
		if (!Mesh)
		{
			return FVector::ZeroVector;
		}

		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		const FVector AbsScale = Scale.GetAbs();
		return FVector(
			Bounds.Origin.X * AbsScale.X,
			(Bounds.Origin.Y - Bounds.BoxExtent.Y) * AbsScale.Y,
			(Bounds.Origin.Z - Bounds.BoxExtent.Z) * AbsScale.Z);
	}

	float CalculateFiniteEdgeDistance(const FVector& LocalPoint, const bool bXAxisEdge, const float EdgeSign, const float HalfGridSize)
	{
		const float PerpendicularDistance = bXAxisEdge
			? FMath::Abs(LocalPoint.X - EdgeSign * HalfGridSize)
			: FMath::Abs(LocalPoint.Y - EdgeSign * HalfGridSize);
		const float AlongDistance = bXAxisEdge
			? FMath::Max(0.0f, FMath::Abs(LocalPoint.Y) - HalfGridSize)
			: FMath::Max(0.0f, FMath::Abs(LocalPoint.X) - HalfGridSize);
		return FMath::Sqrt(FMath::Square(PerpendicularDistance) + FMath::Square(AlongDistance));
	}

	float GetWallYawForFoundationEdge(const FRotator& FoundationRotation, const bool bXAxisEdge, const float EdgeSign)
	{
		float EdgeYaw = FoundationRotation.Yaw;
		if (bXAxisEdge)
		{
			EdgeYaw += EdgeSign > 0.0f ? 90.0f : 270.0f;
		}
		else
		{
			EdgeYaw += EdgeSign > 0.0f ? 180.0f : 0.0f;
		}

		return FRotator::ClampAxis(EdgeYaw);
	}

	float GetWallYawForGridEdgeNormal(const float GridYawDegrees, const FIntPoint& EdgeNormal)
	{
		if (EdgeNormal.X > 0)
		{
			return FRotator::ClampAxis(GridYawDegrees + 90.0f);
		}

		if (EdgeNormal.X < 0)
		{
			return FRotator::ClampAxis(GridYawDegrees + 270.0f);
		}

		return FRotator::ClampAxis(GridYawDegrees + (EdgeNormal.Y > 0 ? 180.0f : 0.0f));
	}

	FVector GetFoundationGridCellWorldLocation(
		const FVector& GridOriginLocation,
		const int32 GridX,
		const int32 GridY,
		const float GridYawDegrees,
		const float GridSize,
		const int32 GridLevel = 0,
		const float GridLevelHeight = 0.0f)
	{
		const FQuat GridRotation = FRotator(0.0f, GridYawDegrees, 0.0f).Quaternion();
		return GridOriginLocation +
			GridRotation.RotateVector(FVector(GridX * GridSize, GridY * GridSize, 0.0f)) +
			FVector(0.0f, 0.0f, FMath::Max(0, GridLevel) * FMath::Max(0.0f, GridLevelHeight));
	}

	FIntPoint GetNearestGridDirectionFromYaw(const float WorldYawDegrees, const float GridYawDegrees, float& OutDirectionYawDegrees)
	{
		const float LocalYaw = FRotator::NormalizeAxis(WorldYawDegrees - GridYawDegrees);
		const int32 QuarterTurn = ((FMath::RoundToInt(LocalYaw / 90.0f) % 4) + 4) % 4;
		switch (QuarterTurn)
		{
		case 1:
			OutDirectionYawDegrees = FRotator::ClampAxis(GridYawDegrees + 90.0f);
			return FIntPoint(0, 1);
		case 2:
			OutDirectionYawDegrees = FRotator::ClampAxis(GridYawDegrees + 180.0f);
			return FIntPoint(-1, 0);
		case 3:
			OutDirectionYawDegrees = FRotator::ClampAxis(GridYawDegrees + 270.0f);
			return FIntPoint(0, -1);
		default:
			OutDirectionYawDegrees = FRotator::ClampAxis(GridYawDegrees);
			return FIntPoint(1, 0);
		}
	}

	FIntPoint GetGridRightDirection(const FIntPoint& ForwardDirection)
	{
		return FIntPoint(-ForwardDirection.Y, ForwardDirection.X);
	}

	const TCHAR* GetPieceCategoryDebugName(const ABaseBuildingPieceActor* PieceActor)
	{
		if (!PieceActor)
		{
			return TEXT("None");
		}

		switch (PieceActor->GetPieceCategory())
		{
		case EBaseBuildingPieceCategory::Foundation:
			return TEXT("Foundation");
		case EBaseBuildingPieceCategory::Wall:
			return TEXT("Wall");
		case EBaseBuildingPieceCategory::Roof:
			return TEXT("Roof");
		case EBaseBuildingPieceCategory::Door:
			return TEXT("Door");
		case EBaseBuildingPieceCategory::Stairs:
			return TEXT("Stairs");
		default:
			return TEXT("Unknown");
		}
	}

	bool IsLandscapePlacementSurface(const AActor* Actor)
	{
		if (!Actor)
		{
			return false;
		}

		for (const UClass* ActorClass = Actor->GetClass(); ActorClass; ActorClass = ActorClass->GetSuperClass())
		{
			if (ActorClass->GetName().Contains(TEXT("Landscape")))
			{
				return true;
			}
		}

		const FString ActorName = Actor->GetName();
		return ActorName.StartsWith(TEXT("Landscape")) || ActorName.Contains(TEXT("Landscape_"));
	}

	FVector ScaleLocalLocation(const FVector& LocalLocation, const FVector& Scale)
	{
		const FVector AbsScale = Scale.GetAbs();
		return FVector(LocalLocation.X * AbsScale.X, LocalLocation.Y * AbsScale.Y, LocalLocation.Z * AbsScale.Z);
	}

	bool TryGetScaledSocketLocation(
		const UStaticMesh* Mesh,
		const FName SocketName,
		const FVector& Scale,
		FVector& OutScaledSocketLocation)
	{
		if (!Mesh || SocketName.IsNone())
		{
			return false;
		}

		const UStaticMeshSocket* Socket = Mesh->FindSocket(SocketName);
		if (!Socket)
		{
			return false;
		}

		OutScaledSocketLocation = ScaleLocalLocation(Socket->RelativeLocation, Scale);
		return true;
	}

	FBaseBuildingStairLayout BuildStairLayout(
		const UBuildingPieceDefinition* PieceDefinition,
		const UStaticMesh* Mesh,
		const FVector& PieceScale,
		const float GridSize,
		const float GridLevelHeight)
	{
		FBaseBuildingStairLayout Layout;
		if (!PieceDefinition)
		{
			return Layout;
		}

		Layout.FootprintLengthCells = FMath::Max(1, PieceDefinition->StairLengthCells);
		Layout.FootprintWidthCells = FMath::Max(1, PieceDefinition->StairWidthCells);
		Layout.ExitForwardCells = FMath::Max(0, PieceDefinition->StairExitForwardCells);
		Layout.ExitRightCells = PieceDefinition->StairExitRightCells;
		Layout.RiseLevels = FMath::Max(1, PieceDefinition->StairRiseLevels);

		FVector BaseSocketLocation = FVector::ZeroVector;
		FVector ExitSocketLocation = FVector::ZeroVector;
		Layout.bHasBaseSocket = TryGetScaledSocketLocation(Mesh, PieceDefinition->StairBaseSocketName, PieceScale, BaseSocketLocation);
		Layout.bHasExitSocket = TryGetScaledSocketLocation(Mesh, PieceDefinition->StairExitSocketName, PieceScale, ExitSocketLocation);
		if (Layout.bHasBaseSocket)
		{
			Layout.ScaledBaseSocketLocation = BaseSocketLocation;
		}

		if (Layout.bHasBaseSocket && Layout.bHasExitSocket)
		{
			const FVector SocketDelta = ExitSocketLocation - BaseSocketLocation;
			const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
			const float EffectiveLevelHeight = FMath::Max(50.0f, GridLevelHeight);
			Layout.ExitForwardCells = FMath::Max(0, FMath::RoundToInt(SocketDelta.X / EffectiveGridSize));
			Layout.ExitRightCells = FMath::RoundToInt(SocketDelta.Y / EffectiveGridSize);
			Layout.RiseLevels = FMath::Max(1, FMath::RoundToInt(SocketDelta.Z / EffectiveLevelHeight));
			Layout.FootprintLengthCells = FMath::Max(Layout.FootprintLengthCells, FMath::Max(1, Layout.ExitForwardCells + 1));
		}

		return Layout;
	}

	void HideAndDestroyStructureActor(AActor* StructureActor)
	{
		if (!StructureActor)
		{
			return;
		}

		StructureActor->SetActorEnableCollision(false);
		StructureActor->SetActorHiddenInGame(true);

		TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents(StructureActor);
		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (!PrimitiveComponent)
			{
				continue;
			}

			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (UMeshComponent* MeshComponent = Cast<UMeshComponent>(PrimitiveComponent))
			{
				MeshComponent->SetOverlayMaterial(nullptr);
			}
			PrimitiveComponent->SetHiddenInGame(true, true);
			PrimitiveComponent->SetVisibility(false, true);
		}

		StructureActor->Destroy();
	}
}

UBaseBuildingPlacementComponent::UBaseBuildingPlacementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PreviewActorClass = ABaseBuildingPreviewActor::StaticClass();
}

void UBaseBuildingPlacementComponent::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		SetComponentTickEnabled(false);
		return;
	}

	ResolveInputAssets();
	ResolvePreviewMaterial();
	ResolveCatalogAssets();
	AddGlobalInputContexts();
	SetComponentTickEnabled(true);
}

void UBaseBuildingPlacementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelPlacement();
	HideDemolishHintWidget();
	RemoveGlobalInputContexts();
	Super::EndPlay(EndPlayReason);
}

void UBaseBuildingPlacementComponent::TickComponent(
	const float DeltaTime,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bPlacementActive)
	{
		UpdatePlacementPreview();
	}
	else
	{
		UpdateDestroyHintWidget();
	}
}

void UBaseBuildingPlacementComponent::BindInput(UEnhancedInputComponent* EnhancedInputComponent)
{
	if (!EnhancedInputComponent)
	{
		return;
	}

	ResolveInputAssets();

	if (ToggleBuildModeAction)
	{
		EnhancedInputComponent->BindAction(
			ToggleBuildModeAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::ToggleBuildModeInput);
	}

	if (DemolishStructureAction)
	{
		EnhancedInputComponent->BindAction(
			DemolishStructureAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::DemolishStructureInput);
	}

	if (ProductionControlAction)
	{
		EnhancedInputComponent->BindAction(
			ProductionControlAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::ToggleProductionControlInput);
	}

	if (ConfirmPlacementAction)
	{
		EnhancedInputComponent->BindAction(
			ConfirmPlacementAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::ConfirmPlacementInput);
	}

	if (CancelPlacementAction)
	{
		EnhancedInputComponent->BindAction(
			CancelPlacementAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::CancelPlacementInput);
	}

	if (RotatePlacementAction)
	{
		EnhancedInputComponent->BindAction(
			RotatePlacementAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::RotatePlacementInput);
	}

	if (RotatePlacementAxisAction)
	{
		EnhancedInputComponent->BindAction(
			RotatePlacementAxisAction,
			ETriggerEvent::Triggered,
			this,
			&ThisClass::RotatePlacementAxisInput);
	}

	if (SelectPieceSlot1Action)
	{
		EnhancedInputComponent->BindAction(
			SelectPieceSlot1Action,
			ETriggerEvent::Started,
			this,
			&ThisClass::SelectPieceSlot1Input);
	}

	if (SelectPieceSlot2Action)
	{
		EnhancedInputComponent->BindAction(
			SelectPieceSlot2Action,
			ETriggerEvent::Started,
			this,
			&ThisClass::SelectPieceSlot2Input);
	}

	if (SelectPieceSlot3Action)
	{
		EnhancedInputComponent->BindAction(
			SelectPieceSlot3Action,
			ETriggerEvent::Started,
			this,
			&ThisClass::SelectPieceSlot3Input);
	}

	if (ContributeResourcesAction)
	{
		EnhancedInputComponent->BindAction(
			ContributeResourcesAction,
			ETriggerEvent::Started,
			this,
			&ThisClass::ContributeResourcesInput);
	}
}

bool UBaseBuildingPlacementComponent::StartPlacement(UBuildingDefinition* InBuildingDefinition)
{
	APlayerController* PlayerController = GetOwningPlayerController();
	UWorld* World = GetWorld();
	if (!PlayerController || !PlayerController->IsLocalPlayerController() || !World)
	{
		return false;
	}

	ResolveCatalogAssets();
	UBuildingDefinition* BuildingDefinition = InBuildingDefinition ? InBuildingDefinition : ResolveDefaultBuildingDefinition();
	if (!BuildingDefinition)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("YerlestirmeBaslatilamadi sebep=VarsayilanBinaYok controller=%s"), *GetNameSafe(PlayerController));
		return false;
	}

	UStaticMesh* PreviewMesh = ResolvePreviewMesh(BuildingDefinition);
	if (!PreviewMesh)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("YerlestirmeBaslatilamadi sebep=MeshYok bina=%s"), *BuildingDefinition->GetBuildingId().ToString());
		return false;
	}

	CancelPlacement();

	ActiveBuildingDefinition = BuildingDefinition;
	ActivePieceDefinition = nullptr;
	bPlacementActive = true;
	bLastPlacementValid = false;
	ClearPendingFoundationGridCell();
	ClearPendingStairsGridPlacement();
	CurrentYawDegrees = PlayerController->GetControlRotation().Yaw;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = PlayerController;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.ObjectFlags |= RF_Transient;

	PreviewActor = World->SpawnActor<ABaseBuildingPreviewActor>(
		PreviewActorClass ? PreviewActorClass.Get() : ABaseBuildingPreviewActor::StaticClass(),
		FTransform::Identity,
		SpawnParams);
	if (!PreviewActor)
	{
		bPlacementActive = false;
		ActiveBuildingDefinition = nullptr;
		return false;
	}

	PreviewActor->SetPreviewMesh(PreviewMesh);
	PreviewActor->SetPreviewOverlayMaterial(HologramOverlayMaterial);
	PreviewActor->SetPreviewColor(NeutralPreviewColor);

	AddPlacementInputContext();
	ShowPlacementHintWidget();
	SetComponentTickEnabled(true);
	UpdatePlacementPreview();

	UE_LOG(LogBaseBuilding, Log, TEXT("YerlestirmeBasladi bina=%s"), *BuildingDefinition->GetBuildingId().ToString());
	return true;
}

bool UBaseBuildingPlacementComponent::StartPiecePlacement(UBuildingPieceDefinition* InPieceDefinition)
{
	APlayerController* PlayerController = GetOwningPlayerController();
	UWorld* World = GetWorld();
	if (!PlayerController || !PlayerController->IsLocalPlayerController() || !World)
	{
		return false;
	}

	ResolveCatalogAssets();
	UBuildingPieceDefinition* PieceDefinition = InPieceDefinition ? InPieceDefinition : ResolveDefaultBuildingPieceDefinition();
	if (!PieceDefinition)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("YapiParcasiYerlestirmeBaslatilamadi sebep=VarsayilanParcaYok controller=%s"), *GetNameSafe(PlayerController));
		return false;
	}

	UStaticMesh* PreviewMesh = ResolvePreviewMesh(PieceDefinition);
	if (!PreviewMesh)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("YapiParcasiYerlestirmeBaslatilamadi sebep=MeshYok parca=%s"), *PieceDefinition->GetPieceId().ToString());
		return false;
	}

	CancelPlacement();

	ActiveBuildingDefinition = nullptr;
	ActivePieceDefinition = PieceDefinition;
	bPlacementActive = true;
	bLastPlacementValid = false;
	ClearPendingFoundationGridCell();
	ClearPendingStairsGridPlacement();
	CurrentYawDegrees = PlayerController->GetControlRotation().Yaw;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = PlayerController;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.ObjectFlags |= RF_Transient;

	PreviewActor = World->SpawnActor<ABaseBuildingPreviewActor>(
		PreviewActorClass ? PreviewActorClass.Get() : ABaseBuildingPreviewActor::StaticClass(),
		FTransform::Identity,
		SpawnParams);
	if (!PreviewActor)
	{
		bPlacementActive = false;
		ActivePieceDefinition = nullptr;
		return false;
	}

	PreviewActor->SetPreviewMesh(PreviewMesh);
	PreviewActor->SetPreviewOverlayMaterial(HologramOverlayMaterial);
	PreviewActor->SetPreviewColor(NeutralPreviewColor);

	AddPlacementInputContext();
	ShowPlacementHintWidget();
	SetComponentTickEnabled(true);
	UpdatePlacementPreview();

	UE_LOG(LogBaseBuilding, Log, TEXT("YapiParcasiYerlestirmeBasladi parca=%s"), *PieceDefinition->GetPieceId().ToString());
	return true;
}

void UBaseBuildingPlacementComponent::CancelPlacement()
{
	if (!bPlacementActive && !PreviewActor)
	{
		RemovePlacementInputContext();
		HidePlacementHintWidget();
		HideCatalogWidget();
		ClearPendingFoundationGridCell();
		ClearPendingStairsGridPlacement();
		return;
	}

	DestroyPreviewActor();
	HidePlacementHintWidget();
	HideCatalogWidget();
	bPlacementActive = false;
	bLastPlacementValid = false;
	ClearPendingFoundationGridCell();
	ClearPendingStairsGridPlacement();
	ActiveBuildingDefinition = nullptr;
	ActivePieceDefinition = nullptr;
	SetComponentTickEnabled(true);
	RemovePlacementInputContext();

	UE_LOG(LogBaseBuilding, Log, TEXT("YerlestirmeIptal"));
}

bool UBaseBuildingPlacementComponent::ConfirmPlacement()
{
	if (!bPlacementActive || !bLastPlacementValid || (!ActiveBuildingDefinition && !ActivePieceDefinition))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (ActivePieceDefinition)
	{
		TSubclassOf<ABaseBuildingPieceActor> ActorClass = ActivePieceDefinition->PieceActorClass;
		if (!ActorClass)
		{
			ActorClass = ABaseBuildingPieceActor::StaticClass();
		}

		ABaseBuildingPieceActor* PieceActor = World->SpawnActorDeferred<ABaseBuildingPieceActor>(
			ActorClass,
			LastValidPlacementTransform,
			GetOwner(),
			nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!PieceActor)
		{
			return false;
		}

		PieceActor->InitializeAsConstruction(ActivePieceDefinition);
		if (ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Foundation && bLastPlacementHasFoundationGridCell)
		{
			PieceActor->SetGridCell(
				LastPlacementGridOriginLocation,
				LastPlacementGridX,
				LastPlacementGridY,
				LastPlacementGridYawDegrees,
				LastPlacementGridSize,
				LastPlacementGridLevel,
				LastPlacementGridLevelHeight);
		}
		if (ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Stairs && bLastPlacementHasStairsGridPlacement)
		{
			PieceActor->SetGridCell(
				LastStairsGridOriginLocation,
				LastStairsBaseGridX,
				LastStairsBaseGridY,
				LastStairsGridYawDegrees,
				LastStairsGridSize,
				LastStairsBaseGridLevel,
				LastStairsGridLevelHeight);
			PieceActor->SetStairExitGridAnchor(
				LastStairsGridOriginLocation,
				LastStairsExitGridX,
				LastStairsExitGridY,
				LastStairsExitGridLevel,
				LastStairsGridYawDegrees,
				LastStairsGridSize,
				LastStairsGridLevelHeight);
		}
		PieceActor->FinishSpawning(LastValidPlacementTransform);
		const int32 DepositedAmount = PieceActor->DepositConstructionResourcesFromSubsystem();

		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("YapiParcasiYerlestirmeOnaylandi actor=%s parca=%s ilkKaynak=%d tamam=%d"),
			*GetNameSafe(PieceActor),
			*ActivePieceDefinition->GetPieceId().ToString(),
			DepositedAmount,
			PieceActor->AreConstructionResourcesComplete() ? 1 : 0);

		if (!bKeepPiecePlacementAfterConfirm)
		{
			CancelPlacement();
			return true;
		}

		bLastPlacementValid = false;
		ClearPendingFoundationGridCell();
		ClearPendingStairsGridPlacement();
		UpdatePlacementPreview();
		return true;
	}

	TSubclassOf<ABaseBuildingActor> ActorClass = ActiveBuildingDefinition->BuildingActorClass;
	if (!ActorClass)
	{
		ActorClass = ABaseBuildingActor::StaticClass();
	}

	ABaseBuildingActor* BuildingActor = World->SpawnActorDeferred<ABaseBuildingActor>(
		ActorClass,
		LastValidPlacementTransform,
		GetOwner(),
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!BuildingActor)
	{
		return false;
	}

	BuildingActor->InitializeAsConstruction(ActiveBuildingDefinition);
	BuildingActor->FinishSpawning(LastValidPlacementTransform);
	const int32 DepositedAmount = BuildingActor->DepositConstructionResourcesFromSubsystem();

	UE_LOG(
		LogBaseBuilding,
		Log,
		TEXT("YerlestirmeOnaylandi actor=%s bina=%s ilkKaynak=%d tamam=%d"),
		*GetNameSafe(BuildingActor),
		*ActiveBuildingDefinition->GetBuildingId().ToString(),
		DepositedAmount,
		BuildingActor->AreConstructionResourcesComplete() ? 1 : 0);

	CancelPlacement();
	return true;
}

void UBaseBuildingPlacementComponent::RotatePlacement(const float Degrees)
{
	CurrentYawDegrees = FRotator::ClampAxis(CurrentYawDegrees + Degrees);
	UpdatePlacementPreview();
}

bool UBaseBuildingPlacementComponent::SelectCatalogBuilding(UBuildingDefinition* InBuildingDefinition)
{
	if (!InBuildingDefinition)
	{
		return false;
	}

	CatalogSelectedBuildingDefinition = InBuildingDefinition;
	if (CatalogWidget)
	{
		CatalogWidget->SetSelectedBuilding(CatalogSelectedBuildingDefinition);
	}

	UE_LOG(LogBaseBuilding, Log, TEXT("KatalogBinaSecildi bina=%s"), *InBuildingDefinition->GetBuildingId().ToString());
	return true;
}

bool UBaseBuildingPlacementComponent::SelectCatalogPiece(UBuildingPieceDefinition* InPieceDefinition)
{
	if (!InPieceDefinition)
	{
		return false;
	}

	CatalogSelectedPieceDefinition = InPieceDefinition;
	if (CatalogWidget)
	{
		CatalogWidget->SetSelectedPiece(CatalogSelectedPieceDefinition);
	}

	UE_LOG(LogBaseBuilding, Log, TEXT("KatalogYapiParcasiSecildi parca=%s"), *InPieceDefinition->GetPieceId().ToString());
	return true;
}

bool UBaseBuildingPlacementComponent::StartPlacementFromCatalog(UBuildingDefinition* InBuildingDefinition)
{
	UBuildingDefinition* BuildingDefinition = InBuildingDefinition ? InBuildingDefinition : CatalogSelectedBuildingDefinition.Get();
	if (!BuildingDefinition)
	{
		BuildingDefinition = ResolveDefaultBuildingDefinition();
	}

	if (!BuildingDefinition)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("KatalogYerlestirmeBaslatilamadi sebep=BinaSecimiYok"));
		return false;
	}

	CatalogSelectedBuildingDefinition = BuildingDefinition;
	return StartPlacement(BuildingDefinition);
}

bool UBaseBuildingPlacementComponent::StartPiecePlacementFromCatalog(UBuildingPieceDefinition* InPieceDefinition)
{
	UBuildingPieceDefinition* PieceDefinition = InPieceDefinition ? InPieceDefinition : CatalogSelectedPieceDefinition.Get();
	if (!PieceDefinition)
	{
		PieceDefinition = ResolveDefaultBuildingPieceDefinition();
	}

	if (!PieceDefinition)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("KatalogYapiParcasiYerlestirmeBaslatilamadi sebep=ParcaSecimiYok"));
		return false;
	}

	CatalogSelectedPieceDefinition = PieceDefinition;
	return StartPiecePlacement(PieceDefinition);
}

int32 UBaseBuildingPlacementComponent::ContributeResourcesToNearestConstruction()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return 0;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingContribute), false, Pawn);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(FMath::Max(ResourceContributionRadius, StructureBulkContributionRadius));
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	if (!World->OverlapMultiByObjectType(
		Overlaps,
		Pawn->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		Shape,
		QueryParams))
	{
		return 0;
	}

	struct FPieceContributionCandidate
	{
		ABaseBuildingPieceActor* Piece = nullptr;
		float DistanceSq = TNumericLimits<float>::Max();
	};

	TArray<FPieceContributionCandidate> PieceCandidates;
	TSet<ABaseBuildingPieceActor*> SeenPieces;
	ABaseBuildingActor* BestBuilding = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ABaseBuildingActor* BuildingActor = Cast<ABaseBuildingActor>(Overlap.GetActor());
		if (BuildingActor && BuildingActor->IsWaitingForConstructionResources())
		{
			const float DistanceSq = FVector::DistSquared(Pawn->GetActorLocation(), BuildingActor->GetActorLocation());
			if (DistanceSq <= FMath::Square(ResourceContributionRadius) && DistanceSq < BestDistanceSq)
			{
				BestDistanceSq = DistanceSq;
				BestBuilding = BuildingActor;
			}
		}

		ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (PieceActor && PieceActor->IsWaitingForConstructionResources() && !SeenPieces.Contains(PieceActor))
		{
			const float DistanceSq = FVector::DistSquared(Pawn->GetActorLocation(), PieceActor->GetActorLocation());
			if (DistanceSq <= FMath::Square(StructureBulkContributionRadius))
			{
				SeenPieces.Add(PieceActor);
				FPieceContributionCandidate& Candidate = PieceCandidates.AddDefaulted_GetRef();
				Candidate.Piece = PieceActor;
				Candidate.DistanceSq = DistanceSq;
			}
		}
	}

	if (PieceCandidates.Num() > 0)
	{
		PieceCandidates.Sort([](const FPieceContributionCandidate& Left, const FPieceContributionCandidate& Right)
		{
			return Left.DistanceSq < Right.DistanceSq;
		});

		int32 DepositedTotal = 0;
		int32 DepositedPieceCount = 0;
		for (const FPieceContributionCandidate& Candidate : PieceCandidates)
		{
			if (!Candidate.Piece)
			{
				continue;
			}

			const int32 DepositedAmount = Candidate.Piece->DepositConstructionResourcesFromSubsystem();
			if (DepositedAmount > 0)
			{
				DepositedTotal += DepositedAmount;
				++DepositedPieceCount;
			}
		}

		if (DepositedTotal > 0)
		{
			UE_LOG(
				LogBaseBuilding,
				Log,
				TEXT("YakinYapiInsaatKaynaklariAktarildi parca=%d miktar=%d"),
				DepositedPieceCount,
				DepositedTotal);
		}
		return DepositedTotal;
	}

	const int32 DepositedAmount = BestBuilding ? BestBuilding->DepositConstructionResourcesFromSubsystem() : 0;
	if (DepositedAmount > 0)
	{
		UE_LOG(LogBaseBuilding, Log, TEXT("YakinInsaatKaynakAktarildi actor=%s miktar=%d"), *GetNameSafe(BestBuilding), DepositedAmount);
	}
	return DepositedAmount;
}

void UBaseBuildingPlacementComponent::ResolveInputAssets()
{
	if (!GlobalInputMappingContext)
	{
		GlobalInputMappingContext = LoadObject<UInputMappingContext>(nullptr, GlobalInputContextPath);
	}
	if (!PlacementInputMappingContext)
	{
		PlacementInputMappingContext = LoadObject<UInputMappingContext>(nullptr, PlacementInputContextPath);
	}
	if (!InteractionInputMappingContext)
	{
		InteractionInputMappingContext = LoadObject<UInputMappingContext>(nullptr, InteractionInputContextPath);
	}
	if (!ToggleBuildModeAction)
	{
		ToggleBuildModeAction = LoadObject<UInputAction>(nullptr, ToggleActionPath);
	}
	if (!DemolishStructureAction)
	{
		DemolishStructureAction = LoadObject<UInputAction>(nullptr, DemolishActionPath);
	}
	if (!DemolishStructureAction)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("IA_BuildDemolish yuklenemedi. G ile yikma icin asset gerekli: %s"), DemolishActionPath);
	}
	if (!ProductionControlAction)
	{
		ProductionControlAction = LoadObject<UInputAction>(nullptr, ProductionControlActionPath);
	}
	if (!ProductionControlAction)
	{
		ProductionControlAction = NewObject<UInputAction>(this, TEXT("IA_BaseProductionPanel_Runtime"));
		ProductionControlAction->ValueType = EInputActionValueType::Boolean;
		ProductionControlAction->bConsumeInput = true;
		ProductionControlAction->ActionDescription = FText::FromString(TEXT("Uretim Paneli"));
	}
	if (GlobalInputMappingContext && ProductionControlAction)
	{
		GlobalInputMappingContext->UnmapAllKeysFromAction(ProductionControlAction);
		GlobalInputMappingContext->MapKey(ProductionControlAction, EKeys::M);
	}
	if (!ConfirmPlacementAction)
	{
		ConfirmPlacementAction = LoadObject<UInputAction>(nullptr, ConfirmActionPath);
	}
	if (!CancelPlacementAction)
	{
		CancelPlacementAction = LoadObject<UInputAction>(nullptr, CancelActionPath);
	}
	if (!RotatePlacementAction)
	{
		RotatePlacementAction = LoadObject<UInputAction>(nullptr, RotateActionPath);
	}
	if (!RotatePlacementAxisAction)
	{
		RotatePlacementAxisAction = LoadObject<UInputAction>(nullptr, RotateAxisActionPath);
	}
	if (!SelectPieceSlot1Action)
	{
		SelectPieceSlot1Action = LoadObject<UInputAction>(nullptr, SelectPieceSlot1ActionPath);
	}
	if (!SelectPieceSlot2Action)
	{
		SelectPieceSlot2Action = LoadObject<UInputAction>(nullptr, SelectPieceSlot2ActionPath);
	}
	if (!SelectPieceSlot3Action)
	{
		SelectPieceSlot3Action = LoadObject<UInputAction>(nullptr, SelectPieceSlot3ActionPath);
	}
	if (!ContributeResourcesAction)
	{
		ContributeResourcesAction = LoadObject<UInputAction>(nullptr, ContributeActionPath);
	}
}

void UBaseBuildingPlacementComponent::ResolvePreviewMaterial()
{
	if (!HologramOverlayMaterial)
	{
		HologramOverlayMaterial = LoadObject<UMaterialInterface>(nullptr, HologramMaterialPath);
	}
}

void UBaseBuildingPlacementComponent::ResolveCatalogAssets()
{
	if (!BuildingCatalogDefinition)
	{
		BuildingCatalogDefinition = LoadObject<UBuildingCatalogDefinition>(nullptr, CatalogDefinitionPath);
	}

	if (!CatalogWidgetClass)
	{
		CatalogWidgetClass = LoadClass<UBaseBuildingCatalogWidget>(nullptr, CatalogWidgetClassPath);
	}

	if (!CatalogWidgetClass)
	{
		CatalogWidgetClass = UBaseBuildingCatalogWidget::StaticClass();
	}

	if (!PlacementHintWidgetClass)
	{
		PlacementHintWidgetClass = LoadClass<UBaseBuildingPlacementHintWidget>(nullptr, PlacementHintWidgetClassPath);
	}

	if (!PlacementHintWidgetClass)
	{
		PlacementHintWidgetClass = UBaseBuildingPlacementHintWidget::StaticClass();
	}

	if (!DemolishHintWidgetClass)
	{
		DemolishHintWidgetClass = LoadClass<UBaseBuildingDemolishHintWidget>(nullptr, DemolishHintWidgetClassPath);
	}

	if (!DemolishHintWidgetClass)
	{
		DemolishHintWidgetClass = UBaseBuildingDemolishHintWidget::StaticClass();
	}
}

void UBaseBuildingPlacementComponent::AddGlobalInputContexts()
{
	if (bGlobalInputContextsApplied)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem();
	if (!InputSubsystem)
	{
		return;
	}

	FModifyContextOptions Options;
	Options.bForceImmediately = true;

	if (GlobalInputMappingContext)
	{
		InputSubsystem->AddMappingContext(GlobalInputMappingContext, GlobalInputPriority, Options);
	}

	if (InteractionInputMappingContext)
	{
		InputSubsystem->AddMappingContext(InteractionInputMappingContext, GlobalInputPriority + 1, Options);
	}

	bGlobalInputContextsApplied = GlobalInputMappingContext || InteractionInputMappingContext;
}

void UBaseBuildingPlacementComponent::RemoveGlobalInputContexts()
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem();
	if (!InputSubsystem)
	{
		bGlobalInputContextsApplied = false;
		return;
	}

	FModifyContextOptions Options;
	Options.bForceImmediately = true;

	if (GlobalInputMappingContext)
	{
		InputSubsystem->RemoveMappingContext(GlobalInputMappingContext, Options);
	}

	if (InteractionInputMappingContext)
	{
		InputSubsystem->RemoveMappingContext(InteractionInputMappingContext, Options);
	}

	bGlobalInputContextsApplied = false;
}

void UBaseBuildingPlacementComponent::AddPlacementInputContext()
{
	if (bPlacementInputContextApplied || !PlacementInputMappingContext)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem())
	{
		FModifyContextOptions Options;
		Options.bForceImmediately = true;
		InputSubsystem->AddMappingContext(PlacementInputMappingContext, PlacementInputPriority, Options);
		bPlacementInputContextApplied = true;
	}
}

void UBaseBuildingPlacementComponent::RemovePlacementInputContext()
{
	if (!bPlacementInputContextApplied)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem())
	{
		FModifyContextOptions Options;
		Options.bForceImmediately = true;
		InputSubsystem->RemoveMappingContext(PlacementInputMappingContext, Options);
	}

	bPlacementInputContextApplied = false;
}

UEnhancedInputLocalPlayerSubsystem* UBaseBuildingPlacementComponent::GetInputSubsystem() const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	return LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
}

APlayerController* UBaseBuildingPlacementComponent::GetOwningPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

UBuildingCatalogDefinition* UBaseBuildingPlacementComponent::ResolveBuildingCatalogDefinition()
{
	ResolveCatalogAssets();
	return BuildingCatalogDefinition;
}

UBuildingDefinition* UBaseBuildingPlacementComponent::ResolveDefaultBuildingDefinition()
{
	if (DefaultBuildingDefinition)
	{
		return DefaultBuildingDefinition;
	}

	if (UBuildingCatalogDefinition* CatalogDefinition = ResolveBuildingCatalogDefinition())
	{
		if (UBuildingDefinition* CatalogDefaultBuilding = CatalogDefinition->GetDefaultBuildingDefinition())
		{
			return CatalogDefaultBuilding;
		}
	}

	for (const TCHAR* CandidatePath : DefaultBuildingDefinitionCandidates)
	{
		if (UBuildingDefinition* Candidate = LoadObject<UBuildingDefinition>(nullptr, CandidatePath))
		{
			return Candidate;
		}
	}

	return nullptr;
}

UBuildingPieceDefinition* UBaseBuildingPlacementComponent::ResolveDefaultBuildingPieceDefinition()
{
	if (UBuildingCatalogDefinition* CatalogDefinition = ResolveBuildingCatalogDefinition())
	{
		if (UBuildingPieceDefinition* CatalogDefaultPiece = CatalogDefinition->GetDefaultBuildingPieceDefinition())
		{
			return CatalogDefaultPiece;
		}
	}

	for (const TCHAR* CandidatePath : DefaultPieceDefinitionCandidates)
	{
		if (UBuildingPieceDefinition* Candidate = LoadObject<UBuildingPieceDefinition>(nullptr, CandidatePath))
		{
			return Candidate;
		}
	}

	return nullptr;
}

UBuildingPieceDefinition* UBaseBuildingPlacementComponent::ResolveBuildingPieceSlotDefinition(const int32 SlotIndex)
{
	const EBaseBuildingPieceCategory TargetCategory =
		SlotIndex == 0
			? EBaseBuildingPieceCategory::Foundation
			: (SlotIndex == 1 ? EBaseBuildingPieceCategory::Wall : EBaseBuildingPieceCategory::Roof);

	if (UBuildingCatalogDefinition* CatalogDefinition = ResolveBuildingCatalogDefinition())
	{
		for (UBuildingPieceDefinition* PieceDefinition : CatalogDefinition->BuildingPieces)
		{
			if (PieceDefinition && PieceDefinition->Category == TargetCategory)
			{
				return PieceDefinition;
			}
		}

		if (CatalogDefinition->BuildingPieces.IsValidIndex(SlotIndex) && CatalogDefinition->BuildingPieces[SlotIndex])
		{
			return CatalogDefinition->BuildingPieces[SlotIndex];
		}
	}

	if (SlotIndex >= 0 && SlotIndex < UE_ARRAY_COUNT(DefaultPieceDefinitionCandidates))
	{
		return LoadObject<UBuildingPieceDefinition>(nullptr, DefaultPieceDefinitionCandidates[SlotIndex]);
	}

	return nullptr;
}

UStaticMesh* UBaseBuildingPlacementComponent::ResolvePreviewMesh(const UBuildingDefinition* BuildingDefinition) const
{
	if (!BuildingDefinition)
	{
		return nullptr;
	}

	if (BuildingDefinition->PreviewMesh.IsValid())
	{
		return BuildingDefinition->PreviewMesh.Get();
	}

	if (BuildingDefinition->PreviewMesh.ToSoftObjectPath().IsValid())
	{
		return BuildingDefinition->PreviewMesh.LoadSynchronous();
	}

	if (BuildingDefinition->BuildingActorClass)
	{
		const ABaseBuildingActor* DefaultActor = BuildingDefinition->BuildingActorClass->GetDefaultObject<ABaseBuildingActor>();
		const UStaticMeshComponent* MeshComponent = DefaultActor ? DefaultActor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
		return MeshComponent ? MeshComponent->GetStaticMesh() : nullptr;
	}

	return nullptr;
}

UStaticMesh* UBaseBuildingPlacementComponent::ResolvePreviewMesh(const UBuildingPieceDefinition* PieceDefinition) const
{
	if (!PieceDefinition)
	{
		return nullptr;
	}

	if (PieceDefinition->PreviewMesh.IsValid())
	{
		return PieceDefinition->PreviewMesh.Get();
	}

	if (PieceDefinition->PreviewMesh.ToSoftObjectPath().IsValid())
	{
		return PieceDefinition->PreviewMesh.LoadSynchronous();
	}

	if (PieceDefinition->PieceActorClass)
	{
		const ABaseBuildingPieceActor* DefaultActor = PieceDefinition->PieceActorClass->GetDefaultObject<ABaseBuildingPieceActor>();
		const UStaticMeshComponent* MeshComponent = DefaultActor ? DefaultActor->FindComponentByClass<UStaticMeshComponent>() : nullptr;
		return MeshComponent ? MeshComponent->GetStaticMesh() : nullptr;
	}

	return nullptr;
}

FVector UBaseBuildingPlacementComponent::GetActivePlacementScale() const
{
	return ActivePieceDefinition ? ActivePieceDefinition->PieceScale : FVector::OneVector;
}

bool UBaseBuildingPlacementComponent::SelectBuildingPieceSlot(const int32 SlotIndex)
{
	UBuildingPieceDefinition* PieceDefinition = ResolveBuildingPieceSlotDefinition(SlotIndex);
	if (!PieceDefinition)
	{
		UE_LOG(LogBaseBuilding, Warning, TEXT("YapiParcasiSlotSecilemedi slot=%d"), SlotIndex + 1);
		return false;
	}

	CatalogSelectedPieceDefinition = PieceDefinition;
	if (CatalogWidget)
	{
		CatalogWidget->SetSelectedPiece(CatalogSelectedPieceDefinition);
	}

	if (!bPlacementActive)
	{
		return true;
	}

	const float PreviousYawDegrees = CurrentYawDegrees;
	const bool bStarted = StartPiecePlacement(PieceDefinition);
	if (bStarted)
	{
		CurrentYawDegrees = PreviousYawDegrees;
		UpdatePlacementPreview();
	}

	return bStarted;
}

bool UBaseBuildingPlacementComponent::UpdatePlacementPreview()
{
	if (!bPlacementActive || !PreviewActor || (!ActiveBuildingDefinition && !ActivePieceDefinition))
	{
		return false;
	}

	FTransform PlacementTransform = FTransform::Identity;
	FHitResult GroundHit;
	const AActor* SnapTargetActor = nullptr;
	ClearPendingFoundationGridCell();
	ClearPendingStairsGridPlacement();
	const bool bHasTrace = ResolvePlacementTransform(PlacementTransform, GroundHit, SnapTargetActor);
	const UStaticMesh* PreviewMesh = ActivePieceDefinition
		? ResolvePreviewMesh(ActivePieceDefinition)
		: ResolvePreviewMesh(ActiveBuildingDefinition);
	const bool bActiveStairsPlacement =
		ActivePieceDefinition &&
		ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Stairs;
	const bool bIsValid =
		bHasTrace &&
		(bActiveStairsPlacement
			? bLastPlacementHasStairsGridPlacement
			: IsPlacementAreaClear(PlacementTransform, GroundHit, PreviewMesh, SnapTargetActor));

	if (bHasTrace)
	{
		PreviewActor->SetActorTransform(PlacementTransform);
		LastValidPlacementTransform = PlacementTransform;
	}

	bLastPlacementValid = bIsValid;
	if (!bIsValid)
	{
		ClearPendingFoundationGridCell();
		ClearPendingStairsGridPlacement();
	}
	DrawPlacementTraceDebug(GroundHit, bHasTrace, bIsValid);
	DrawStairsPlacementDebug(bIsValid);
	UpdatePreviewVisual(bHasTrace, bIsValid);
	return bIsValid;
}

bool UBaseBuildingPlacementComponent::ResolvePlacementTransform(
	FTransform& OutTransform,
	FHitResult& OutGroundHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;

	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	const APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	UWorld* World = GetWorld();
	if (!PlayerController || !Pawn || !CameraManager || !World)
	{
		return false;
	}

	const FVector TraceStart = CameraManager->GetCameraLocation();
	const FVector TraceEnd = TraceStart + CameraManager->GetCameraRotation().Vector() * PlacementTraceDistance;
	OutGroundHit.TraceStart = TraceStart;
	OutGroundHit.TraceEnd = TraceEnd;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingPlacementTrace), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	if (!World->LineTraceSingleByChannel(OutGroundHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) || !OutGroundHit.bBlockingHit)
	{
		return false;
	}

	if (FVector::Dist2D(Pawn->GetActorLocation(), OutGroundHit.ImpactPoint) > MaxPlacementDistanceFromPlayer)
	{
		return false;
	}

	if (ActivePieceDefinition)
	{
		return ResolvePiecePlacementTransform(OutTransform, OutGroundHit, OutSnapTargetActor);
	}

	if (OutGroundHit.ImpactNormal.Z < MinGroundNormalZ)
	{
		return false;
	}

	OutTransform = FTransform(FRotator(0.0f, CurrentYawDegrees, 0.0f), OutGroundHit.ImpactPoint, FVector::OneVector);
	return true;
}

bool UBaseBuildingPlacementComponent::ResolvePiecePlacementTransform(
	FTransform& OutTransform,
	FHitResult& OutGroundHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;

	if (!ActivePieceDefinition)
	{
		return false;
	}

	if (ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Foundation)
	{
		return ResolveFoundationGridPlacementTransform(OutTransform, OutGroundHit, OutSnapTargetActor);
	}

	if (ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Wall)
	{
		return ResolveWallEdgePlacementTransform(OutTransform, OutGroundHit, OutSnapTargetActor);
	}

	if (ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Stairs)
	{
		return ResolveStairsPlacementTransform(OutTransform, OutGroundHit, OutSnapTargetActor);
	}

	if (bUseSnapSockets && ResolveSocketPlacementTransform(OutTransform, OutGroundHit, OutSnapTargetActor))
	{
		return true;
	}

	const FVector PieceScale = GetActivePlacementScale();
	const EBaseBuildingPieceSnapRule SnapRule = ActivePieceDefinition->SnapRule;
	const UStaticMesh* ActivePieceMesh = ResolvePreviewMesh(ActivePieceDefinition);
	const float ActiveBottomOffsetZ = GetMeshBottomOffsetZ(ActivePieceMesh, PieceScale);
	if (SnapRule == EBaseBuildingPieceSnapRule::GroundGrid || SnapRule == EBaseBuildingPieceSnapRule::FreeGround)
	{
		if (OutGroundHit.ImpactNormal.Z < MinGroundNormalZ)
		{
			return false;
		}

		ABaseBuildingPieceActor* SupportPiece = Cast<ABaseBuildingPieceActor>(OutGroundHit.GetActor());
		FVector PlacementLocation = OutGroundHit.ImpactPoint;
		if (SnapRule == EBaseBuildingPieceSnapRule::GroundGrid)
		{
			const float GridSize = FMath::Max(25.0f, ActivePieceDefinition->GridSize);
			if (SupportPiece &&
				SupportPiece->GetPieceCategory() == EBaseBuildingPieceCategory::Foundation &&
				!SupportPiece->IsConstructionStateActive())
			{
				UStaticMeshComponent* SupportMeshComponent = SupportPiece->GetPieceMeshComponent();
				UStaticMesh* SupportMesh = SupportMeshComponent ? SupportMeshComponent->GetStaticMesh() : nullptr;
				if (!SupportMesh)
				{
					return false;
				}

				const FTransform SupportTransform = SupportPiece->GetActorTransform();
				const FBoxSphereBounds SupportBounds = SupportMesh->GetBounds();
				const FVector SupportScale = SupportTransform.GetScale3D().GetAbs();
				const FVector SupportExtent = SupportBounds.BoxExtent * SupportScale;
				const FVector LocalHit = SupportTransform.InverseTransformPositionNoScale(OutGroundHit.ImpactPoint);
				const bool bUseXNeighbor = FMath::Abs(LocalHit.X) >= FMath::Abs(LocalHit.Y);
				const float DominantDistance = bUseXNeighbor ? FMath::Abs(LocalHit.X) : FMath::Abs(LocalHit.Y);
				const float RequiredEdgeDistance = (bUseXNeighbor ? SupportExtent.X : SupportExtent.Y) * 0.35f;
				if (DominantDistance < RequiredEdgeDistance)
				{
					return false;
				}

				FVector LocalNeighborOffset = FVector::ZeroVector;
				if (bUseXNeighbor)
				{
					LocalNeighborOffset.X = FMath::Sign(LocalHit.X) * GridSize;
				}
				else
				{
					LocalNeighborOffset.Y = FMath::Sign(LocalHit.Y) * GridSize;
				}

				const float SupportBottomZ =
					SupportPiece->GetActorLocation().Z - GetMeshBottomOffsetZ(SupportMesh, SupportScale);
				PlacementLocation = SupportPiece->GetActorLocation() + SupportTransform.TransformVectorNoScale(LocalNeighborOffset);
				PlacementLocation.Z = SupportBottomZ + ActiveBottomOffsetZ;
				OutTransform = FTransform(SupportPiece->GetActorRotation(), PlacementLocation, PieceScale);
				return true;
			}

			PlacementLocation.X = FMath::GridSnap(PlacementLocation.X, GridSize);
			PlacementLocation.Y = FMath::GridSnap(PlacementLocation.Y, GridSize);
		}

		PlacementLocation.Z += ActiveBottomOffsetZ;
		OutTransform = FTransform(FRotator(0.0f, CurrentYawDegrees, 0.0f), PlacementLocation, PieceScale);
		return true;
	}

	ABaseBuildingPieceActor* SupportPiece = Cast<ABaseBuildingPieceActor>(OutGroundHit.GetActor());
	if (!SupportPiece || SupportPiece->IsConstructionStateActive())
	{
		return false;
	}

	UStaticMeshComponent* SupportMeshComponent = SupportPiece->GetPieceMeshComponent();
	if (!SupportMeshComponent || !SupportMeshComponent->GetStaticMesh())
	{
		return false;
	}

	const FTransform SupportTransform = SupportPiece->GetActorTransform();
	const FBoxSphereBounds SupportMeshBounds = SupportMeshComponent->GetStaticMesh()->GetBounds();
	const FVector SupportScale = SupportTransform.GetScale3D().GetAbs();
	const FVector SupportBoxExtent = SupportMeshBounds.BoxExtent * SupportScale;
	const float SupportTopZ = SupportPiece->GetActorLocation().Z + GetMeshTopOffsetZ(SupportMeshComponent->GetStaticMesh(), SupportScale);

	if (SnapRule == EBaseBuildingPieceSnapRule::PieceTop)
	{
		OutTransform = FTransform(
			FRotator(0.0f, CurrentYawDegrees, 0.0f),
			FVector(SupportPiece->GetActorLocation().X, SupportPiece->GetActorLocation().Y, SupportTopZ + ActiveBottomOffsetZ),
			PieceScale);
		return true;
	}

	if (SnapRule != EBaseBuildingPieceSnapRule::FoundationEdge)
	{
		return false;
	}

	const FVector LocalHit = SupportTransform.InverseTransformPositionNoScale(OutGroundHit.ImpactPoint);
	const bool bSnapToXEdge = FMath::Abs(LocalHit.X) > FMath::Abs(LocalHit.Y);
	FVector LocalEdgeLocation = FVector::ZeroVector;
	float PlacementYaw = SupportPiece->GetActorRotation().Yaw;
	const float ActiveHalfThickness = ActivePieceMesh ? ActivePieceMesh->GetBounds().BoxExtent.Y * FMath::Abs(PieceScale.Y) : 0.0f;

	if (bSnapToXEdge)
	{
		LocalEdgeLocation.X = FMath::Sign(LocalHit.X) * (SupportBoxExtent.X + ActiveHalfThickness);
		PlacementYaw += 90.0f;
	}
	else
	{
		LocalEdgeLocation.Y = FMath::Sign(LocalHit.Y) * (SupportBoxExtent.Y + ActiveHalfThickness);
	}

	const FVector WorldEdgeLocation = SupportTransform.TransformPositionNoScale(LocalEdgeLocation);
	OutTransform = FTransform(
		FRotator(0.0f, FRotator::ClampAxis(PlacementYaw), 0.0f),
		FVector(WorldEdgeLocation.X, WorldEdgeLocation.Y, SupportTopZ + ActiveBottomOffsetZ),
		PieceScale);
	return true;
}

bool UBaseBuildingPlacementComponent::ResolveFoundationGridPlacementTransform(
	FTransform& OutTransform,
	const FHitResult& PlacementHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;
	ClearPendingFoundationGridCell();

	if (!ActivePieceDefinition || ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Foundation)
	{
		return false;
	}

	const FVector PieceScale = GetActivePlacementScale();
	const UStaticMesh* ActivePieceMesh = ResolvePreviewMesh(ActivePieceDefinition);
	const float ActiveBottomOffsetZ = GetMeshBottomOffsetZ(ActivePieceMesh, PieceScale);
	const float GridSize = FMath::Max(25.0f, ActivePieceDefinition->GridSize);

	UWorld* World = GetWorld();
	if (World)
	{
		TSet<const ABaseBuildingPieceActor*> FoundationPieces;
		TSet<const ABaseBuildingPieceActor*> StairPieces;
		if (const ABaseBuildingPieceActor* HitPiece = Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor()))
		{
			FoundationPieces.Add(HitPiece);
			if (HitPiece->GetPieceCategory() == EBaseBuildingPieceCategory::Stairs)
			{
				StairPieces.Add(HitPiece);
			}
		}

		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingFoundationGridMagnetSearch), false, GetOwner());
		if (PreviewActor)
		{
			QueryParams.AddIgnoredActor(PreviewActor);
		}

		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
		World->OverlapMultiByObjectType(
			Overlaps,
			PlacementHit.ImpactPoint,
			FQuat::Identity,
			ObjectParams,
			FCollisionShape::MakeSphere(FMath::Max(SnapSocketSearchRadius, GridSize * 1.35f)),
			QueryParams);

		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor()))
			{
				FoundationPieces.Add(PieceActor);
				if (PieceActor->GetPieceCategory() == EBaseBuildingPieceCategory::Stairs)
				{
					StairPieces.Add(PieceActor);
				}
			}
		}

		FBaseBuildingFoundationGridCandidate BestGridCandidate;
		bool bPreferStairExitCandidate = false;
		for (const ABaseBuildingPieceActor* StairPiece : StairPieces)
		{
			if (!StairPiece ||
				StairPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
				StairPiece->GetPieceState() == EBaseBuildingState::Unregistered ||
				!StairPiece->HasStairExitGridAnchor())
			{
				continue;
			}

			const FVector CandidateLocation = GetFoundationGridCellWorldLocation(
				StairPiece->GetStairExitGridOriginLocation(),
				StairPiece->GetStairExitGridX(),
				StairPiece->GetStairExitGridY(),
				StairPiece->GetStairExitGridYawDegrees(),
				StairPiece->GetStairExitGridSize(),
				StairPiece->GetStairExitGridLevel(),
				StairPiece->GetStairExitGridLevelHeight());
			if (IsFoundationGridCellOccupied(
				StairPiece->GetStairExitGridOriginLocation(),
				StairPiece->GetStairExitGridX(),
				StairPiece->GetStairExitGridY(),
				StairPiece->GetStairExitGridYawDegrees(),
				StairPiece->GetStairExitGridSize(),
				CandidateLocation,
				StairPiece->GetStairExitGridLevel()))
			{
				continue;
			}

			float CandidateScore = FVector::DistSquared2D(CandidateLocation, PlacementHit.ImpactPoint);
			const float VerticalDelta = FMath::Abs(CandidateLocation.Z - PlacementHit.ImpactPoint.Z);
			const bool bDirectStairHit = PlacementHit.GetActor() == StairPiece;
			const bool bNearStairExitCandidate =
				CandidateScore <= FMath::Square(FMath::Max(220.0f, StairPiece->GetStairExitGridSize() * 0.9f)) &&
				VerticalDelta <= FMath::Max(120.0f, StairPiece->GetStairExitGridLevelHeight() * 0.75f);
			if (bDirectStairHit || bNearStairExitCandidate)
			{
				CandidateScore *= 0.25f;
			}

			if (CandidateScore >= BestGridCandidate.Score)
			{
				continue;
			}

			BestGridCandidate.PlacementTransform = FTransform(
				FRotator(0.0f, StairPiece->GetStairExitGridYawDegrees(), 0.0f),
				CandidateLocation,
				PieceScale);
			BestGridCandidate.GridOriginLocation = StairPiece->GetStairExitGridOriginLocation();
			BestGridCandidate.GridX = StairPiece->GetStairExitGridX();
			BestGridCandidate.GridY = StairPiece->GetStairExitGridY();
			BestGridCandidate.GridLevel = StairPiece->GetStairExitGridLevel();
			BestGridCandidate.GridYawDegrees = StairPiece->GetStairExitGridYawDegrees();
			BestGridCandidate.GridSize = StairPiece->GetStairExitGridSize();
			BestGridCandidate.GridLevelHeight = StairPiece->GetStairExitGridLevelHeight();
			BestGridCandidate.SupportPiece = StairPiece;
			BestGridCandidate.Score = CandidateScore;
			bPreferStairExitCandidate = bDirectStairHit || bNearStairExitCandidate;
		}

		if (bPreferStairExitCandidate && BestGridCandidate.Score != TNumericLimits<float>::Max())
		{
			OutTransform = BestGridCandidate.PlacementTransform;
			OutSnapTargetActor = BestGridCandidate.SupportPiece.Get();
			SetPendingFoundationGridCell(
				BestGridCandidate.GridOriginLocation,
				BestGridCandidate.GridX,
				BestGridCandidate.GridY,
				BestGridCandidate.GridYawDegrees,
				BestGridCandidate.GridSize,
				BestGridCandidate.GridLevel,
				BestGridCandidate.GridLevelHeight);
			return true;
		}

		for (const ABaseBuildingPieceActor* FoundationPiece : FoundationPieces)
		{
			if (!FoundationPiece ||
				FoundationPiece->GetPieceCategory() != EBaseBuildingPieceCategory::Foundation ||
				FoundationPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
				FoundationPiece->GetPieceState() == EBaseBuildingState::Unregistered)
			{
				continue;
			}

			const UBuildingPieceDefinition* FoundationDefinition = FoundationPiece->GetPieceDefinition();
			const float FoundationGridSize = FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridSize()
				: (FoundationDefinition ? FoundationDefinition->GridSize : GridSize);
			const float EffectiveGridSize = FMath::Max(25.0f, FoundationGridSize);
			const float GridYawDegrees = FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridYawDegrees()
				: FoundationPiece->GetActorRotation().Yaw;
			const FVector GridOriginLocation = FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridOriginLocation()
				: FoundationPiece->GetActorLocation();
			const int32 FoundationGridLevel = FoundationPiece->HasGridCell() ? FoundationPiece->GetGridLevel() : 0;
			const float FoundationLevelHeight = FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridLevelHeight()
				: (FoundationDefinition ? FoundationDefinition->LevelHeight : ActivePieceDefinition->LevelHeight);

			const FQuat GridRotation = FRotator(0.0f, GridYawDegrees, 0.0f).Quaternion();
			const FVector LocalHitFromOrigin = GridRotation.Inverse().RotateVector(PlacementHit.ImpactPoint - GridOriginLocation);
			const int32 DesiredGridX = FMath::RoundToInt(LocalHitFromOrigin.X / EffectiveGridSize);
			const int32 DesiredGridY = FMath::RoundToInt(LocalHitFromOrigin.Y / EffectiveGridSize);
			const float MaxCandidateDistance = EffectiveGridSize * 1.25f;

			for (int32 CandidateX = DesiredGridX - 1; CandidateX <= DesiredGridX + 1; ++CandidateX)
			{
				for (int32 CandidateY = DesiredGridY - 1; CandidateY <= DesiredGridY + 1; ++CandidateY)
				{
					const FVector CandidateLocation = GetFoundationGridCellWorldLocation(
						GridOriginLocation,
						CandidateX,
						CandidateY,
						GridYawDegrees,
						EffectiveGridSize,
						FoundationGridLevel,
						FoundationLevelHeight);
					const float CursorDistanceSq = FVector::DistSquared2D(CandidateLocation, PlacementHit.ImpactPoint);
					if (CursorDistanceSq > FMath::Square(MaxCandidateDistance))
					{
						continue;
					}

					if (IsFoundationGridCellOccupied(
						GridOriginLocation,
						CandidateX,
						CandidateY,
						GridYawDegrees,
						EffectiveGridSize,
						CandidateLocation,
						FoundationGridLevel))
					{
						continue;
					}

					bool bHasAttachedNeighbor = false;
					static const FIntPoint NeighborOffsets[] =
					{
						FIntPoint(1, 0),
						FIntPoint(-1, 0),
						FIntPoint(0, 1),
						FIntPoint(0, -1)
					};
					for (const FIntPoint& NeighborOffset : NeighborOffsets)
					{
						const int32 NeighborX = CandidateX + NeighborOffset.X;
						const int32 NeighborY = CandidateY + NeighborOffset.Y;
						const FVector NeighborLocation = GetFoundationGridCellWorldLocation(
							GridOriginLocation,
							NeighborX,
							NeighborY,
							GridYawDegrees,
							EffectiveGridSize,
							FoundationGridLevel,
							FoundationLevelHeight);
						if (IsFoundationGridCellOccupied(
							GridOriginLocation,
							NeighborX,
							NeighborY,
							GridYawDegrees,
							EffectiveGridSize,
							NeighborLocation,
							FoundationGridLevel))
						{
							bHasAttachedNeighbor = true;
							break;
						}
					}

					if (!bHasAttachedNeighbor)
					{
						continue;
					}

					float CandidateScore = CursorDistanceSq;
					if (PlacementHit.GetActor() == FoundationPiece)
					{
						CandidateScore *= 0.85f;
					}

					if (CandidateScore >= BestGridCandidate.Score)
					{
						continue;
					}

					BestGridCandidate.PlacementTransform = FTransform(
						FRotator(0.0f, GridYawDegrees, 0.0f),
						CandidateLocation,
						PieceScale);
					BestGridCandidate.GridOriginLocation = GridOriginLocation;
					BestGridCandidate.GridX = CandidateX;
					BestGridCandidate.GridY = CandidateY;
					BestGridCandidate.GridLevel = FoundationGridLevel;
					BestGridCandidate.GridYawDegrees = GridYawDegrees;
					BestGridCandidate.GridSize = EffectiveGridSize;
					BestGridCandidate.GridLevelHeight = FoundationLevelHeight;
					BestGridCandidate.SupportPiece = FoundationPiece;
					BestGridCandidate.Score = CandidateScore;
				}
			}
		}

		if (BestGridCandidate.Score != TNumericLimits<float>::Max())
		{
			OutTransform = BestGridCandidate.PlacementTransform;
			OutSnapTargetActor = BestGridCandidate.SupportPiece.Get();
			SetPendingFoundationGridCell(
				BestGridCandidate.GridOriginLocation,
				BestGridCandidate.GridX,
				BestGridCandidate.GridY,
				BestGridCandidate.GridYawDegrees,
				BestGridCandidate.GridSize,
				BestGridCandidate.GridLevel,
				BestGridCandidate.GridLevelHeight);
			return true;
		}

		if (Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor()))
		{
			return false;
		}
	}

	if (PlacementHit.ImpactNormal.Z < MinGroundNormalZ)
	{
		return false;
	}

	FVector PlacementLocation = PlacementHit.ImpactPoint;
	if (ActivePieceDefinition->SnapRule == EBaseBuildingPieceSnapRule::GroundGrid)
	{
		PlacementLocation.X = FMath::GridSnap(PlacementLocation.X, GridSize);
		PlacementLocation.Y = FMath::GridSnap(PlacementLocation.Y, GridSize);
	}

	PlacementLocation.Z += ActiveBottomOffsetZ;
	OutTransform = FTransform(FRotator(0.0f, CurrentYawDegrees, 0.0f), PlacementLocation, PieceScale);
	SetPendingFoundationGridCell(PlacementLocation, 0, 0, CurrentYawDegrees, GridSize, 0, ActivePieceDefinition->LevelHeight);
	return true;
}

bool UBaseBuildingPlacementComponent::ResolveWallEdgePlacementTransform(
	FTransform& OutTransform,
	const FHitResult& PlacementHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;

	if (!ActivePieceDefinition || ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Wall)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const UStaticMesh* ActivePieceMesh = ResolvePreviewMesh(ActivePieceDefinition);
	if (!World || !ActivePieceMesh)
	{
		return false;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingWallEdgeSearch), false, GetOwner());
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		PlacementHit.ImpactPoint,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SnapSocketSearchRadius),
		QueryParams);

	TSet<const ABaseBuildingPieceActor*> FoundationPieces;
	if (const ABaseBuildingPieceActor* HitPiece = Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor()))
	{
		FoundationPieces.Add(HitPiece);
	}

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor()))
		{
			FoundationPieces.Add(PieceActor);
		}
	}

	const FVector PieceScale = GetActivePlacementScale();
	const FVector WallBaseAnchorOffset = GetScaledWallBaseAnchorOffset(ActivePieceMesh, PieceScale);
	FBaseBuildingWallEdgeCandidate BestCandidate;

	for (const ABaseBuildingPieceActor* FoundationPiece : FoundationPieces)
	{
		if (!FoundationPiece ||
			FoundationPiece->GetPieceCategory() != EBaseBuildingPieceCategory::Foundation ||
			FoundationPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
			FoundationPiece->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			continue;
		}

		const UBuildingPieceDefinition* FoundationDefinition = FoundationPiece->GetPieceDefinition();
		UStaticMeshComponent* FoundationMeshComponent = FoundationPiece->GetPieceMeshComponent();
		UStaticMesh* FoundationMesh = FoundationMeshComponent ? FoundationMeshComponent->GetStaticMesh() : nullptr;
		if (!FoundationMesh)
		{
			continue;
		}

		const FVector FoundationScale = FoundationPiece->GetActorTransform().GetScale3D().GetAbs();
		const float FoundationTopZ = FoundationPiece->GetActorLocation().Z + GetMeshTopOffsetZ(FoundationMesh, FoundationScale);
		const float GridSize = FMath::Max(
			25.0f,
			FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridSize()
				: (FoundationDefinition ? FoundationDefinition->GridSize : ActivePieceDefinition->GridSize));
		const float HalfGridSize = GridSize * 0.5f;
		const float FoundationGridYawDegrees = FoundationPiece->HasGridCell()
			? FoundationPiece->GetGridYawDegrees()
			: FoundationPiece->GetActorRotation().Yaw;
		const FVector FoundationGridOriginLocation = FoundationPiece->HasGridCell()
			? FoundationPiece->GetGridOriginLocation()
			: FoundationPiece->GetActorLocation();
		const int32 FoundationGridX = FoundationPiece->HasGridCell() ? FoundationPiece->GetGridX() : 0;
		const int32 FoundationGridY = FoundationPiece->HasGridCell() ? FoundationPiece->GetGridY() : 0;
		const FQuat FoundationGridRotation = FRotator(0.0f, FoundationGridYawDegrees, 0.0f).Quaternion();
		const FVector FoundationCellCenter = GetFoundationGridCellWorldLocation(
			FoundationGridOriginLocation,
			FoundationGridX,
			FoundationGridY,
			FoundationGridYawDegrees,
			GridSize);
		const FVector LocalHit = FoundationGridRotation.Inverse().RotateVector(PlacementHit.ImpactPoint - FoundationCellCenter);
		const bool bHitFoundationActor = PlacementHit.GetActor() == FoundationPiece;

		for (int32 EdgeIndex = 0; EdgeIndex < 4; ++EdgeIndex)
		{
			const bool bXAxisEdge = EdgeIndex < 2;
			const float EdgeSign = (EdgeIndex == 0 || EdgeIndex == 2) ? 1.0f : -1.0f;
			const FVector LocalEdgeCenter = bXAxisEdge
				? FVector(EdgeSign * HalfGridSize, 0.0f, 0.0f)
				: FVector(0.0f, EdgeSign * HalfGridSize, 0.0f);
			FVector EdgeAnchorWorldLocation = FoundationCellCenter + FoundationGridRotation.RotateVector(LocalEdgeCenter);
			EdgeAnchorWorldLocation.Z = FoundationTopZ;

			float CandidateScore = CalculateFiniteEdgeDistance(LocalHit, bXAxisEdge, EdgeSign, HalfGridSize);
			if (bHitFoundationActor)
			{
				CandidateScore *= 0.75f;
			}

			const float MaxEdgeDistance = FMath::Min(
				SnapSocketSearchRadius,
				FMath::Max(120.0f, GridSize * FMath::Max(0.1f, WallEdgeMagnetDistanceScale)));
			if (CandidateScore > MaxEdgeDistance)
			{
				continue;
			}

			const FRotator FoundationGridRotationYaw(0.0f, FoundationGridYawDegrees, 0.0f);
			const FRotator WallRotation(0.0f, GetWallYawForFoundationEdge(FoundationGridRotationYaw, bXAxisEdge, EdgeSign), 0.0f);
			const FVector WallLocation = EdgeAnchorWorldLocation - WallRotation.Quaternion().RotateVector(WallBaseAnchorOffset);
			FTransform CandidateTransform(WallRotation, WallLocation, PieceScale);

			if (IsWallEdgeOccupied(CandidateTransform, EdgeAnchorWorldLocation))
			{
				continue;
			}

			if (!IsPlacementAreaClear(CandidateTransform, PlacementHit, ActivePieceMesh, FoundationPiece))
			{
				continue;
			}

			if (CandidateScore < BestCandidate.Score)
			{
				BestCandidate.PlacementTransform = CandidateTransform;
				BestCandidate.EdgeAnchorWorldLocation = EdgeAnchorWorldLocation;
				BestCandidate.FoundationPiece = FoundationPiece;
				BestCandidate.Score = CandidateScore;
			}
		}
	}

	const ABaseBuildingPieceActor* BestFoundationPiece = BestCandidate.FoundationPiece.Get();
	if (!BestFoundationPiece)
	{
		return false;
	}

	OutTransform = BestCandidate.PlacementTransform;
	OutSnapTargetActor = BestFoundationPiece;
	return true;
}

bool UBaseBuildingPlacementComponent::ResolveStairsPlacementTransform(
	FTransform& OutTransform,
	const FHitResult& PlacementHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;
	ClearPendingStairsGridPlacement();

	if (!ActivePieceDefinition || ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Stairs)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const UStaticMesh* ActivePieceMesh = ResolvePreviewMesh(ActivePieceDefinition);
	if (!World || !ActivePieceMesh)
	{
		return false;
	}

	const FVector PieceScale = GetActivePlacementScale();
	const float ActiveBottomOffsetZ = GetMeshBottomOffsetZ(ActivePieceMesh, PieceScale);

	TSet<const ABaseBuildingPieceActor*> CandidatePieces;
	if (const ABaseBuildingPieceActor* HitPiece = Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor()))
	{
		CandidatePieces.Add(HitPiece);
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingStairsGridSearch), false, GetOwner());
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		PlacementHit.ImpactPoint,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(FMath::Max(SnapSocketSearchRadius, ActivePieceDefinition->GridSize * 1.35f)),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor()))
		{
			CandidatePieces.Add(PieceActor);
		}
	}

	int32 CandidatePieceCount = CandidatePieces.Num();
	int32 FoundationCandidateCount = 0;
	int32 RejectedNotFoundation = 0;
	int32 RejectedMissingFoundationMesh = 0;
	int32 RejectedMissingLowerSupport = 0;
	int32 RejectedUpperExitOccupied = 0;
	int32 RejectedStairsOccupied = 0;
	int32 RejectedCursorDistance = 0;
	int32 RejectedAccessWall = 0;
	int32 RejectedFootprintWall = 0;
	int32 RejectedAreaBlocked = 0;
	int32 EvaluatedGridCandidates = 0;
	int32 ValidGridCandidates = 0;
	const ABaseBuildingPieceActor* HitPieceForDebug = Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor());

	FBaseBuildingStairsCandidate BestCandidate;
	for (const ABaseBuildingPieceActor* FoundationPiece : CandidatePieces)
	{
		if (!FoundationPiece ||
			FoundationPiece->GetPieceCategory() != EBaseBuildingPieceCategory::Foundation ||
			FoundationPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
			FoundationPiece->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			++RejectedNotFoundation;
			continue;
		}

		++FoundationCandidateCount;
		const UBuildingPieceDefinition* FoundationDefinition = FoundationPiece->GetPieceDefinition();
		UStaticMeshComponent* FoundationMeshComponent = FoundationPiece->GetPieceMeshComponent();
		UStaticMesh* FoundationMesh = FoundationMeshComponent ? FoundationMeshComponent->GetStaticMesh() : nullptr;
		if (!FoundationMesh)
		{
			++RejectedMissingFoundationMesh;
			continue;
		}

		const float GridSize = FMath::Max(
			25.0f,
			FoundationPiece->HasGridCell()
				? FoundationPiece->GetGridSize()
				: (FoundationDefinition ? FoundationDefinition->GridSize : ActivePieceDefinition->GridSize));
		const float GridYawDegrees = FoundationPiece->HasGridCell()
			? FoundationPiece->GetGridYawDegrees()
			: FoundationPiece->GetActorRotation().Yaw;
		const FVector GridOriginLocation = FoundationPiece->HasGridCell()
			? FoundationPiece->GetGridOriginLocation()
			: FoundationPiece->GetActorLocation();
		const int32 GridLevel = FoundationPiece->HasGridCell() ? FoundationPiece->GetGridLevel() : 0;
		const float GridLevelHeight = FoundationPiece->HasGridCell()
			? FoundationPiece->GetGridLevelHeight()
			: (FoundationDefinition ? FoundationDefinition->LevelHeight : ActivePieceDefinition->LevelHeight);
		const FBaseBuildingStairLayout StairLayout = BuildStairLayout(
			ActivePieceDefinition,
			ActivePieceMesh,
			PieceScale,
			GridSize,
			GridLevelHeight);
		const FQuat GridRotation = FRotator(0.0f, GridYawDegrees, 0.0f).Quaternion();
		const FVector LocalHitFromOrigin = GridRotation.Inverse().RotateVector(PlacementHit.ImpactPoint - GridOriginLocation);
		const int32 DesiredGridX = FMath::RoundToInt(LocalHitFromOrigin.X / GridSize);
		const int32 DesiredGridY = FMath::RoundToInt(LocalHitFromOrigin.Y / GridSize);
		float StairYawDegrees = 0.0f;
		const FIntPoint StairForward = GetNearestGridDirectionFromYaw(CurrentYawDegrees, GridYawDegrees, StairYawDegrees);
		const FIntPoint StairRight = GetGridRightDirection(StairForward);
		const FVector FoundationScale = FoundationPiece->GetActorTransform().GetScale3D().GetAbs();
		const float FoundationTopOffsetZ = GetMeshTopOffsetZ(FoundationMesh, FoundationScale);
		const float MaxCandidateDistance = GridSize * 1.25f;
		const int32 HalfRightFootprint = StairLayout.FootprintWidthCells / 2;

		for (int32 BaseX = DesiredGridX - 1; BaseX <= DesiredGridX + 1; ++BaseX)
		{
			for (int32 BaseY = DesiredGridY - 1; BaseY <= DesiredGridY + 1; ++BaseY)
			{
				++EvaluatedGridCandidates;
				bool bLowerSupportComplete = true;
				for (int32 CellIndex = 0; CellIndex < StairLayout.FootprintLengthCells; ++CellIndex)
				{
					for (int32 WidthIndex = 0; WidthIndex < StairLayout.FootprintWidthCells; ++WidthIndex)
					{
						const int32 RightOffset = WidthIndex - HalfRightFootprint;
						const int32 SupportX =
							BaseX +
							StairForward.X * CellIndex +
							StairRight.X * RightOffset;
						const int32 SupportY =
							BaseY +
							StairForward.Y * CellIndex +
							StairRight.Y * RightOffset;
						const FVector SupportLocation = GetFoundationGridCellWorldLocation(
							GridOriginLocation,
							SupportX,
							SupportY,
							GridYawDegrees,
							GridSize,
							GridLevel,
							GridLevelHeight);
						if (!IsFoundationGridCellOccupied(
							GridOriginLocation,
							SupportX,
							SupportY,
							GridYawDegrees,
							GridSize,
							SupportLocation,
							GridLevel))
						{
							bLowerSupportComplete = false;
							break;
						}
					}

					if (!bLowerSupportComplete)
					{
						break;
					}
				}

				if (!bLowerSupportComplete)
				{
					++RejectedMissingLowerSupport;
					continue;
				}

				const int32 ExitX =
					BaseX +
					StairForward.X * StairLayout.ExitForwardCells +
					StairRight.X * StairLayout.ExitRightCells;
				const int32 ExitY =
					BaseY +
					StairForward.Y * StairLayout.ExitForwardCells +
					StairRight.Y * StairLayout.ExitRightCells;
				const int32 ExitLevel = GridLevel + StairLayout.RiseLevels;
				const FVector ExitLocation = GetFoundationGridCellWorldLocation(
					GridOriginLocation,
					ExitX,
					ExitY,
					GridYawDegrees,
					GridSize,
					ExitLevel,
					GridLevelHeight);
				if (IsFoundationGridCellOccupied(
					GridOriginLocation,
					ExitX,
					ExitY,
					GridYawDegrees,
					GridSize,
					ExitLocation,
					ExitLevel))
				{
					++RejectedUpperExitOccupied;
					continue;
				}

				const FVector BaseLocation = GetFoundationGridCellWorldLocation(
					GridOriginLocation,
					BaseX,
					BaseY,
					GridYawDegrees,
					GridSize,
					GridLevel,
					GridLevelHeight);
				if (IsStairsGridCellOccupied(
					GridOriginLocation,
					BaseX,
					BaseY,
					GridLevel,
					GridYawDegrees,
					GridSize,
					BaseLocation))
				{
					++RejectedStairsOccupied;
					continue;
				}

				const float CursorDistanceSq = FVector::DistSquared2D(BaseLocation, PlacementHit.ImpactPoint);
				if (CursorDistanceSq > FMath::Square(MaxCandidateDistance))
				{
					++RejectedCursorDistance;
					continue;
				}

				FVector PlacementLocation = BaseLocation;
				const FRotator StairRotation(0.0f, StairYawDegrees, 0.0f);
				if (StairLayout.bHasBaseSocket)
				{
					FVector BaseAnchorLocation = BaseLocation;
					BaseAnchorLocation.Z += FoundationTopOffsetZ;
					PlacementLocation = BaseAnchorLocation - StairRotation.Quaternion().RotateVector(StairLayout.ScaledBaseSocketLocation);
				}
				else
				{
					PlacementLocation.Z += FoundationTopOffsetZ + ActiveBottomOffsetZ;
				}

				const FVector StairForwardWorld = GridRotation.RotateVector(FVector(StairForward.X, StairForward.Y, 0.0f));
				FVector LowerEntryAnchorLocation = BaseLocation - StairForwardWorld * (GridSize * 0.5f);
				LowerEntryAnchorLocation.Z += FoundationTopOffsetZ;
				FVector UpperExitAnchorLocation = ExitLocation - StairForwardWorld * (GridSize * 0.5f);
				UpperExitAnchorLocation.Z += FoundationTopOffsetZ;
				const float BlockingWallYawDegrees = FRotator::ClampAxis(StairYawDegrees + 90.0f);
				if (IsStairsAccessBlockedByWall(LowerEntryAnchorLocation, UpperExitAnchorLocation, BlockingWallYawDegrees, GridSize))
				{
					++RejectedAccessWall;
					continue;
				}

				if (IsStairsFootprintBlockedByWall(
					GridOriginLocation,
					BaseX,
					BaseY,
					GridLevel,
					ExitX,
					ExitY,
					ExitLevel,
					StairForward.X,
					StairForward.Y,
					StairLayout.FootprintLengthCells,
					StairLayout.FootprintWidthCells,
					GridYawDegrees,
					GridSize,
					GridLevelHeight,
					FoundationTopOffsetZ))
				{
					++RejectedFootprintWall;
					continue;
				}

				FTransform CandidateTransform(StairRotation, PlacementLocation, PieceScale);
				if (!IsStairsPlacementAreaClear(CandidateTransform, PlacementHit, ActivePieceMesh, FoundationPiece))
				{
					++RejectedAreaBlocked;
					continue;
				}

				++ValidGridCandidates;
				float CandidateScore = CursorDistanceSq;
				if (PlacementHit.GetActor() == FoundationPiece)
				{
					CandidateScore *= 0.85f;
				}

				if (CandidateScore >= BestCandidate.Score)
				{
					continue;
				}

				BestCandidate.PlacementTransform = CandidateTransform;
				BestCandidate.SupportPiece = FoundationPiece;
				BestCandidate.GridOriginLocation = GridOriginLocation;
				BestCandidate.BaseGridX = BaseX;
				BestCandidate.BaseGridY = BaseY;
				BestCandidate.BaseGridLevel = GridLevel;
				BestCandidate.ExitGridX = ExitX;
				BestCandidate.ExitGridY = ExitY;
				BestCandidate.ExitGridLevel = ExitLevel;
				BestCandidate.ForwardX = StairForward.X;
				BestCandidate.ForwardY = StairForward.Y;
				BestCandidate.FootprintLengthCells = StairLayout.FootprintLengthCells;
				BestCandidate.FootprintWidthCells = StairLayout.FootprintWidthCells;
				BestCandidate.GridYawDegrees = GridYawDegrees;
				BestCandidate.GridSize = GridSize;
				BestCandidate.GridLevelHeight = GridLevelHeight;
				BestCandidate.Score = CandidateScore;
			}
		}
	}

	const ABaseBuildingPieceActor* BestSupportPiece = BestCandidate.SupportPiece.Get();
	if (!BestSupportPiece)
	{
		LogStairsPlacementDebugMessage(FString::Printf(
			TEXT("MerdivenYerlestirmeReddedildi hit=%s hitClass=%s hitParca=%s adayParca=%d adayZemin=%d gridAday=%d gecerli=%d sebepSayaclari notFoundation=%d meshYok=%d altDestekYok=%d ustCikisDolu=%d merdivenDolu=%d uzak=%d girisCikisDuvar=%d kenarDuvar=%d alanBloklu=%d trace=(%.0f,%.0f,%.0f)"),
			*GetNameSafe(PlacementHit.GetActor()),
			*GetNameSafe(PlacementHit.GetActor() ? PlacementHit.GetActor()->GetClass() : nullptr),
			GetPieceCategoryDebugName(HitPieceForDebug),
			CandidatePieceCount,
			FoundationCandidateCount,
			EvaluatedGridCandidates,
			ValidGridCandidates,
			RejectedNotFoundation,
			RejectedMissingFoundationMesh,
			RejectedMissingLowerSupport,
			RejectedUpperExitOccupied,
			RejectedStairsOccupied,
			RejectedCursorDistance,
			RejectedAccessWall,
			RejectedFootprintWall,
			RejectedAreaBlocked,
			PlacementHit.ImpactPoint.X,
			PlacementHit.ImpactPoint.Y,
			PlacementHit.ImpactPoint.Z));
		return false;
	}

	LogStairsPlacementDebugMessage(FString::Printf(
		TEXT("MerdivenYerlestirmeUygun hit=%s hitParca=%s zemin=%s base=(%d,%d,%d) exit=(%d,%d,%d) forward=(%d,%d) footprint=%dx%d yaw=%.1f grid=%.1f validAday=%d trace=(%.0f,%.0f,%.0f)"),
		*GetNameSafe(PlacementHit.GetActor()),
		GetPieceCategoryDebugName(HitPieceForDebug),
		*GetNameSafe(BestSupportPiece),
		BestCandidate.BaseGridX,
		BestCandidate.BaseGridY,
		BestCandidate.BaseGridLevel,
		BestCandidate.ExitGridX,
		BestCandidate.ExitGridY,
		BestCandidate.ExitGridLevel,
		BestCandidate.ForwardX,
		BestCandidate.ForwardY,
		BestCandidate.FootprintLengthCells,
		BestCandidate.FootprintWidthCells,
		BestCandidate.GridYawDegrees,
		BestCandidate.GridSize,
		ValidGridCandidates,
		PlacementHit.ImpactPoint.X,
		PlacementHit.ImpactPoint.Y,
		PlacementHit.ImpactPoint.Z));

	OutTransform = BestCandidate.PlacementTransform;
	OutSnapTargetActor = BestSupportPiece;
	SetPendingStairsGridPlacement(
		BestCandidate.GridOriginLocation,
		BestCandidate.BaseGridX,
		BestCandidate.BaseGridY,
		BestCandidate.BaseGridLevel,
		BestCandidate.ExitGridX,
		BestCandidate.ExitGridY,
		BestCandidate.ExitGridLevel,
		BestCandidate.ForwardX,
		BestCandidate.ForwardY,
		BestCandidate.FootprintLengthCells,
		BestCandidate.FootprintWidthCells,
		BestCandidate.GridYawDegrees,
		BestCandidate.GridSize,
		BestCandidate.GridLevelHeight);
	return true;
}

bool UBaseBuildingPlacementComponent::ResolveSocketPlacementTransform(
	FTransform& OutTransform,
	const FHitResult& PlacementHit,
	const AActor*& OutSnapTargetActor) const
{
	OutSnapTargetActor = nullptr;

	if (!ActivePieceDefinition)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const UStaticMesh* ActivePieceMesh = ResolvePreviewMesh(ActivePieceDefinition);
	if (!World || !ActivePieceMesh)
	{
		return false;
	}

	TArray<FBaseBuildingSnapSocket> SourceSockets;
	ActivePieceDefinition->GetEffectiveSnapSockets(SourceSockets);
	if (SourceSockets.Num() == 0)
	{
		return false;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingSnapSocketSearch), false, GetOwner());
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);

	World->OverlapMultiByObjectType(
		Overlaps,
		PlacementHit.ImpactPoint,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SnapSocketSearchRadius),
		QueryParams);

	TSet<const ABaseBuildingPieceActor*> TargetPieces;
	if (const ABaseBuildingPieceActor* HitPiece = Cast<ABaseBuildingPieceActor>(PlacementHit.GetActor()))
	{
		TargetPieces.Add(HitPiece);
	}

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor()))
		{
			TargetPieces.Add(PieceActor);
		}
	}

	FBaseBuildingSnapCandidate BestCandidate;
	for (const ABaseBuildingPieceActor* TargetPiece : TargetPieces)
	{
		if (!TargetPiece ||
			TargetPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
			TargetPiece->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			continue;
		}

		const UBuildingPieceDefinition* TargetDefinition = TargetPiece->GetPieceDefinition();
		if (!TargetDefinition)
		{
			continue;
		}

		TArray<FBaseBuildingSnapSocket> TargetSockets;
		TargetDefinition->GetEffectiveSnapSockets(TargetSockets);
		if (TargetSockets.Num() == 0)
		{
			continue;
		}

		const FTransform TargetPieceTransform = TargetPiece->GetActorTransform();
		for (const FBaseBuildingSnapSocket& TargetSocket : TargetSockets)
		{
			if (!TargetSocket.bCanBeTarget)
			{
				continue;
			}

			const FTransform TargetSocketWorldTransform = MakeSocketWorldTransform(TargetPieceTransform, TargetSocket);
			const float SocketDistance = FVector::Dist(TargetSocketWorldTransform.GetLocation(), PlacementHit.ImpactPoint);
			for (const FBaseBuildingSnapSocket& SourceSocket : SourceSockets)
			{
				if (!AreSnapSocketsCompatible(SourceSocket, TargetSocket))
				{
					continue;
				}

				float PairMaxDistance = SnapSocketMaxDistance;
				if (IsEdgeLikeSnapPair(SourceSocket, TargetSocket))
				{
					PairMaxDistance = FMath::Min(PairMaxDistance, FMath::Max(100.0f, ActivePieceDefinition->GridSize * 0.45f));
				}
				else if (SourceSocket.SocketType == EBaseBuildingSnapSocketType::RoofBottom &&
					TargetSocket.SocketType == EBaseBuildingSnapSocketType::WallTop)
				{
					PairMaxDistance = FMath::Max(PairMaxDistance, ActivePieceDefinition->GridSize * 0.85f);
				}

				if (SocketDistance > PairMaxDistance)
				{
					continue;
				}

				FTransform CandidateTransform = FTransform::Identity;
				if (!BuildPlacementFromSocketPair(SourceSocket, TargetSocketWorldTransform, TargetSocket, CandidateTransform))
				{
					continue;
				}

				if (!IsPlacementAreaClear(CandidateTransform, PlacementHit, ActivePieceMesh, TargetPiece))
				{
					continue;
				}

				const float CandidateScore = SocketDistance;
				if (CandidateScore < BestCandidate.Score)
				{
					BestCandidate.PlacementTransform = CandidateTransform;
					BestCandidate.TargetPiece = TargetPiece;
					BestCandidate.SourceSocketId = SourceSocket.SocketId;
					BestCandidate.TargetSocketId = TargetSocket.SocketId;
					BestCandidate.Score = CandidateScore;
				}
			}
		}
	}

	const ABaseBuildingPieceActor* BestTargetPiece = BestCandidate.TargetPiece.Get();
	if (!BestTargetPiece)
	{
		return false;
	}

	OutTransform = BestCandidate.PlacementTransform;
	OutSnapTargetActor = BestTargetPiece;
	return true;
}

bool UBaseBuildingPlacementComponent::BuildPlacementFromSocketPair(
	const FBaseBuildingSnapSocket& SourceSocket,
	const FTransform& TargetSocketWorldTransform,
	const FBaseBuildingSnapSocket& TargetSocket,
	FTransform& OutTransform) const
{
	if (!ActivePieceDefinition)
	{
		return false;
	}
	(void)TargetSocket;

	FQuat DesiredSourceRotation = TargetSocketWorldTransform.GetRotation();
	if (ShouldFlipSocketFacing(SourceSocket))
	{
		DesiredSourceRotation = DesiredSourceRotation * FQuat(FVector::UpVector, PI);
	}

	const FQuat ActorRotation = DesiredSourceRotation * SourceSocket.RelativeTransform.GetRotation().Inverse();
	FRotator ActorRotator = ActorRotation.Rotator();
	ActorRotator.Pitch = 0.0f;
	ActorRotator.Roll = 0.0f;
	ActorRotator.Yaw = FRotator::ClampAxis(ActorRotator.Yaw);

	const FQuat ActorYawQuat = ActorRotator.Quaternion();
	const FVector ActorLocation =
		TargetSocketWorldTransform.GetLocation() -
		ActorYawQuat.RotateVector(SourceSocket.RelativeTransform.GetLocation());

	OutTransform = FTransform(ActorRotator, ActorLocation, GetActivePlacementScale());
	return true;
}

FTransform UBaseBuildingPlacementComponent::MakeSocketWorldTransform(
	const FTransform& PieceTransform,
	const FBaseBuildingSnapSocket& Socket) const
{
	const FVector WorldLocation = PieceTransform.TransformPositionNoScale(Socket.RelativeTransform.GetLocation());
	const FQuat WorldRotation = PieceTransform.GetRotation() * Socket.RelativeTransform.GetRotation();
	return FTransform(WorldRotation, WorldLocation, FVector::OneVector);
}

bool UBaseBuildingPlacementComponent::AreSnapSocketsCompatible(
	const FBaseBuildingSnapSocket& SourceSocket,
	const FBaseBuildingSnapSocket& TargetSocket) const
{
	if (!SourceSocket.bCanBeSource || !TargetSocket.bCanBeTarget)
	{
		return false;
	}

	if (SourceSocket.CompatibleTargetTypes.Num() == 0)
	{
		return SourceSocket.SocketType == TargetSocket.SocketType;
	}

	return SourceSocket.CompatibleTargetTypes.Contains(TargetSocket.SocketType);
}

bool UBaseBuildingPlacementComponent::IsPlacementAreaClear(
	const FTransform& PlacementTransform,
	const FHitResult& GroundHit,
	const UStaticMesh* PreviewMesh,
	const AActor* ExtraIgnoredActor) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !PreviewMesh || !Pawn)
	{
		return false;
	}

	if (IsFoundationPlacementCellOccupied(PlacementTransform))
	{
		return false;
	}

	if (ActivePieceDefinition &&
		ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Wall &&
		IsWallPlacementBlockedByStairs(PlacementTransform, PreviewMesh))
	{
		return false;
	}

	const FBoxSphereBounds MeshBounds = PreviewMesh->GetBounds();
	const FVector PlacementScale = PlacementTransform.GetScale3D().GetAbs();
	FVector BoxExtent = MeshBounds.BoxExtent;
	BoxExtent.X = FMath::Max(40.0f, BoxExtent.X * PlacementScale.X * 0.92f);
	BoxExtent.Y = FMath::Max(40.0f, BoxExtent.Y * PlacementScale.Y * 0.92f);
	BoxExtent.Z = FMath::Max(20.0f, BoxExtent.Z * PlacementScale.Z * 0.65f);

	const FVector CenterOffset = PlacementTransform.GetRotation().RotateVector(FVector(
		MeshBounds.Origin.X * PlacementScale.X,
		MeshBounds.Origin.Y * PlacementScale.Y,
		BoxExtent.Z + 6.0f));
	const FVector BoxCenter = PlacementTransform.GetLocation() + CenterOffset;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingPlacementOverlap), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}
	if (ExtraIgnoredActor)
	{
		QueryParams.AddIgnoredActor(ExtraIgnoredActor);
	}
	if (GroundHit.GetActor())
	{
		const bool bGroundActorIsPiece = GroundHit.GetActor()->IsA<ABaseBuildingPieceActor>();
		const bool bNeedsPieceOverlapCheck =
			ActivePieceDefinition &&
			ActivePieceDefinition->SnapRule == EBaseBuildingPieceSnapRule::GroundGrid &&
			bGroundActorIsPiece &&
			GroundHit.GetActor() != ExtraIgnoredActor;
		if (!bNeedsPieceOverlapCheck)
		{
			QueryParams.AddIgnoredActor(GroundHit.GetActor());
		}
	}

	const bool bBlocked = World->OverlapBlockingTestByChannel(
		BoxCenter,
		PlacementTransform.GetRotation(),
		ECC_WorldStatic,
		FCollisionShape::MakeBox(BoxExtent),
		QueryParams);

	return !bBlocked;
}

bool UBaseBuildingPlacementComponent::IsStairsPlacementAreaClear(
	const FTransform& PlacementTransform,
	const FHitResult& GroundHit,
	const UStaticMesh* PreviewMesh,
	const AActor* ExtraIgnoredActor) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !PreviewMesh || !Pawn)
	{
		return false;
	}

	const FBoxSphereBounds MeshBounds = PreviewMesh->GetBounds();
	const FVector PlacementScale = PlacementTransform.GetScale3D().GetAbs();
	const FQuat PlacementRotation = PlacementTransform.GetRotation();

	auto AddCommonIgnoredActors = [&](FCollisionQueryParams& QueryParams)
	{
		if (PreviewActor)
		{
			QueryParams.AddIgnoredActor(PreviewActor);
		}
		if (ExtraIgnoredActor)
		{
			QueryParams.AddIgnoredActor(ExtraIgnoredActor);
		}
		if (GroundHit.GetActor())
		{
			QueryParams.AddIgnoredActor(GroundHit.GetActor());
		}
	};

	FVector BoxExtent = MeshBounds.BoxExtent;
	BoxExtent.X = FMath::Max(40.0f, BoxExtent.X * PlacementScale.X * 0.86f);
	BoxExtent.Y = FMath::Max(40.0f, BoxExtent.Y * PlacementScale.Y * 0.86f);
	BoxExtent.Z = FMath::Max(20.0f, BoxExtent.Z * PlacementScale.Z * 0.58f);

	const FVector CenterOffset = PlacementRotation.RotateVector(FVector(
		MeshBounds.Origin.X * PlacementScale.X,
		MeshBounds.Origin.Y * PlacementScale.Y,
		BoxExtent.Z + 6.0f));
	const FVector BoxCenter = PlacementTransform.GetLocation() + CenterOffset;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingStairsPlacementOverlap), false, Pawn);
	AddCommonIgnoredActors(QueryParams);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByChannel(
		Overlaps,
		BoxCenter,
		PlacementRotation,
		ECC_WorldStatic,
		FCollisionShape::MakeBox(BoxExtent),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* OverlapActor = Overlap.GetActor();
		if (!OverlapActor)
		{
			continue;
		}

		if (IsLandscapePlacementSurface(OverlapActor))
		{
			continue;
		}

		if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(OverlapActor))
		{
			const EBaseBuildingPieceCategory Category = PieceActor->GetPieceCategory();
			if (Category == EBaseBuildingPieceCategory::Foundation ||
				Category == EBaseBuildingPieceCategory::Wall)
			{
				continue;
			}
		}

		if (!Overlap.bBlockingHit)
		{
			continue;
		}

		return false;
	}

	return true;
}

bool UBaseBuildingPlacementComponent::IsFoundationPlacementCellOccupied(const FTransform& PlacementTransform) const
{
	if (!ActivePieceDefinition || ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Foundation)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	const float GridSize = FMath::Max(25.0f, ActivePieceDefinition->GridSize);
	const float OccupiedCenterTolerance = GridSize * 0.45f;
	const FVector QueryLocation = PlacementTransform.GetLocation();
	if (bLastPlacementHasFoundationGridCell &&
		IsFoundationGridCellOccupied(
			LastPlacementGridOriginLocation,
			LastPlacementGridX,
			LastPlacementGridY,
			LastPlacementGridYawDegrees,
			LastPlacementGridSize,
			QueryLocation,
			LastPlacementGridLevel))
	{
		return true;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingFoundationOccupancy), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		QueryLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(OccupiedCenterTolerance),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Foundation ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed)
		{
			continue;
		}

		const FVector ExistingLocation = PieceActor->GetActorLocation();
		if (FVector::DistSquared2D(ExistingLocation, QueryLocation) <= FMath::Square(OccupiedCenterTolerance) &&
			FMath::Abs(ExistingLocation.Z - QueryLocation.Z) <= GridSize * 0.25f)
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::IsFoundationGridCellOccupied(
	const FVector& GridOriginLocation,
	const int32 GridX,
	const int32 GridY,
	const float GridYawDegrees,
	const float GridSize,
	const FVector& QueryLocation,
	const int32 GridLevel) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
	const float SearchRadius = FMath::Max(100.0f, EffectiveGridSize * 0.55f);
	const float LocationTolerance = EffectiveGridSize * 0.18f;
	const float OriginTolerance = EffectiveGridSize * 0.08f;
	const float SizeTolerance = FMath::Max(1.0f, EffectiveGridSize * 0.02f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingFoundationGridOccupancy), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		QueryLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Foundation ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed)
		{
			continue;
		}

		if (PieceActor->HasGridCell())
		{
			const float YawDelta = FMath::Abs(FRotator::NormalizeAxis(PieceActor->GetGridYawDegrees() - GridYawDegrees));
			const bool bSameGrid =
				FVector::DistSquared2D(PieceActor->GetGridOriginLocation(), GridOriginLocation) <= FMath::Square(OriginTolerance) &&
				FMath::Abs(PieceActor->GetGridOriginLocation().Z - GridOriginLocation.Z) <= EffectiveGridSize * 0.25f &&
				YawDelta <= 1.0f &&
				FMath::Abs(PieceActor->GetGridSize() - EffectiveGridSize) <= SizeTolerance;
			if (bSameGrid &&
				PieceActor->GetGridX() == GridX &&
				PieceActor->GetGridY() == GridY &&
				PieceActor->GetGridLevel() == GridLevel)
			{
				return true;
			}
		}

		const FVector ExistingLocation = PieceActor->GetActorLocation();
		if (FVector::DistSquared2D(ExistingLocation, QueryLocation) <= FMath::Square(LocationTolerance) &&
			FMath::Abs(ExistingLocation.Z - QueryLocation.Z) <= EffectiveGridSize * 0.25f)
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::IsStairsGridCellOccupied(
	const FVector& GridOriginLocation,
	const int32 GridX,
	const int32 GridY,
	const int32 GridLevel,
	const float GridYawDegrees,
	const float GridSize,
	const FVector& QueryLocation) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
	const float SearchRadius = FMath::Max(100.0f, EffectiveGridSize * 0.55f);
	const float LocationTolerance = EffectiveGridSize * 0.18f;
	const float OriginTolerance = EffectiveGridSize * 0.08f;
	const float SizeTolerance = FMath::Max(1.0f, EffectiveGridSize * 0.02f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingStairsGridOccupancy), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		QueryLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Stairs ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed)
		{
			continue;
		}

		if (PieceActor->HasGridCell())
		{
			const float YawDelta = FMath::Abs(FRotator::NormalizeAxis(PieceActor->GetGridYawDegrees() - GridYawDegrees));
			const bool bSameGrid =
				FVector::DistSquared2D(PieceActor->GetGridOriginLocation(), GridOriginLocation) <= FMath::Square(OriginTolerance) &&
				FMath::Abs(PieceActor->GetGridOriginLocation().Z - GridOriginLocation.Z) <= EffectiveGridSize * 0.25f &&
				YawDelta <= 1.0f &&
				FMath::Abs(PieceActor->GetGridSize() - EffectiveGridSize) <= SizeTolerance;
			if (bSameGrid &&
				PieceActor->GetGridX() == GridX &&
				PieceActor->GetGridY() == GridY &&
				PieceActor->GetGridLevel() == GridLevel)
			{
				return true;
			}
		}

		const FVector ExistingLocation = PieceActor->GetActorLocation();
		if (FVector::DistSquared2D(ExistingLocation, QueryLocation) <= FMath::Square(LocationTolerance) &&
			FMath::Abs(ExistingLocation.Z - QueryLocation.Z) <= EffectiveGridSize * 0.35f)
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::IsStairsAccessBlockedByWall(
	const FVector& LowerEntryAnchorLocation,
	const FVector& UpperExitAnchorLocation,
	const float BlockingWallYawDegrees,
	const float GridSize) const
{
	return IsStairsWallAnchorBlocked(LowerEntryAnchorLocation, BlockingWallYawDegrees, GridSize) ||
		IsStairsWallAnchorBlocked(UpperExitAnchorLocation, BlockingWallYawDegrees, GridSize);
}

bool UBaseBuildingPlacementComponent::IsStairsWallAnchorBlocked(
	const FVector& AnchorLocation,
	const float BlockingWallYawDegrees,
	const float GridSize) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
	const float SearchRadius = EffectiveGridSize * 0.36f;
	const float AnchorTolerance = EffectiveGridSize * 0.22f;
	const float VerticalTolerance = EffectiveGridSize * 0.32f;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingStairsAccessWall), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		AnchorLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Wall ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed)
		{
			continue;
		}

		UStaticMeshComponent* ExistingMeshComponent = PieceActor->GetPieceMeshComponent();
		UStaticMesh* ExistingMesh = ExistingMeshComponent ? ExistingMeshComponent->GetStaticMesh() : nullptr;
		if (!ExistingMesh)
		{
			continue;
		}

		const FVector ExistingScale = PieceActor->GetActorTransform().GetScale3D().GetAbs();
		const FVector ExistingAnchorOffset = GetScaledWallBaseAnchorOffset(ExistingMesh, ExistingScale);
		const FVector ExistingAnchorWorldLocation =
			PieceActor->GetActorLocation() +
			PieceActor->GetActorQuat().RotateVector(ExistingAnchorOffset);
		const FBoxSphereBounds ExistingWorldBounds = ExistingMeshComponent->Bounds;
		const bool bWithinWallHeight =
			AnchorLocation.Z >= ExistingWorldBounds.Origin.Z - ExistingWorldBounds.BoxExtent.Z - VerticalTolerance &&
			AnchorLocation.Z <= ExistingWorldBounds.Origin.Z + ExistingWorldBounds.BoxExtent.Z + VerticalTolerance;
		const bool bSameAnchor =
			FVector::DistSquared2D(ExistingAnchorWorldLocation, AnchorLocation) <= FMath::Square(AnchorTolerance) &&
			bWithinWallHeight;
		if (!bSameAnchor)
		{
			continue;
		}

		const float YawDelta = FMath::Abs(FRotator::NormalizeAxis(PieceActor->GetActorRotation().Yaw - BlockingWallYawDegrees));
		if (YawDelta <= 12.0f || FMath::Abs(YawDelta - 180.0f) <= 12.0f)
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::IsStairsFootprintBlockedByWall(
	const FVector& GridOriginLocation,
	const int32 BaseGridX,
	const int32 BaseGridY,
	const int32 BaseGridLevel,
	const int32 ExitGridX,
	const int32 ExitGridY,
	const int32 ExitGridLevel,
	const int32 ForwardX,
	const int32 ForwardY,
	const int32 FootprintLengthCells,
	const int32 FootprintWidthCells,
	const float GridYawDegrees,
	const float GridSize,
	const float GridLevelHeight,
	const float FoundationTopOffsetZ) const
{
	const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
	const FQuat GridRotation = FRotator(0.0f, GridYawDegrees, 0.0f).Quaternion();
	const FIntPoint ForwardDirection(ForwardX, ForwardY);
	if (FMath::Abs(ForwardDirection.X) + FMath::Abs(ForwardDirection.Y) != 1)
	{
		return false;
	}

	const FIntPoint RightDirection = GetGridRightDirection(ForwardDirection);
	const int32 EffectiveLength = FMath::Max(1, FootprintLengthCells);
	const int32 EffectiveWidth = FMath::Max(1, FootprintWidthCells);
	const int32 HalfRightFootprint = EffectiveWidth / 2;
	const FIntPoint EdgeNormals[4] =
	{
		FIntPoint(1, 0),
		FIntPoint(-1, 0),
		FIntPoint(0, 1),
		FIntPoint(0, -1)
	};

	auto IsCellEdgeBlocked = [&](const int32 CellX, const int32 CellY, const int32 CellLevel, const FIntPoint& EdgeNormal) -> bool
	{
		FVector EdgeAnchorLocation = GetFoundationGridCellWorldLocation(
			GridOriginLocation,
			CellX,
			CellY,
			GridYawDegrees,
			EffectiveGridSize,
			CellLevel,
			GridLevelHeight);
		EdgeAnchorLocation += GridRotation.RotateVector(FVector(EdgeNormal.X, EdgeNormal.Y, 0.0f) * (EffectiveGridSize * 0.5f));
		EdgeAnchorLocation.Z += FoundationTopOffsetZ;

		const float BlockingWallYawDegrees = GetWallYawForGridEdgeNormal(GridYawDegrees, EdgeNormal);
		return IsStairsWallAnchorBlocked(EdgeAnchorLocation, BlockingWallYawDegrees, EffectiveGridSize);
	};

	for (int32 CellIndex = 0; CellIndex < EffectiveLength; ++CellIndex)
	{
		for (int32 WidthIndex = 0; WidthIndex < EffectiveWidth; ++WidthIndex)
		{
			const int32 RightOffset = WidthIndex - HalfRightFootprint;
			const int32 CellX =
				BaseGridX +
				ForwardDirection.X * CellIndex +
				RightDirection.X * RightOffset;
			const int32 CellY =
				BaseGridY +
				ForwardDirection.Y * CellIndex +
				RightDirection.Y * RightOffset;
			for (const FIntPoint& EdgeNormal : EdgeNormals)
			{
				if (IsCellEdgeBlocked(CellX, CellY, BaseGridLevel, EdgeNormal))
				{
					return true;
				}
			}
		}
	}

	for (const FIntPoint& EdgeNormal : EdgeNormals)
	{
		if (IsCellEdgeBlocked(ExitGridX, ExitGridY, ExitGridLevel, EdgeNormal))
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::IsWallPlacementBlockedByStairs(
	const FTransform& PlacementTransform,
	const UStaticMesh* PreviewMesh) const
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn || !PreviewMesh)
	{
		return false;
	}

	const FBoxSphereBounds MeshBounds = PreviewMesh->GetBounds();
	const FVector PlacementScale = PlacementTransform.GetScale3D().GetAbs();
	FVector BoxExtent = MeshBounds.BoxExtent;
	BoxExtent.X = FMath::Max(32.0f, BoxExtent.X * PlacementScale.X * 0.92f);
	BoxExtent.Y = FMath::Max(32.0f, BoxExtent.Y * PlacementScale.Y * 0.92f);
	BoxExtent.Z = FMath::Max(40.0f, BoxExtent.Z * PlacementScale.Z * 0.82f);

	const FVector CenterOffset = PlacementTransform.GetRotation().RotateVector(FVector(
		MeshBounds.Origin.X * PlacementScale.X,
		MeshBounds.Origin.Y * PlacementScale.Y,
		BoxExtent.Z + 8.0f));
	const FVector BoxCenter = PlacementTransform.GetLocation() + CenterOffset;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingWallStairsBlock), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		BoxCenter,
		PlacementTransform.GetRotation(),
		ObjectParams,
		FCollisionShape::MakeBox(BoxExtent),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Stairs ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed ||
			PieceActor->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			continue;
		}

		return true;
	}

	const FVector WallAnchorOffset = GetScaledWallBaseAnchorOffset(PreviewMesh, PlacementScale);
	const FVector WallAnchorLocation =
		PlacementTransform.GetLocation() +
		PlacementTransform.GetRotation().RotateVector(WallAnchorOffset);
	const float SearchRadius = FMath::Max(360.0f, (ActivePieceDefinition ? ActivePieceDefinition->GridSize : 400.0f) * 1.35f);

	auto IsBlockingStairPiece = [&](const ABaseBuildingPieceActor* StairPiece) -> bool
	{
		if (!StairPiece ||
			StairPiece->GetPieceCategory() != EBaseBuildingPieceCategory::Stairs ||
			StairPiece->GetPieceState() == EBaseBuildingState::Destroyed ||
			StairPiece->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			return false;
		}

		if (!StairPiece->HasGridCell())
		{
			return false;
		}

		const UBuildingPieceDefinition* StairDefinition = StairPiece->GetPieceDefinition();
		UStaticMeshComponent* StairMeshComponent = StairPiece->GetPieceMeshComponent();
		UStaticMesh* StairMesh = StairMeshComponent ? StairMeshComponent->GetStaticMesh() : nullptr;
		const float StairGridSize = FMath::Max(
			25.0f,
			StairPiece->HasGridCell()
				? StairPiece->GetGridSize()
				: (StairDefinition ? StairDefinition->GridSize : 400.0f));
		const float StairGridLevelHeight = FMath::Max(
			50.0f,
			StairPiece->HasGridCell()
				? StairPiece->GetGridLevelHeight()
				: (StairDefinition ? StairDefinition->LevelHeight : 240.0f));
		const FBaseBuildingStairLayout StairLayout = BuildStairLayout(
			StairDefinition,
			StairMesh,
			StairPiece->GetActorScale3D(),
			StairGridSize,
			StairGridLevelHeight);

		float StairYawDegrees = 0.0f;
		const FIntPoint StairForward = GetNearestGridDirectionFromYaw(
			StairPiece->GetActorRotation().Yaw,
			StairPiece->GetGridYawDegrees(),
			StairYawDegrees);
		const FIntPoint StairRight = GetGridRightDirection(StairForward);

		auto IsMatchingStairCellEdge = [&](const FVector& GridOriginLocation, const int32 GridX, const int32 GridY, const int32 GridLevel, const float GridYawDegrees, const float GridSize, const float GridLevelHeight) -> bool
		{
			const float EffectiveGridSize = FMath::Max(25.0f, GridSize);
			const float AnchorTolerance = FMath::Max(32.0f, EffectiveGridSize * 0.14f);
			const float VerticalTolerance = FMath::Max(80.0f, GridLevelHeight * 0.36f);
			const FQuat GridRotation = FRotator(0.0f, GridYawDegrees, 0.0f).Quaternion();
			const FIntPoint EdgeNormals[4] =
			{
				FIntPoint(1, 0),
				FIntPoint(-1, 0),
				FIntPoint(0, 1),
				FIntPoint(0, -1)
			};

			for (const FIntPoint& EdgeNormal : EdgeNormals)
			{
				FVector EdgeAnchorLocation = GetFoundationGridCellWorldLocation(
					GridOriginLocation,
					GridX,
					GridY,
					GridYawDegrees,
					EffectiveGridSize,
					GridLevel,
					GridLevelHeight);
				EdgeAnchorLocation += GridRotation.RotateVector(FVector(EdgeNormal.X, EdgeNormal.Y, 0.0f) * (EffectiveGridSize * 0.5f));

				if (FVector::DistSquared2D(EdgeAnchorLocation, WallAnchorLocation) > FMath::Square(AnchorTolerance) ||
					FMath::Abs(EdgeAnchorLocation.Z - WallAnchorLocation.Z) > VerticalTolerance)
				{
					continue;
				}

				const float ExpectedWallYawDegrees = GetWallYawForGridEdgeNormal(GridYawDegrees, EdgeNormal);
				const float YawDelta = FMath::Abs(FRotator::NormalizeAxis(PlacementTransform.Rotator().Yaw - ExpectedWallYawDegrees));
				if (YawDelta <= 12.0f || FMath::Abs(YawDelta - 180.0f) <= 12.0f)
				{
					return true;
				}
			}

			return false;
		};

		const int32 HalfRightFootprint = FMath::Max(1, StairLayout.FootprintWidthCells) / 2;
		for (int32 CellIndex = 0; CellIndex < FMath::Max(1, StairLayout.FootprintLengthCells); ++CellIndex)
		{
			for (int32 WidthIndex = 0; WidthIndex < FMath::Max(1, StairLayout.FootprintWidthCells); ++WidthIndex)
			{
				const int32 RightOffset = WidthIndex - HalfRightFootprint;
				const int32 FootprintX =
					StairPiece->GetGridX() +
					StairForward.X * CellIndex +
					StairRight.X * RightOffset;
				const int32 FootprintY =
					StairPiece->GetGridY() +
					StairForward.Y * CellIndex +
					StairRight.Y * RightOffset;
				if (IsMatchingStairCellEdge(
					StairPiece->GetGridOriginLocation(),
					FootprintX,
					FootprintY,
					StairPiece->GetGridLevel(),
					StairPiece->GetGridYawDegrees(),
					StairGridSize,
					StairGridLevelHeight))
				{
					return true;
				}
			}
		}

		return StairPiece->HasStairExitGridAnchor() &&
			IsMatchingStairCellEdge(
				StairPiece->GetStairExitGridOriginLocation(),
				StairPiece->GetStairExitGridX(),
				StairPiece->GetStairExitGridY(),
				StairPiece->GetStairExitGridLevel(),
				StairPiece->GetStairExitGridYawDegrees(),
				StairPiece->GetStairExitGridSize(),
				StairPiece->GetStairExitGridLevelHeight());
	};

	Overlaps.Reset();
	World->OverlapMultiByObjectType(
		Overlaps,
		WallAnchorLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* StairPiece = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (IsBlockingStairPiece(StairPiece))
		{
			return true;
		}
	}

	for (TActorIterator<ABaseBuildingPieceActor> It(World); It; ++It)
	{
		if (IsBlockingStairPiece(*It))
		{
			return true;
		}
	}

	return false;
}

bool UBaseBuildingPlacementComponent::TryDestroyTargetedStructure()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerController || !Pawn)
	{
		return false;
	}

	FHitResult Hit;
	if (!FindTargetedStructure(Hit))
	{
		return false;
	}

	FDamageEvent DamageEvent;
	if (ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Hit.GetActor()))
	{
		if (PieceActor->GetPieceState() == EBaseBuildingState::Destroyed ||
			PieceActor->GetPieceState() == EBaseBuildingState::Unregistered)
		{
			return false;
		}

		const FString DestroyedActorName = GetNameSafe(PieceActor);
		const FString DestroyedPieceCategory = GetPieceCategoryDebugName(PieceActor);
		const float DamageAmount = FMath::Max(1.0f, PieceActor->GetMaxHealth());
		PieceActor->TakeDamage(DamageAmount, DamageEvent, PlayerController, Pawn);
		HideAndDestroyStructureActor(PieceActor);
		HideDemolishHintWidget();
		UE_LOG(
			LogBaseBuilding,
			Log,
			TEXT("YapiParcasiGirdiIleYikildi actor=%s parca=%s"),
			*DestroyedActorName,
			*DestroyedPieceCategory);
		return true;
	}

	if (ABaseBuildingActor* BuildingActor = Cast<ABaseBuildingActor>(Hit.GetActor()))
	{
		if (BuildingActor->GetBuildingState() == EBaseBuildingState::Destroyed ||
			BuildingActor->GetBuildingState() == EBaseBuildingState::Unregistered)
		{
			return false;
		}

		const FString DestroyedActorName = GetNameSafe(BuildingActor);
		const float DamageAmount = FMath::Max(1.0f, BuildingActor->GetMaxHealth());
		BuildingActor->TakeDamage(DamageAmount, DamageEvent, PlayerController, Pawn);
		HideAndDestroyStructureActor(BuildingActor);
		HideDemolishHintWidget();
		UE_LOG(LogBaseBuilding, Log, TEXT("YapiGirdiIleYikildi actor=%s"), *DestroyedActorName);
		return true;
	}

	return false;
}

bool UBaseBuildingPlacementComponent::FindTargetedStructure(FHitResult& OutHit) const
{
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	const APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;
	UWorld* World = GetWorld();
	if (!PlayerController || !Pawn || !CameraManager || !World)
	{
		return false;
	}

	const FVector TraceStart = CameraManager->GetCameraLocation();
	const FVector TraceEnd = TraceStart + CameraManager->GetCameraRotation().Vector() * PlacementTraceDistance;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingDestroyTrace), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	if (!World->LineTraceSingleByChannel(OutHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) || !OutHit.bBlockingHit)
	{
		return false;
	}

	if (FVector::Dist2D(Pawn->GetActorLocation(), OutHit.ImpactPoint) > MaxPlacementDistanceFromPlayer)
	{
		return false;
	}

	if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(OutHit.GetActor()))
	{
		return PieceActor->GetPieceState() != EBaseBuildingState::Destroyed &&
			PieceActor->GetPieceState() != EBaseBuildingState::Unregistered;
	}

	if (const ABaseBuildingActor* BuildingActor = Cast<ABaseBuildingActor>(OutHit.GetActor()))
	{
		return BuildingActor->GetBuildingState() != EBaseBuildingState::Destroyed &&
			BuildingActor->GetBuildingState() != EBaseBuildingState::Unregistered;
	}

	return false;
}

FText UBaseBuildingPlacementComponent::GetTargetedStructureDisplayName(const AActor* TargetActor) const
{
	if (const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(TargetActor))
	{
		const UBuildingPieceDefinition* PieceDefinition = PieceActor->GetPieceDefinition();
		if (PieceDefinition && !PieceDefinition->DisplayName.IsEmpty())
		{
			return PieceDefinition->DisplayName;
		}
		if (PieceDefinition && !PieceDefinition->GetPieceId().IsNone())
		{
			return FText::FromName(PieceDefinition->GetPieceId());
		}
		return FText::FromString(TEXT("Yapi parcasi"));
	}

	if (const ABaseBuildingActor* BuildingActor = Cast<ABaseBuildingActor>(TargetActor))
	{
		const UBuildingDefinition* BuildingDefinition = BuildingActor->GetBuildingDefinition();
		if (BuildingDefinition && !BuildingDefinition->DisplayName.IsEmpty())
		{
			return BuildingDefinition->DisplayName;
		}
		if (BuildingDefinition && !BuildingDefinition->GetBuildingId().IsNone())
		{
			return FText::FromName(BuildingDefinition->GetBuildingId());
		}
		return FText::FromString(TEXT("Bina"));
	}

	return FText::FromString(TEXT("Yapi"));
}

void UBaseBuildingPlacementComponent::UpdateDestroyHintWidget()
{
	if (CatalogWidget)
	{
		HideDemolishHintWidget();
		return;
	}

	FHitResult Hit;
	if (!FindTargetedStructure(Hit))
	{
		HideDemolishHintWidget();
		return;
	}

	UBaseBuildingDemolishHintWidget* HintWidget = EnsureDemolishHintWidget();
	if (!HintWidget)
	{
		return;
	}

	HintWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UBaseBuildingPlacementComponent::LogStairsPlacementDebugMessage(const FString& Message, const bool bForce) const
{
	if (CVarLogStairsPlacement.GetValueOnGameThread() <= 0)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const double NowSeconds = World ? World->GetTimeSeconds() : FPlatformTime::Seconds();
	if (!bForce &&
		Message == LastStairsPlacementDebugMessage &&
		NowSeconds - LastStairsPlacementDebugTimeSeconds < 0.75)
	{
		return;
	}

	LastStairsPlacementDebugMessage = Message;
	LastStairsPlacementDebugTimeSeconds = NowSeconds;
	UE_LOG(LogBaseBuilding, Warning, TEXT("%s"), *Message);
}

bool UBaseBuildingPlacementComponent::IsWallEdgeOccupied(
	const FTransform& PlacementTransform,
	const FVector& EdgeAnchorWorldLocation) const
{
	if (!ActivePieceDefinition || ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Wall)
	{
		return false;
	}

	UWorld* World = GetWorld();
	const APlayerController* PlayerController = GetOwningPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !Pawn)
	{
		return false;
	}

	const float GridSize = FMath::Max(25.0f, ActivePieceDefinition->GridSize);
	const float AnchorTolerance = FMath::Max(18.0f, GridSize * 0.08f);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BaseBuildingWallEdgeOccupancy), false, Pawn);
	if (PreviewActor)
	{
		QueryParams.AddIgnoredActor(PreviewActor);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	World->OverlapMultiByObjectType(
		Overlaps,
		EdgeAnchorWorldLocation,
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(GridSize * 0.35f),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		const ABaseBuildingPieceActor* PieceActor = Cast<ABaseBuildingPieceActor>(Overlap.GetActor());
		if (!PieceActor ||
			PieceActor->GetPieceCategory() != EBaseBuildingPieceCategory::Wall ||
			PieceActor->GetPieceState() == EBaseBuildingState::Destroyed)
		{
			continue;
		}

		const UBuildingPieceDefinition* ExistingDefinition = PieceActor->GetPieceDefinition();
		UStaticMeshComponent* ExistingMeshComponent = PieceActor->GetPieceMeshComponent();
		UStaticMesh* ExistingMesh = ExistingMeshComponent ? ExistingMeshComponent->GetStaticMesh() : nullptr;
		if (!ExistingDefinition || !ExistingMesh)
		{
			continue;
		}

		const FVector ExistingScale = PieceActor->GetActorTransform().GetScale3D().GetAbs();
		const FVector ExistingAnchorOffset = GetScaledWallBaseAnchorOffset(ExistingMesh, ExistingScale);
		const FVector ExistingAnchorWorldLocation =
			PieceActor->GetActorLocation() +
			PieceActor->GetActorQuat().RotateVector(ExistingAnchorOffset);

		const bool bSameAnchor =
			FVector::DistSquared2D(ExistingAnchorWorldLocation, EdgeAnchorWorldLocation) <= FMath::Square(AnchorTolerance) &&
			FMath::Abs(ExistingAnchorWorldLocation.Z - EdgeAnchorWorldLocation.Z) <= AnchorTolerance;
		if (!bSameAnchor)
		{
			continue;
		}

		const float YawDelta = FMath::Abs(FRotator::NormalizeAxis(PieceActor->GetActorRotation().Yaw - PlacementTransform.Rotator().Yaw));
		if (YawDelta <= 8.0f || FMath::Abs(YawDelta - 180.0f) <= 8.0f)
		{
			return true;
		}
	}

	return false;
}

void UBaseBuildingPlacementComponent::SetPendingFoundationGridCell(
	const FVector& GridOriginLocation,
	const int32 GridX,
	const int32 GridY,
	const float GridYawDegrees,
	const float GridSize,
	const int32 GridLevel,
	const float GridLevelHeight) const
{
	bLastPlacementHasFoundationGridCell = true;
	LastPlacementGridOriginLocation = GridOriginLocation;
	LastPlacementGridX = GridX;
	LastPlacementGridY = GridY;
	LastPlacementGridLevel = FMath::Max(0, GridLevel);
	LastPlacementGridYawDegrees = FRotator::ClampAxis(GridYawDegrees);
	LastPlacementGridSize = FMath::Max(25.0f, GridSize);
	LastPlacementGridLevelHeight = FMath::Max(50.0f, GridLevelHeight);
}

void UBaseBuildingPlacementComponent::ClearPendingFoundationGridCell() const
{
	bLastPlacementHasFoundationGridCell = false;
	LastPlacementGridOriginLocation = FVector::ZeroVector;
	LastPlacementGridX = 0;
	LastPlacementGridY = 0;
	LastPlacementGridLevel = 0;
	LastPlacementGridYawDegrees = 0.0f;
	LastPlacementGridSize = 400.0f;
	LastPlacementGridLevelHeight = 240.0f;
}

void UBaseBuildingPlacementComponent::SetPendingStairsGridPlacement(
	const FVector& GridOriginLocation,
	const int32 BaseGridX,
	const int32 BaseGridY,
	const int32 BaseGridLevel,
	const int32 ExitGridX,
	const int32 ExitGridY,
	const int32 ExitGridLevel,
	const int32 ForwardX,
	const int32 ForwardY,
	const int32 FootprintLengthCells,
	const int32 FootprintWidthCells,
	const float GridYawDegrees,
	const float GridSize,
	const float GridLevelHeight) const
{
	bLastPlacementHasStairsGridPlacement = true;
	LastStairsGridOriginLocation = GridOriginLocation;
	LastStairsBaseGridX = BaseGridX;
	LastStairsBaseGridY = BaseGridY;
	LastStairsBaseGridLevel = FMath::Max(0, BaseGridLevel);
	LastStairsExitGridX = ExitGridX;
	LastStairsExitGridY = ExitGridY;
	LastStairsExitGridLevel = FMath::Max(0, ExitGridLevel);
	LastStairsForwardX = FMath::Clamp(ForwardX, -1, 1);
	LastStairsForwardY = FMath::Clamp(ForwardY, -1, 1);
	LastStairsFootprintLengthCells = FMath::Max(1, FootprintLengthCells);
	LastStairsFootprintWidthCells = FMath::Max(1, FootprintWidthCells);
	LastStairsGridYawDegrees = FRotator::ClampAxis(GridYawDegrees);
	LastStairsGridSize = FMath::Max(25.0f, GridSize);
	LastStairsGridLevelHeight = FMath::Max(50.0f, GridLevelHeight);
}

void UBaseBuildingPlacementComponent::ClearPendingStairsGridPlacement() const
{
	bLastPlacementHasStairsGridPlacement = false;
	LastStairsGridOriginLocation = FVector::ZeroVector;
	LastStairsBaseGridX = 0;
	LastStairsBaseGridY = 0;
	LastStairsBaseGridLevel = 0;
	LastStairsExitGridX = 0;
	LastStairsExitGridY = 0;
	LastStairsExitGridLevel = 1;
	LastStairsForwardX = 1;
	LastStairsForwardY = 0;
	LastStairsFootprintLengthCells = 2;
	LastStairsFootprintWidthCells = 1;
	LastStairsGridYawDegrees = 0.0f;
	LastStairsGridSize = 400.0f;
	LastStairsGridLevelHeight = 240.0f;
}

void UBaseBuildingPlacementComponent::DrawPlacementTraceDebug(
	const FHitResult& TraceHit,
	const bool bHasPlacementTrace,
	const bool bIsValidPlacement) const
{
#if ENABLE_DRAW_DEBUG
	if (!bDrawPlacementTraceDebug)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector TraceStart = TraceHit.TraceStart;
	const FVector TraceEnd = TraceHit.bBlockingHit ? TraceHit.ImpactPoint : TraceHit.TraceEnd;
	const FColor TraceColor = bIsValidPlacement ? FColor::Green : FColor::Red;
	const float DrawDuration = FMath::Max(0.0f, PlacementTraceDebugDuration);
	const float DrawThickness = FMath::Max(0.1f, PlacementTraceDebugThickness);
	DrawDebugLine(World, TraceStart, TraceEnd, TraceColor, false, DrawDuration, 0, DrawThickness);

	if (TraceHit.bBlockingHit)
	{
		const FColor HitColor = bHasPlacementTrace && bIsValidPlacement ? FColor::Green : FColor::Red;
		DrawDebugSphere(
			World,
			TraceHit.ImpactPoint,
			FMath::Max(1.0f, PlacementTraceDebugHitRadius),
			12,
			HitColor,
			false,
			DrawDuration,
			0,
			DrawThickness);
		DrawDebugLine(
			World,
			TraceHit.ImpactPoint,
			TraceHit.ImpactPoint + TraceHit.ImpactNormal * FMath::Max(20.0f, PlacementTraceDebugHitRadius * 2.0f),
			HitColor,
			false,
			DrawDuration,
			0,
			DrawThickness);
		return;
	}

	DrawDebugPoint(World, TraceHit.TraceEnd, FMath::Max(4.0f, PlacementTraceDebugHitRadius), TraceColor, false, DrawDuration, 0);
#else
	(void)TraceHit;
	(void)bHasPlacementTrace;
	(void)bIsValidPlacement;
#endif
}

void UBaseBuildingPlacementComponent::DrawStairsPlacementDebug(const bool bIsValidPlacement) const
{
#if ENABLE_DRAW_DEBUG
	if (!bDrawPlacementTraceDebug ||
		!ActivePieceDefinition ||
		ActivePieceDefinition->Category != EBaseBuildingPieceCategory::Stairs ||
		!bLastPlacementHasStairsGridPlacement)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DrawDuration = FMath::Max(0.0f, PlacementTraceDebugDuration);
	const FColor FootprintColor = bIsValidPlacement ? FColor(0, 210, 255) : FColor::Red;
	const FColor ExitColor = bIsValidPlacement ? FColor(80, 255, 120) : FColor::Red;
	const float GridSize = FMath::Max(25.0f, LastStairsGridSize);
	const FQuat GridRotation = FRotator(0.0f, LastStairsGridYawDegrees, 0.0f).Quaternion();
	const FIntPoint ForwardDirection(LastStairsForwardX, LastStairsForwardY);
	const FIntPoint RightDirection = GetGridRightDirection(ForwardDirection);
	const int32 HalfRightFootprint = FMath::Max(1, LastStairsFootprintWidthCells) / 2;

	for (int32 CellIndex = 0; CellIndex < FMath::Max(1, LastStairsFootprintLengthCells); ++CellIndex)
	{
		for (int32 WidthIndex = 0; WidthIndex < FMath::Max(1, LastStairsFootprintWidthCells); ++WidthIndex)
		{
			const int32 RightOffset = WidthIndex - HalfRightFootprint;
			const int32 CellX =
				LastStairsBaseGridX +
				ForwardDirection.X * CellIndex +
				RightDirection.X * RightOffset;
			const int32 CellY =
				LastStairsBaseGridY +
				ForwardDirection.Y * CellIndex +
				RightDirection.Y * RightOffset;
			FVector CellLocation = GetFoundationGridCellWorldLocation(
				LastStairsGridOriginLocation,
				CellX,
				CellY,
				LastStairsGridYawDegrees,
				GridSize,
				LastStairsBaseGridLevel,
				LastStairsGridLevelHeight);
			CellLocation.Z += 8.0f;
			DrawDebugBox(
				World,
				CellLocation,
				FVector(GridSize * 0.46f, GridSize * 0.46f, 8.0f),
				GridRotation,
				FootprintColor,
				false,
				DrawDuration,
				0,
				FMath::Max(0.2f, PlacementTraceDebugThickness));
		}
	}

	FVector ExitLocation = GetFoundationGridCellWorldLocation(
		LastStairsGridOriginLocation,
		LastStairsExitGridX,
		LastStairsExitGridY,
		LastStairsGridYawDegrees,
		GridSize,
		LastStairsExitGridLevel,
		LastStairsGridLevelHeight);
	ExitLocation.Z += 18.0f;
	DrawDebugBox(
		World,
		ExitLocation,
		FVector(GridSize * 0.34f, GridSize * 0.34f, 18.0f),
		GridRotation,
		ExitColor,
		false,
		DrawDuration,
		0,
		FMath::Max(0.4f, PlacementTraceDebugThickness * 1.4f));

	const FVector BaseLocation = GetFoundationGridCellWorldLocation(
		LastStairsGridOriginLocation,
		LastStairsBaseGridX,
		LastStairsBaseGridY,
		LastStairsGridYawDegrees,
		GridSize,
		LastStairsBaseGridLevel,
		LastStairsGridLevelHeight);
	DrawDebugDirectionalArrow(
		World,
		BaseLocation + FVector(0.0f, 0.0f, 28.0f),
		ExitLocation,
		GridSize * 0.18f,
		ExitColor,
		false,
		DrawDuration,
		0,
		FMath::Max(0.5f, PlacementTraceDebugThickness * 1.6f));
#else
	(void)bIsValidPlacement;
#endif
}

void UBaseBuildingPlacementComponent::UpdatePreviewVisual(const bool bHasTrace, const bool bIsValid)
{
	if (!PreviewActor)
	{
		return;
	}

	if (!bHasTrace)
	{
		PreviewActor->SetPreviewColor(NeutralPreviewColor);
		return;
	}

	PreviewActor->SetPreviewColor(bIsValid ? ValidPreviewColor : InvalidPreviewColor);
}

void UBaseBuildingPlacementComponent::DestroyPreviewActor()
{
	if (PreviewActor)
	{
		PreviewActor->Destroy();
		PreviewActor = nullptr;
	}
}

void UBaseBuildingPlacementComponent::ShowCatalogWidget()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		return;
	}

	ResolveCatalogAssets();
	if (!CatalogSelectedBuildingDefinition)
	{
		CatalogSelectedBuildingDefinition = ResolveDefaultBuildingDefinition();
	}
	if (!CatalogSelectedPieceDefinition)
	{
		CatalogSelectedPieceDefinition = ResolveDefaultBuildingPieceDefinition();
	}

	if (!CatalogWidget)
	{
		UClass* WidgetClass = CatalogWidgetClass ? CatalogWidgetClass.Get() : UBaseBuildingCatalogWidget::StaticClass();
		CatalogWidget = CreateWidget<UBaseBuildingCatalogWidget>(PlayerController, WidgetClass, TEXT("BaseBuildingCatalog"));
		if (CatalogWidget)
		{
			CatalogWidget->SetCatalogContext(this, ResolveBuildingCatalogDefinition());
			CatalogWidget->SetSelectedPiece(CatalogSelectedPieceDefinition);
			CatalogWidget->SetSelectedBuilding(CatalogSelectedBuildingDefinition);
			CatalogWidget->AddToViewport(CatalogWidgetZOrder);
		}
	}

	if (CatalogWidget)
	{
		CatalogWidget->SetCatalogContext(this, ResolveBuildingCatalogDefinition());
		CatalogWidget->SetSelectedPiece(CatalogSelectedPieceDefinition);
		CatalogWidget->SetSelectedBuilding(CatalogSelectedBuildingDefinition);
		CatalogWidget->SetVisibility(ESlateVisibility::Visible);
	}

	ApplyCatalogInputMode();
}

void UBaseBuildingPlacementComponent::HideCatalogWidget()
{
	if (CatalogWidget)
	{
		CatalogWidget->RemoveFromParent();
		CatalogWidget = nullptr;
	}

	RestoreCatalogInputMode();
}

UBaseBuildingPlacementHintWidget* UBaseBuildingPlacementComponent::EnsurePlacementHintWidget()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		return nullptr;
	}

	ResolveCatalogAssets();

	if (!PlacementHintWidget)
	{
		UClass* WidgetClass = PlacementHintWidgetClass ? PlacementHintWidgetClass.Get() : UBaseBuildingPlacementHintWidget::StaticClass();
		PlacementHintWidget = CreateWidget<UBaseBuildingPlacementHintWidget>(PlayerController, WidgetClass, TEXT("BaseBuildingPlacementHint"));
		if (PlacementHintWidget)
		{
			PlacementHintWidget->SetPlacementComponent(this);
			PlacementHintWidget->AddToViewport(PlacementHintWidgetZOrder);
		}
	}

	return PlacementHintWidget;
}

UBaseBuildingDemolishHintWidget* UBaseBuildingPlacementComponent::EnsureDemolishHintWidget()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController || !PlayerController->IsLocalPlayerController())
	{
		return nullptr;
	}

	ResolveCatalogAssets();

	if (!DemolishHintWidget)
	{
		UClass* WidgetClass = DemolishHintWidgetClass ? DemolishHintWidgetClass.Get() : UBaseBuildingDemolishHintWidget::StaticClass();
		DemolishHintWidget = CreateWidget<UBaseBuildingDemolishHintWidget>(PlayerController, WidgetClass, TEXT("BaseBuildingDemolishHint"));
		if (DemolishHintWidget)
		{
			DemolishHintWidget->AddToViewport(DemolishHintWidgetZOrder);
		}
	}

	return DemolishHintWidget;
}

void UBaseBuildingPlacementComponent::ShowPlacementHintWidget()
{
	HideDemolishHintWidget();

	UBaseBuildingPlacementHintWidget* HintWidget = EnsurePlacementHintWidget();
	if (HintWidget)
	{
		HintWidget->SetPlacementComponent(this);
		HintWidget->ClearCustomHintText();
		HintWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UBaseBuildingPlacementComponent::HidePlacementHintWidget()
{
	if (PlacementHintWidget)
	{
		PlacementHintWidget->RemoveFromParent();
		PlacementHintWidget = nullptr;
	}
}

void UBaseBuildingPlacementComponent::HideDemolishHintWidget()
{
	if (DemolishHintWidget)
	{
		DemolishHintWidget->RemoveFromParent();
		DemolishHintWidget = nullptr;
	}
}

void UBaseBuildingPlacementComponent::ApplyCatalogInputMode()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController)
	{
		return;
	}

	FInputModeGameAndUI InputMode;
	if (CatalogWidget)
	{
		InputMode.SetWidgetToFocus(CatalogWidget->TakeWidget());
	}
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->bEnableClickEvents = true;
	PlayerController->bEnableMouseOverEvents = true;
}

void UBaseBuildingPlacementComponent::RestoreCatalogInputMode()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController)
	{
		return;
	}

	if (AMyGamePlayerController* MyPlayerController = Cast<AMyGamePlayerController>(PlayerController))
	{
		if (MyPlayerController->IsBaseProductionControlPanelVisible())
		{
			MyPlayerController->ShowBaseProductionControlPanel();
			return;
		}
	}

	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = false;
	PlayerController->bEnableClickEvents = false;
	PlayerController->bEnableMouseOverEvents = false;
}

void UBaseBuildingPlacementComponent::ToggleBuildModeInput(const FInputActionValue& /*Value*/)
{
	if (bPlacementActive)
	{
		CancelPlacement();
		return;
	}

	if (CatalogWidget)
	{
		HideCatalogWidget();
		return;
	}

	ShowCatalogWidget();
}

void UBaseBuildingPlacementComponent::DemolishStructureInput(const FInputActionValue& /*Value*/)
{
	TryDestroyTargetedStructure();
}

void UBaseBuildingPlacementComponent::ToggleProductionControlInput(const FInputActionValue& /*Value*/)
{
	AMyGamePlayerController* MyPlayerController = Cast<AMyGamePlayerController>(GetOwningPlayerController());
	if (!MyPlayerController)
	{
		return;
	}

	MyPlayerController->ToggleBaseProductionControlPanel();
}

void UBaseBuildingPlacementComponent::ConfirmPlacementInput(const FInputActionValue& /*Value*/)
{
	if (CatalogWidget)
	{
		return;
	}

	ConfirmPlacement();
}

void UBaseBuildingPlacementComponent::CancelPlacementInput(const FInputActionValue& /*Value*/)
{
	CancelPlacement();
}

void UBaseBuildingPlacementComponent::RotatePlacementInput(const FInputActionValue& /*Value*/)
{
	if (!bPlacementActive)
	{
		return;
	}

	const bool bUseStairsStep =
		ActivePieceDefinition &&
		ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Stairs;
	RotatePlacement(bUseStairsStep ? 90.0f : (ActivePieceDefinition ? PieceRotationStepDegrees : RotationStepDegrees));
}

void UBaseBuildingPlacementComponent::RotatePlacementAxisInput(const FInputActionValue& Value)
{
	if (!bPlacementActive)
	{
		return;
	}

	const float AxisValue = Value.Get<float>();
	if (FMath::IsNearlyZero(AxisValue))
	{
		return;
	}

	const bool bUseStairsStep =
		ActivePieceDefinition &&
		ActivePieceDefinition->Category == EBaseBuildingPieceCategory::Stairs;
	const float RotationStep = bUseStairsStep ? 90.0f : (ActivePieceDefinition ? PieceMouseWheelRotationStepDegrees : MouseWheelRotationStepDegrees);
	RotatePlacement(AxisValue * RotationStep);
}

void UBaseBuildingPlacementComponent::SelectPieceSlot1Input(const FInputActionValue& /*Value*/)
{
	if (bPlacementActive && !CatalogWidget)
	{
		SelectBuildingPieceSlot(0);
	}
}

void UBaseBuildingPlacementComponent::SelectPieceSlot2Input(const FInputActionValue& /*Value*/)
{
	if (bPlacementActive && !CatalogWidget)
	{
		SelectBuildingPieceSlot(1);
	}
}

void UBaseBuildingPlacementComponent::SelectPieceSlot3Input(const FInputActionValue& /*Value*/)
{
	if (bPlacementActive && !CatalogWidget)
	{
		SelectBuildingPieceSlot(2);
	}
}

void UBaseBuildingPlacementComponent::ContributeResourcesInput(const FInputActionValue& /*Value*/)
{
	if ((bPlacementActive && !ActivePieceDefinition) || CatalogWidget)
	{
		return;
	}

	ContributeResourcesToNearestConstruction();
}
