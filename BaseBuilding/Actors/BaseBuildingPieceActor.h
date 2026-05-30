#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyGame/BaseBuilding/Actors/BaseBuildingActor.h"
#include "MyGame/BaseBuilding/Data/BuildingPieceDefinition.h"
#include "BaseBuildingPieceActor.generated.h"

class UBaseBuildingConstructionStatusWidget;
class UBuildingPieceDefinition;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;
class UWidgetComponent;

UCLASS(Blueprintable, meta = (DisplayName = "Yapi Parcasi Aktoru"))
class CITYSAMPLE_API ABaseBuildingPieceActor : public AActor
{
	GENERATED_BODY()

public:
	ABaseBuildingPieceActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi", meta = (DisplayName = "Yapi Parcasini Baslat"))
	void InitializePiece(UBuildingPieceDefinition* InPieceDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insaat Olarak Baslat"))
	void InitializeAsConstruction(UBuildingPieceDefinition* InPieceDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Eksik Kaynaklari Depodan Aktar"))
	int32 DepositConstructionResourcesFromSubsystem();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Kaynaklari Tamam Mi"))
	bool AreConstructionResourcesComplete() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Aktif Mi"))
	bool IsConstructionStateActive() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Kaynak Bekliyor Mu"))
	bool IsWaitingForConstructionResources() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Ilerlemesi Al"))
	float GetConstructionProgress01() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Kaynak Durumlarini Al"))
	void GetConstructionResourceStatus(TArray<FBaseBuildingConstructionResourceStatus>& OutStatuses) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi", meta = (DisplayName = "Yapi Parcasi Tanimini Al"))
	UBuildingPieceDefinition* GetPieceDefinition() const { return PieceDefinition; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Saglik", meta = (DisplayName = "Guncel Saglik Al"))
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Saglik", meta = (DisplayName = "Maksimum Saglik Al"))
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi", meta = (DisplayName = "Parca Durumunu Al"))
	EBaseBuildingState GetPieceState() const { return PieceState; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi", meta = (DisplayName = "Parca Kategorisini Al"))
	EBaseBuildingPieceCategory GetPieceCategory() const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Hucresi Ata"))
	void SetGridCell(const FVector& InGridOriginLocation, int32 InGridX, int32 InGridY, float InGridYawDegrees, float InGridSize, int32 InGridLevel = 0, float InGridLevelHeight = 240.0f);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Hucresini Temizle"))
	void ClearGridCell();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Gridini Ata"))
	void SetStairExitGridAnchor(const FVector& InGridOriginLocation, int32 InGridX, int32 InGridY, int32 InGridLevel, float InGridYawDegrees, float InGridSize, float InGridLevelHeight);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Gridini Temizle"))
	void ClearStairExitGridAnchor();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Hucresi Var Mi"))
	bool HasGridCell() const { return bHasGridCell; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Gridi Var Mi"))
	bool HasStairExitGridAnchor() const { return bHasStairExitGridAnchor; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Koku Konumunu Al"))
	FVector GetGridOriginLocation() const { return GridOriginLocation; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid X Al"))
	int32 GetGridX() const { return GridX; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Y Al"))
	int32 GetGridY() const { return GridY; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Yaw Al"))
	float GetGridYawDegrees() const { return GridYawDegrees; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Boyutunu Al"))
	float GetGridSize() const { return GridSize; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Katini Al"))
	int32 GetGridLevel() const { return GridLevel; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Kat Yuksekligini Al"))
	float GetGridLevelHeight() const { return GridLevelHeight; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Koku Konumunu Al"))
	FVector GetStairExitGridOriginLocation() const { return StairExitGridOriginLocation; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid X Al"))
	int32 GetStairExitGridX() const { return StairExitGridX; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Y Al"))
	int32 GetStairExitGridY() const { return StairExitGridY; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Katini Al"))
	int32 GetStairExitGridLevel() const { return StairExitGridLevel; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Yaw Al"))
	float GetStairExitGridYawDegrees() const { return StairExitGridYawDegrees; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Boyutunu Al"))
	float GetStairExitGridSize() const { return StairExitGridSize; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Kat Yuksekligini Al"))
	float GetStairExitGridLevelHeight() const { return StairExitGridLevelHeight; }

	UStaticMeshComponent* GetPieceMeshComponent() const { return PieceMeshComponent; }

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Yapi", meta = (DisplayName = "Parca Durumu Degisti"))
	void K2_OnPieceStateChanged(EBaseBuildingState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Kaynagi Verildi"))
	void K2_OnConstructionResourcesDeposited();

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Basladi"))
	void K2_OnConstructionStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Tamamlandi"))
	void K2_OnConstructionCompleted();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Sahne Koku"))
	TObjectPtr<USceneComponent> SceneRootComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Parca Meshi"))
	TObjectPtr<UStaticMeshComponent> PieceMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Insa Durumu Widget"))
	TObjectPtr<UWidgetComponent> ConstructionStatusWidgetComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi", meta = (DisplayName = "Yapi Parcasi Tanimi"))
	TObjectPtr<UBuildingPieceDefinition> PieceDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Hologram Overlay Material"))
	TObjectPtr<UMaterialInterface> HologramOverlayMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Kaynak Bekleme Rengi"))
	FLinearColor WaitingForResourcesColor = FLinearColor(0.0f, 0.86f, 1.0f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Rengi"))
	FLinearColor UnderConstructionColor = FLinearColor(0.18f, 1.0f, 0.35f, 0.45f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Insa", meta = (DisplayName = "Insa Durumu Widget Sinifi"))
	TSubclassOf<UBaseBuildingConstructionStatusWidget> ConstructionStatusWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Saglik", meta = (DisplayName = "Guncel Saglik"))
	float CurrentHealth = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi", meta = (DisplayName = "Parca Durumu"))
	EBaseBuildingState PieceState = EBaseBuildingState::Unregistered;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Hucresi Var"))
	bool bHasGridCell = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Koku Konumu"))
	FVector GridOriginLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid X"))
	int32 GridX = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Y"))
	int32 GridY = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Yaw"))
	float GridYawDegrees = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Boyutu"))
	float GridSize = 400.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Kati"))
	int32 GridLevel = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Grid Kat Yuksekligi"))
	float GridLevelHeight = 240.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Gridi Var"))
	bool bHasStairExitGridAnchor = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Koku Konumu"))
	FVector StairExitGridOriginLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid X"))
	int32 StairExitGridX = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Y"))
	int32 StairExitGridY = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Kati"))
	int32 StairExitGridLevel = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Yaw"))
	float StairExitGridYawDegrees = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Grid Boyutu"))
	float StairExitGridSize = 400.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Grid", meta = (DisplayName = "Merdiven Ust Cikis Kat Yuksekligi"))
	float StairExitGridLevelHeight = 240.0f;

private:
	void SetPieceState(EBaseBuildingState NewState);
	void BeginConstructionTimer();
	void CompleteConstruction();
	void ApplyConstructionVisual(const FLinearColor& Color);
	void ClearConstructionVisual();
	void ResolveHologramOverlayMaterial();
	void ResolveConstructionStatusWidgetClass();
	void BindConstructionStatusWidget();
	void UpdateConstructionStatusWidgetLocation();
	void UpdateConstructionStatusWidgetVisibility();
	void CacheOriginalPieceMaterials();
	void RebuildConstructionMaterials(const FLinearColor& Color);
	void ApplyConstructionColorToRuntimeMaterials(const FLinearColor& Color);
	int32 GetSuppliedConstructionAmount(FName ResourceId) const;
	int32 GetRequiredConstructionAmount(FName ResourceId) const;
	void SetSuppliedConstructionAmount(FName ResourceId, int32 NewAmount);

	UPROPERTY(Transient)
	TMap<FName, int32> SuppliedConstructionResources;

	UPROPERTY(Transient)
	float ConstructionProgressSeconds = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> OriginalPieceMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RuntimeHologramMaterials;

	bool bOriginalForceDisableNanite = false;
	bool bOriginalForceDisableNaniteCached = false;
};
