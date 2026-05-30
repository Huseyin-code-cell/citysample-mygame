#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "BaseBuildingActor.generated.h"

class UBuildingDefinition;
class UBaseBuildingConstructionStatusWidget;
class UBaseStorageComponent;
class UCitySampleInteractionComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProductionRecipeDefinition;
class USceneComponent;
class UStaticMeshComponent;
class UWidgetComponent;

USTRUCT(BlueprintType, meta = (DisplayName = "Insa Kaynak Durumu"))
struct CITYSAMPLE_API FBaseBuildingConstructionResourceStatus
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Kaynak Kimligi"))
	FName ResourceId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Gerekli"))
	int32 RequiredAmount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Verilen"))
	int32 SuppliedAmount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Kalan"))
	int32 RemainingAmount = 0;
};

UCLASS(Blueprintable, meta = (DisplayName = "Us Binasi Aktoru"))
class CITYSAMPLE_API ABaseBuildingActor : public AActor
{
	GENERATED_BODY()

public:
	ABaseBuildingActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual float TakeDamage(
		float DamageAmount,
		struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator,
		AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma", meta = (DisplayName = "Us Binasini Baslat"))
	void InitializeBaseBuilding(
		UBuildingDefinition* InBuildingDefinition,
		UProductionRecipeDefinition* InDefaultRecipeOverride,
		bool bStartProduction);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Insa", meta = (DisplayName = "Insaat Olarak Baslat"))
	void InitializeAsConstruction(UBuildingDefinition* InBuildingDefinition);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Insa", meta = (DisplayName = "Eksik Kaynaklari Depodan Aktar"))
	int32 DepositConstructionResourcesFromSubsystem();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Kaynaklari Tamam Mi"))
	bool AreConstructionResourcesComplete() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Aktif Mi"))
	bool IsConstructionStateActive() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Insa", meta = (DisplayName = "Kaynak Bekliyor Mu"))
	bool IsWaitingForConstructionResources() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Ilerlemesi Al"))
	float GetConstructionProgress01() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Kaynak Durumlarini Al"))
	void GetConstructionResourceStatus(TArray<FBaseBuildingConstructionResourceStatus>& OutStatuses) const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma", meta = (DisplayName = "Us Kurma Sistemine Kaydet"))
	bool RegisterWithBaseBuildingSubsystem();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma", meta = (DisplayName = "Us Kurma Sisteminden Sil"))
	void UnregisterFromBaseBuildingSubsystem();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Varsayilan Uretimi Baslat"))
	bool StartDefaultProduction();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretimi Durdur"))
	void StopProduction();

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Bina", meta = (DisplayName = "Bina Tanimini Al"))
	UBuildingDefinition* GetBuildingDefinition() const { return BuildingDefinition; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Depo Bilesenini Al"))
	UBaseStorageComponent* GetBaseStorageComponent() const { return BaseStorageComponent; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Varsayilan Tarifi Al"))
	UProductionRecipeDefinition* GetDefaultProductionRecipe() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Saglik", meta = (DisplayName = "Guncel Saglik Al"))
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Saglik", meta = (DisplayName = "Maksimum Saglik Al"))
	float GetMaxHealth() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma", meta = (DisplayName = "Bina Durumunu Al"))
	EBaseBuildingState GetBuildingState() const { return BuildingState; }

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Saglik", meta = (DisplayName = "Bina Hasari Uygula"))
	void ApplyBuildingDamage(float DamageAmount, AActor* DamageCauser);

	void NotifyProductionStarted(const UProductionRecipeDefinition* RecipeDefinition);
	void NotifyProductionCompleted(const UProductionRecipeDefinition* RecipeDefinition);
	void NotifyProductionStopped(const UProductionRecipeDefinition* RecipeDefinition, FName StopReason);

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma", meta = (DisplayName = "Bina Durumu Degisti"))
	void K2_OnBuildingStateChanged(EBaseBuildingState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Basladi"))
	void K2_OnProductionStarted(const UProductionRecipeDefinition* RecipeDefinition);

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Tamamlandi"))
	void K2_OnProductionCompleted(const UProductionRecipeDefinition* RecipeDefinition);

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Durdu"))
	void K2_OnProductionStopped(const UProductionRecipeDefinition* RecipeDefinition, FName StopReason);

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Kaynagi Verildi"))
	void K2_OnConstructionResourcesDeposited();

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Basladi"))
	void K2_OnConstructionStarted();

	UFUNCTION(BlueprintImplementableEvent, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Tamamlandi"))
	void K2_OnConstructionCompleted();

	void SetBuildingState(EBaseBuildingState NewState);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Sahne Koku"))
	TObjectPtr<USceneComponent> SceneRootComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Bina Meshi"))
	TObjectPtr<UStaticMeshComponent> BuildingMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Etkilesim"))
	TObjectPtr<UCitySampleInteractionComponent> InteractionComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Insa Durumu Widget"))
	TObjectPtr<UWidgetComponent> ConstructionStatusWidgetComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bilesenler", meta = (DisplayName = "Depo"))
	TObjectPtr<UBaseStorageComponent> BaseStorageComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Bina Tanimi"))
	TObjectPtr<UBuildingDefinition> BuildingDefinition = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Uretim", meta = (DisplayName = "Varsayilan Tarif Ezmesi"))
	TObjectPtr<UProductionRecipeDefinition> DefaultRecipeOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "BeginPlayde Kaydet"))
	bool bRegisterOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Uretim", meta = (DisplayName = "BeginPlayde Varsayilan Uretimi Baslat"))
	bool bStartDefaultProductionOnBeginPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Hologram Overlay Material"))
	TObjectPtr<UMaterialInterface> HologramOverlayMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Kaynak Bekleme Rengi"))
	FLinearColor WaitingForResourcesColor = FLinearColor(0.0f, 0.86f, 1.0f, 0.38f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Rengi"))
	FLinearColor UnderConstructionColor = FLinearColor(0.18f, 1.0f, 0.35f, 0.45f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Insa", meta = (DisplayName = "Insa Durumu Widget Sinifi"))
	TSubclassOf<UBaseBuildingConstructionStatusWidget> ConstructionStatusWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Saglik", meta = (DisplayName = "Guncel Saglik"))
	float CurrentHealth = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Bina Durumu"))
	EBaseBuildingState BuildingState = EBaseBuildingState::Unregistered;

private:
	void BeginConstructionTimer();
	void CompleteConstruction();
	void ApplyConstructionVisual(const FLinearColor& Color);
	void ClearConstructionVisual();
	void ResolveHologramOverlayMaterial();
	void ResolveConstructionStatusWidgetClass();
	void BindConstructionStatusWidget();
	void UpdateConstructionStatusWidgetLocation();
	void UpdateConstructionStatusWidgetVisibility();
	void ConfigureStorageFromDefinition();
	void CacheOriginalBuildingMaterials();
	void RebuildConstructionMaterials(const FLinearColor& Color);
	void ApplyConstructionColorToRuntimeMaterials(const FLinearColor& Color);
	int32 GetSuppliedConstructionAmount(FName ResourceId) const;
	int32 GetRequiredConstructionAmount(FName ResourceId) const;
	void SetSuppliedConstructionAmount(FName ResourceId, int32 NewAmount);

	bool bRegisteredWithSubsystem = false;

	UPROPERTY(Transient)
	TMap<FName, int32> SuppliedConstructionResources;

	UPROPERTY(Transient)
	float ConstructionProgressSeconds = 0.0f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInterface>> OriginalBuildingMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> RuntimeHologramMaterials;

	bool bOriginalForceDisableNanite = false;
	bool bOriginalForceDisableNaniteCached = false;
};
