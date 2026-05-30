#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MyGame/Weapon/WeaponTypes.h"
#include "WeaponInventoryComponent.generated.h"

class UWeaponDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnActiveWeaponChangedSignature,
	UWeaponDefinition*,
	OldWeapon,
	UWeaponDefinition*,
	NewWeapon,
	int32,
	NewActiveSlotIndex);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnWeaponAmmoChangedSignature,
	UWeaponDefinition*,
	Weapon,
	int32,
	CurrentMagazineAmmo,
	int32,
	ReserveAmmo);

UCLASS(ClassGroup = (Custom), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class CITYSAMPLE_API UWeaponInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponInventoryComponent();

	virtual void BeginPlay() override;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnActiveWeaponChangedSignature OnActiveWeaponChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FOnWeaponAmmoChangedSignature OnWeaponAmmoChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1", ClampMax = "6"))
	int32 NumSlots = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	bool bAutoPopulateDefaultLoadout = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TArray<TObjectPtr<UWeaponDefinition>> StartupLoadoutDefinitions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Mine")
	bool bAutoAddDefaultMineToSlot = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Mine", meta = (ClampMin = "0", ClampMax = "5"))
	int32 DefaultMineSlotIndex = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Mine")
	TSoftObjectPtr<UWeaponDefinition> DefaultMineDefinition;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TArray<FWeaponSlotRuntimeData> WeaponSlots;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	int32 ActiveSlotIndex = INDEX_NONE;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	UWeaponDefinition* GetActiveWeapon() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	EWeaponState GetActiveWeaponState() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetActiveMagazineAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetActiveReserveAmmo() const;

	UFUNCTION(BlueprintPure, Category = "Weapon")
	bool HasActiveWeapon() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool SelectSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool SelectNextWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool SelectPreviousWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void UnequipActiveWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool TryAddWeaponDefinition(
		UWeaponDefinition* WeaponDefinition,
		int32 MagazineAmmo = -1,
		int32 ReserveAmmo = -1,
		int32 PreferredSlotIndex = -1);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool ConsumeAmmoForShot();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool CanReloadActiveWeapon() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool ReloadActiveWeapon();

	UFUNCTION(BlueprintCallable, Category = "Weapon|Cheat")
	bool CheatFillActiveWeaponAmmo();

	UFUNCTION(BlueprintCallable, Category = "Weapon|Cheat")
	bool CheatFillAllWeaponAmmo();

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWeaponDefinition>> RuntimeFallbackDefinitions;

	void InitializeSlots();
	void PopulateStartupLoadout();
	void SetActiveSlotIndex(int32 NewActiveSlotIndex);
	void BroadcastAmmoChanged(const FWeaponSlotRuntimeData& SlotData) const;
	int32 FindFirstEmptySlot() const;
	int32 FindWeaponSlotById(FName WeaponId) const;
	int32 FindNextOccupiedSlot(int32 StartingIndex, bool bForward) const;
	bool IsValidSlotIndex(int32 SlotIndex) const;
	bool SlotHasWeapon(int32 SlotIndex) const;
	bool HasAnyWeaponInInventory() const;
	void CreateFallbackLoadout();
	UWeaponDefinition* CreateFallbackPistolDefinition();
	UWeaponDefinition* CreateFallbackRifleDefinition();
	UWeaponDefinition* CreateFallbackLauncherDefinition();
	UWeaponDefinition* CreateFallbackMineDefinition();
	void EnsureDefaultMineSlot();
};
