#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BaseStorageComponent.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "Depo Kaynak Durumu"))
struct CITYSAMPLE_API FBaseStorageResourceSnapshot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Kimligi"))
	FName ResourceId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Depo", meta = (DisplayName = "Miktar"))
	int32 Amount = 0;
};

UCLASS(ClassGroup = (BaseBuilding), BlueprintType, meta = (BlueprintSpawnableComponent, DisplayName = "Us Deposu"))
class CITYSAMPLE_API UBaseStorageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBaseStorageComponent();

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Depo", meta = (DisplayName = "Depoyu Ayarla"))
	void ConfigureStorage(int32 NewCapacity);

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Depo Aktif Mi"))
	bool IsStorageEnabled() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Depo Kapasitesi Al"))
	int32 GetCapacity() const { return Capacity; }

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Depo Doluluk Al"))
	int32 GetStoredAmount() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Bos Kapasite Al"))
	int32 GetFreeCapacity() const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Miktari Al"))
	int32 GetResourceAmountById(FName ResourceId) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Saklanabilir Mi"))
	bool CanStoreAmount(int32 Amount) const;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Tuketilebilir Mi"))
	bool CanConsumeResourceById(FName ResourceId, int32 Amount) const;

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Ekle"))
	int32 AddResourceById(FName ResourceId, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Depo", meta = (DisplayName = "Kaynak Cikar"))
	int32 RemoveResourceById(FName ResourceId, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Depo", meta = (DisplayName = "Depo Kaynaklarini Al"))
	void GetStoredResources(TArray<FBaseStorageResourceSnapshot>& OutResources) const;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Depo", meta = (AllowPrivateAccess = "true", ClampMin = "0", DisplayName = "Kapasite"))
	int32 Capacity = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Depo", meta = (AllowPrivateAccess = "true", DisplayName = "Depolanan Kaynaklar"))
	TMap<FName, int32> StoredResourcesById;
};
