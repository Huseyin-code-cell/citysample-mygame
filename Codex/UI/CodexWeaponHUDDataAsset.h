#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CodexWeaponHUDDataAsset.generated.h"

class UTexture2D;
class UWeaponDefinition;

USTRUCT(BlueprintType)
struct FCodexWeaponHUDEntry
{
	GENERATED_BODY()

	// INDEX_NONE is the unarmed/fallback entry. Other values map to WeaponInventoryComponent slot indices.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	int32 WeaponSlotIndex = INDEX_NONE;

	// Optional override. If set, this wins over slot index when the active weapon id matches.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	bool bShowAmmo = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	bool bShowReserveAmmo = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	FLinearColor IconTint = FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	FLinearColor AmmoTint = FLinearColor(0.96f, 0.94f, 0.9f, 1.0f);
};

UCLASS(BlueprintType)
class CITYSAMPLE_API UCodexWeaponHUDDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const FCodexWeaponHUDEntry& ResolveEntry(int32 WeaponSlotIndex, const UWeaponDefinition* WeaponDefinition) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon HUD")
	TArray<FCodexWeaponHUDEntry> WeaponEntries;

private:
	static const FCodexWeaponHUDEntry& EmptyEntry();
};
