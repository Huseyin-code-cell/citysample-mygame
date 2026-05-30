#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputActionValue.h"
#include "BaseBuildingPlacementComponent.generated.h"

class ABaseBuildingActor;
class ABaseBuildingPieceActor;
class ABaseBuildingPreviewActor;
class APlayerController;
class UBaseBuildingCatalogWidget;
class UBaseBuildingDemolishHintWidget;
class UBaseBuildingPlacementHintWidget;
class UBuildingCatalogDefinition;
class UBuildingDefinition;
class UBuildingPieceDefinition;
class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class UMaterialInterface;
class UStaticMesh;
struct FBaseBuildingSnapSocket;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "Us Kurma Yerlestirme Bileseni"))
class CITYSAMPLE_API UBaseBuildingPlacementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBaseBuildingPlacementComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void BindInput(UEnhancedInputComponent* EnhancedInputComponent);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Yerlestirmeyi Baslat"))
	bool StartPlacement(UBuildingDefinition* InBuildingDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Yerlestirmeyi Iptal Et"))
	void CancelPlacement();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Yerlestirmeyi Onayla"))
	bool ConfirmPlacement();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Onizlemeyi Dondur"))
	void RotatePlacement(float Degrees);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalogdan Bina Sec"))
	bool SelectCatalogBuilding(UBuildingDefinition* InBuildingDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalogdan Yapi Parcasi Sec"))
	bool SelectCatalogPiece(UBuildingPieceDefinition* InPieceDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalog Secimini Yerlestir"))
	bool StartPlacementFromCatalog(UBuildingDefinition* InBuildingDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalog Yapi Parcasini Yerlestir"))
	bool StartPiecePlacementFromCatalog(UBuildingPieceDefinition* InPieceDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi", meta = (DisplayName = "Yapi Parcasi Yerlestirmeyi Baslat"))
	bool StartPiecePlacement(UBuildingPieceDefinition* InPieceDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Kaynak Aktar"))
	int32 ContributeResourcesToNearestConstruction();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yerlestirme", meta = (DisplayName = "Yerlestirme Aktif Mi"))
	bool IsPlacementActive() const { return bPlacementActive; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalog Acik Mi"))
	bool IsCatalogWidgetOpen() const { return CatalogWidget != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Aktif Bina Tanimini Al"))
	UBuildingDefinition* GetActiveBuildingDefinition() const { return ActiveBuildingDefinition; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalog Secili Bina Tanimini Al"))
	UBuildingDefinition* GetCatalogSelectedBuildingDefinition() const { return CatalogSelectedBuildingDefinition; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Aktif Yapi Parcasi Tanimini Al"))
	UBuildingPieceDefinition* GetActiveBuildingPieceDefinition() const { return ActivePieceDefinition; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Katalog", meta = (DisplayName = "Katalog Secili Yapi Parcasi Tanimini Al"))
	UBuildingPieceDefinition* GetCatalogSelectedBuildingPieceDefinition() const { return CatalogSelectedPieceDefinition; }

private:
	void ResolveInputAssets();
	void ResolvePreviewMaterial();
	void ResolveCatalogAssets();
	void AddGlobalInputContexts();
	void RemoveGlobalInputContexts();
	void AddPlacementInputContext();
	void RemovePlacementInputContext();
	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem() const;
	APlayerController* GetOwningPlayerController() const;
	UBuildingCatalogDefinition* ResolveBuildingCatalogDefinition();
	UBuildingDefinition* ResolveDefaultBuildingDefinition();
	UBuildingPieceDefinition* ResolveDefaultBuildingPieceDefinition();
	UBuildingPieceDefinition* ResolveBuildingPieceSlotDefinition(int32 SlotIndex);
	UStaticMesh* ResolvePreviewMesh(const UBuildingDefinition* BuildingDefinition) const;
	UStaticMesh* ResolvePreviewMesh(const UBuildingPieceDefinition* PieceDefinition) const;
	FVector GetActivePlacementScale() const;
	bool SelectBuildingPieceSlot(int32 SlotIndex);
	bool UpdatePlacementPreview();
	bool ResolvePlacementTransform(FTransform& OutTransform, FHitResult& OutGroundHit, const AActor*& OutSnapTargetActor) const;
	bool ResolvePiecePlacementTransform(FTransform& OutTransform, FHitResult& OutGroundHit, const AActor*& OutSnapTargetActor) const;
	bool ResolveFoundationGridPlacementTransform(FTransform& OutTransform, const FHitResult& PlacementHit, const AActor*& OutSnapTargetActor) const;
	bool ResolveWallEdgePlacementTransform(FTransform& OutTransform, const FHitResult& PlacementHit, const AActor*& OutSnapTargetActor) const;
	bool ResolveStairsPlacementTransform(FTransform& OutTransform, const FHitResult& PlacementHit, const AActor*& OutSnapTargetActor) const;
	bool ResolveSocketPlacementTransform(FTransform& OutTransform, const FHitResult& PlacementHit, const AActor*& OutSnapTargetActor) const;
	bool BuildPlacementFromSocketPair(
		const FBaseBuildingSnapSocket& SourceSocket,
		const FTransform& TargetSocketWorldTransform,
		const FBaseBuildingSnapSocket& TargetSocket,
		FTransform& OutTransform) const;
	FTransform MakeSocketWorldTransform(const FTransform& PieceTransform, const FBaseBuildingSnapSocket& Socket) const;
	bool AreSnapSocketsCompatible(const FBaseBuildingSnapSocket& SourceSocket, const FBaseBuildingSnapSocket& TargetSocket) const;
	bool IsPlacementAreaClear(
		const FTransform& PlacementTransform,
		const FHitResult& GroundHit,
		const UStaticMesh* PreviewMesh,
		const AActor* ExtraIgnoredActor = nullptr) const;
	bool IsStairsPlacementAreaClear(
		const FTransform& PlacementTransform,
		const FHitResult& GroundHit,
		const UStaticMesh* PreviewMesh,
		const AActor* ExtraIgnoredActor = nullptr) const;
	bool IsFoundationPlacementCellOccupied(const FTransform& PlacementTransform) const;
	bool IsFoundationGridCellOccupied(
		const FVector& GridOriginLocation,
		int32 GridX,
		int32 GridY,
		float GridYawDegrees,
		float GridSize,
		const FVector& QueryLocation,
		int32 GridLevel = 0) const;
	bool IsStairsGridCellOccupied(
		const FVector& GridOriginLocation,
		int32 GridX,
		int32 GridY,
		int32 GridLevel,
		float GridYawDegrees,
		float GridSize,
		const FVector& QueryLocation) const;
	bool IsStairsAccessBlockedByWall(
		const FVector& LowerEntryAnchorLocation,
		const FVector& UpperExitAnchorLocation,
		float BlockingWallYawDegrees,
		float GridSize) const;
	bool IsStairsWallAnchorBlocked(
		const FVector& AnchorLocation,
		float BlockingWallYawDegrees,
		float GridSize) const;
	bool IsStairsFootprintBlockedByWall(
		const FVector& GridOriginLocation,
		int32 BaseGridX,
		int32 BaseGridY,
		int32 BaseGridLevel,
		int32 ExitGridX,
		int32 ExitGridY,
		int32 ExitGridLevel,
		int32 ForwardX,
		int32 ForwardY,
		int32 FootprintLengthCells,
		int32 FootprintWidthCells,
		float GridYawDegrees,
		float GridSize,
		float GridLevelHeight,
		float FoundationTopOffsetZ) const;
	bool IsWallPlacementBlockedByStairs(const FTransform& PlacementTransform, const UStaticMesh* PreviewMesh) const;
	bool FindTargetedStructure(FHitResult& OutHit) const;
	FText GetTargetedStructureDisplayName(const AActor* TargetActor) const;
	void UpdateDestroyHintWidget();
	bool TryDestroyTargetedStructure();
	void LogStairsPlacementDebugMessage(const FString& Message, bool bForce = false) const;
	bool IsWallEdgeOccupied(const FTransform& PlacementTransform, const FVector& EdgeAnchorWorldLocation) const;
	void SetPendingFoundationGridCell(
		const FVector& GridOriginLocation,
		int32 GridX,
		int32 GridY,
		float GridYawDegrees,
		float GridSize,
		int32 GridLevel = 0,
		float GridLevelHeight = 240.0f) const;
	void ClearPendingFoundationGridCell() const;
	void SetPendingStairsGridPlacement(
		const FVector& GridOriginLocation,
		int32 BaseGridX,
		int32 BaseGridY,
		int32 BaseGridLevel,
		int32 ExitGridX,
		int32 ExitGridY,
		int32 ExitGridLevel,
		int32 ForwardX,
		int32 ForwardY,
		int32 FootprintLengthCells,
		int32 FootprintWidthCells,
		float GridYawDegrees,
		float GridSize,
		float GridLevelHeight) const;
	void ClearPendingStairsGridPlacement() const;
	void DrawPlacementTraceDebug(const FHitResult& TraceHit, bool bHasPlacementTrace, bool bIsValidPlacement) const;
	void DrawStairsPlacementDebug(bool bIsValidPlacement) const;
	void UpdatePreviewVisual(bool bHasTrace, bool bIsValid);
	void DestroyPreviewActor();
	UBaseBuildingPlacementHintWidget* EnsurePlacementHintWidget();
	UBaseBuildingDemolishHintWidget* EnsureDemolishHintWidget();
	void ShowCatalogWidget();
	void HideCatalogWidget();
	void ShowPlacementHintWidget();
	void HidePlacementHintWidget();
	void HideDemolishHintWidget();
	void ApplyCatalogInputMode();
	void RestoreCatalogInputMode();
	void ToggleBuildModeInput(const FInputActionValue& Value);
	void DemolishStructureInput(const FInputActionValue& Value);
	void ToggleProductionControlInput(const FInputActionValue& Value);
	void ConfirmPlacementInput(const FInputActionValue& Value);
	void CancelPlacementInput(const FInputActionValue& Value);
	void RotatePlacementInput(const FInputActionValue& Value);
	void RotatePlacementAxisInput(const FInputActionValue& Value);
	void SelectPieceSlot1Input(const FInputActionValue& Value);
	void SelectPieceSlot2Input(const FInputActionValue& Value);
	void SelectPieceSlot3Input(const FInputActionValue& Value);
	void ContributeResourcesInput(const FInputActionValue& Value);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> GlobalInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> PlacementInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> InteractionInputMappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ToggleBuildModeAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> DemolishStructureAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ProductionControlAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ConfirmPlacementAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> CancelPlacementAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> RotatePlacementAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> RotatePlacementAxisAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> SelectPieceSlot1Action = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> SelectPieceSlot2Action = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> SelectPieceSlot3Action = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Input", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> ContributeResourcesAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBuildingDefinition> DefaultBuildingDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Katalog", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBuildingCatalogDefinition> BuildingCatalogDefinition = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Katalog", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UBaseBuildingCatalogWidget> CatalogWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Katalog", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 CatalogWidgetZOrder = 85;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UBaseBuildingPlacementHintWidget> PlacementHintWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 PlacementHintWidgetZOrder = 84;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yikim", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UBaseBuildingDemolishHintWidget> DemolishHintWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yikim", meta = (AllowPrivateAccess = "true", ClampMin = "0"))
	int32 DemolishHintWidgetZOrder = 86;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	TSubclassOf<ABaseBuildingPreviewActor> PreviewActorClass;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> HologramOverlayMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true", ClampMin = "100.0", ForceUnits = "cm"))
	float PlacementTraceDistance = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", DisplayName = "Yerlestirme Trace Ciz"))
	bool bDrawPlacementTraceDebug = true;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "s", DisplayName = "Trace Cizgi Suresi"))
	float PlacementTraceDebugDuration = 0.03f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", DisplayName = "Trace Cizgi Kalinligi"))
	float PlacementTraceDebugThickness = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Debug", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "cm", DisplayName = "Trace Hit Isaret Boyutu"))
	float PlacementTraceDebugHitRadius = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true", ClampMin = "100.0", ForceUnits = "cm"))
	float MaxPlacementDistanceFromPlayer = 700.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float MinGroundNormalZ = 0.72f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	float RotationStepDegrees = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	float MouseWheelRotationStepDegrees = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true"))
	float PieceRotationStepDegrees = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true"))
	float PieceMouseWheelRotationStepDegrees = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", DisplayName = "Snap Soketlerini Kullan"))
	bool bUseSnapSockets = true;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "50.0", ForceUnits = "cm"))
	float SnapSocketSearchRadius = 420.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "25.0", ForceUnits = "cm"))
	float SnapSocketMaxDistance = 320.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "0.1", DisplayName = "Duvar Kenar Miknatis Carpani"))
	float WallEdgeMagnetDistanceScale = 0.72f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "10.0", ForceUnits = "cm"))
	float FoundationEdgeSnapBand = 55.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ForceUnits = "cm"))
	float FoundationEdgeSnapAlongTolerance = 24.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", ClampMin = "50.0", ForceUnits = "cm"))
	float StructureBulkContributionRadius = 900.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true", ClampMin = "50.0", ForceUnits = "cm"))
	float ResourceContributionRadius = 260.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yapi", meta = (AllowPrivateAccess = "true", DisplayName = "Yapi Parcasi Onaydan Sonra Elde Kalsin"))
	bool bKeepPiecePlacementAfterConfirm = true;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	int32 GlobalInputPriority = 180;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	int32 PlacementInputPriority = 420;

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	FLinearColor NeutralPreviewColor = FLinearColor(0.0f, 0.86f, 1.0f, 0.35f);

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	FLinearColor ValidPreviewColor = FLinearColor(0.05f, 1.0f, 0.28f, 0.42f);

	UPROPERTY(EditDefaultsOnly, Category = "Us Kurma|Yerlestirme", meta = (AllowPrivateAccess = "true"))
	FLinearColor InvalidPreviewColor = FLinearColor(1.0f, 0.08f, 0.04f, 0.46f);

	UPROPERTY(Transient)
	TObjectPtr<ABaseBuildingPreviewActor> PreviewActor = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBaseBuildingCatalogWidget> CatalogWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBaseBuildingPlacementHintWidget> PlacementHintWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBaseBuildingDemolishHintWidget> DemolishHintWidget = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingDefinition> ActiveBuildingDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingPieceDefinition> ActivePieceDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingDefinition> CatalogSelectedBuildingDefinition = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBuildingPieceDefinition> CatalogSelectedPieceDefinition = nullptr;

	FTransform LastValidPlacementTransform = FTransform::Identity;
	float CurrentYawDegrees = 0.0f;
	bool bPlacementActive = false;
	bool bLastPlacementValid = false;
	bool bGlobalInputContextsApplied = false;
	bool bPlacementInputContextApplied = false;
	mutable bool bLastPlacementHasFoundationGridCell = false;
	mutable FVector LastPlacementGridOriginLocation = FVector::ZeroVector;
	mutable int32 LastPlacementGridX = 0;
	mutable int32 LastPlacementGridY = 0;
	mutable int32 LastPlacementGridLevel = 0;
	mutable float LastPlacementGridYawDegrees = 0.0f;
	mutable float LastPlacementGridSize = 400.0f;
	mutable float LastPlacementGridLevelHeight = 240.0f;
	mutable bool bLastPlacementHasStairsGridPlacement = false;
	mutable FVector LastStairsGridOriginLocation = FVector::ZeroVector;
	mutable int32 LastStairsBaseGridX = 0;
	mutable int32 LastStairsBaseGridY = 0;
	mutable int32 LastStairsBaseGridLevel = 0;
	mutable int32 LastStairsExitGridX = 0;
	mutable int32 LastStairsExitGridY = 0;
	mutable int32 LastStairsExitGridLevel = 1;
	mutable int32 LastStairsForwardX = 1;
	mutable int32 LastStairsForwardY = 0;
	mutable int32 LastStairsFootprintLengthCells = 2;
	mutable int32 LastStairsFootprintWidthCells = 1;
	mutable float LastStairsGridYawDegrees = 0.0f;
	mutable float LastStairsGridSize = 400.0f;
	mutable float LastStairsGridLevelHeight = 240.0f;
	mutable FString LastStairsPlacementDebugMessage;
	mutable double LastStairsPlacementDebugTimeSeconds = 0.0;
};
