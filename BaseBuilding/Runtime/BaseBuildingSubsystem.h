#pragma once

#include "CoreMinimal.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "BaseBuildingSubsystem.generated.h"

class ABaseBuildingActor;
class UProductionRecipeDefinition;
class UResourceDefinition;
class UBaseStorageComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogBaseBuilding, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBaseResourceAmountChangedSignature, FName, ResourceId, int32, NewAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FBaseProductionResourceCompletedSignature, FName, RecipeId, FName, ResourceId, int32, Amount);

USTRUCT(BlueprintType, meta = (DisplayName = "Uretim Debug Ozeti"))
struct CITYSAMPLE_API FBaseProductionDebugSnapshot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Bina Kimligi"))
	FName BuildingId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Tarif Kimligi"))
	FName RecipeId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Ilerleme"))
	float Progress01 = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Aktif"))
	bool bActive = false;
};

UCLASS(meta = (DisplayName = "Us Kurma Sistemi"))
class CITYSAMPLE_API UBaseBuildingSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma", meta = (DisplayName = "Binayi Kaydet"))
	bool RegisterBuilding(ABaseBuildingActor* BuildingActor);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma", meta = (DisplayName = "Bina Kaydini Sil"))
	void UnregisterBuilding(ABaseBuildingActor* BuildingActor);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Ekle"))
	bool AddResource(UResourceDefinition* ResourceDefinition, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kimlikle Kaynak Ekle"))
	bool AddResourceById(FName ResourceId, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Tuket"))
	bool ConsumeResource(UResourceDefinition* ResourceDefinition, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kimlikle Kaynak Tuket"))
	bool ConsumeResourceById(FName ResourceId, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Miktari Al"))
	int32 GetResourceAmount(UResourceDefinition* ResourceDefinition) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kimlikle Kaynak Miktari Al"))
	int32 GetResourceAmountById(FName ResourceId) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Durumlarini Al"))
	void GetResourceSnapshots(TArray<FBaseResourceSnapshot>& OutSnapshots) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynaklar Yeterli Mi"))
	bool CanAffordResources(const TArray<FBaseResourceAmount>& ResourceCosts) const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretimi Baslat"))
	bool StartProduction(
		ABaseBuildingActor* BuildingActor,
		UProductionRecipeDefinition* RecipeDefinition,
		bool bLoopRecipe = true);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretimi Durdur"))
	void StopProduction(ABaseBuildingActor* BuildingActor, FName StopReason);

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Aktif Mi"))
	bool IsProductionActive(ABaseBuildingActor* BuildingActor) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Ilerlemesi Al"))
	float GetProductionProgress01(ABaseBuildingActor* BuildingActor) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Debug Ozeti Al"))
	bool GetProductionDebugSnapshot(
		ABaseBuildingActor* BuildingActor,
		FBaseProductionDebugSnapshot& OutSnapshot) const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Debug", meta = (DisplayName = "Debug Durumunu Dok"))
	void DumpDebugState() const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Debug", meta = (DisplayName = "Tum Varsayilan Uretimleri Baslat"))
	int32 DebugStartAllDefaultProduction();

	UPROPERTY(BlueprintAssignable, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Miktari Degisti"))
	FBaseResourceAmountChangedSignature OnResourceAmountChanged;

	UPROPERTY(BlueprintAssignable, Category = "Us Kurma|Uretim", meta = (DisplayName = "Uretim Ciktisi Tamamlandi"))
	FBaseProductionResourceCompletedSignature OnProductionResourceCompleted;

private:
	struct FBaseProductionRuntimeState
	{
		TWeakObjectPtr<ABaseBuildingActor> BuildingActor;
		TWeakObjectPtr<UProductionRecipeDefinition> RecipeDefinition;
		float ProgressSeconds = 0.0f;
		bool bLoopRecipe = true;
		bool bActive = false;
		bool bWaitingForOutputStorage = false;
	};

	bool ShouldRunForWorld() const;
	bool CanBuildingRunRecipe(const ABaseBuildingActor* BuildingActor, const UProductionRecipeDefinition* RecipeDefinition) const;
	bool HasStorageNetwork() const;
	int32 GetStorageFreeCapacity() const;
	int32 GetStorageResourceAmountById(FName ResourceId) const;
	int32 AddResourceToStorageById(FName ResourceId, int32 Amount);
	int32 ConsumeResourceFromStorageById(FName ResourceId, int32 Amount);
	bool CanAffordResourceMap(const TMap<FName, int32>& RequiredAmountsById) const;
	bool TryConsumeResourceAmounts(const TArray<FBaseResourceAmount>& ResourceCosts);
	bool TryConsumeResourceMap(const TMap<FName, int32>& RequiredAmountsById);
	bool TryConsumeProductionStartCosts(const ABaseBuildingActor* BuildingActor, const UProductionRecipeDefinition* RecipeDefinition);
	bool TryConsumeRecipeInputs(const UProductionRecipeDefinition* RecipeDefinition);
	bool CanStoreResourceMap(const TMap<FName, int32>& CandidateAmountsById) const;
	bool CanStoreResourceAmounts(const TArray<FBaseResourceAmount>& ResourceAmounts) const;
	bool CanStoreRecipeOutputs(const UProductionRecipeDefinition* RecipeDefinition) const;
	bool AddResourceMap(const TMap<FName, int32>& AddedAmountsById);
	bool AddResourceAmounts(const TArray<FBaseResourceAmount>& ResourceAmounts);
	bool AddRecipeOutputs(const UProductionRecipeDefinition* RecipeDefinition);
	float ResolveProductionDurationSeconds(const ABaseBuildingActor* BuildingActor, const UProductionRecipeDefinition* RecipeDefinition) const;
	void CompleteProduction(FObjectKey BuildingKey, FBaseProductionRuntimeState& RuntimeState);
	void RemoveInvalidRuntimeState();
	FName ResolveResourceId(const UResourceDefinition* ResourceDefinition) const;
	void BroadcastResourceAmountChanged(FName ResourceId);
	void BroadcastProductionOutputsCompleted(const UProductionRecipeDefinition* RecipeDefinition);
	void TryStartRegisteredDefaultProductions();

private:
	TMap<FName, int32> ResourceAmountsById;
	TMap<FObjectKey, TWeakObjectPtr<ABaseBuildingActor>> RegisteredBuildings;
	TMap<FObjectKey, FBaseProductionRuntimeState> ProductionStates;
	bool bAutoStartDefaultProductionsInProgress = false;
};
