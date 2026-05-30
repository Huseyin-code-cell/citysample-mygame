#pragma once

#include "CoreMinimal.h"
#include "CheatAliasTypes.generated.h"

UENUM(BlueprintType)
enum class ECheatAliasAction : uint8
{
	None UMETA(DisplayName = "Yok (None)"),

	DroneOlustur UMETA(DisplayName = "Drone Oluştur (Spawn Drone)"),
	DronelariYokEt UMETA(DisplayName = "Droneları Yok Et (Destroy Drones)"),

	YildizSeviyesi1 UMETA(DisplayName = "Yıldız Seviyesini 1 Yap (Set Wanted 1)"),
	YildizSeviyesi2 UMETA(DisplayName = "Yıldız Seviyesini 2 Yap (Set Wanted 2)"),
	YildizSeviyesi3 UMETA(DisplayName = "Yıldız Seviyesini 3 Yap (Set Wanted 3)"),
	YildizSeviyesi4 UMETA(DisplayName = "Yıldız Seviyesini 4 Yap (Set Wanted 4)"),
	YildizSeviyesi5 UMETA(DisplayName = "Yıldız Seviyesini 5 Yap (Set Wanted 5)"),
	YildiziTemizle UMETA(DisplayName = "Yıldızları Temizle (Clear Wanted)"),

	CaniDoldur UMETA(DisplayName = "Canı Doldur (Heal Player Full)"),
	OyuncuyaOnHasarVer UMETA(DisplayName = "Oyuncuya 10 Hasar Ver (Damage Player 10)"),

	AktifSilahSarjorDoldur UMETA(DisplayName = "Aktif Silah Şarjörünü Doldur (Reload Current Weapon)"),
	AktifSilahMermisiniDoldur UMETA(DisplayName = "Aktif Silah Mermisini Doldur (Full Ammo Current Weapon)"),
	TumSilahMermileriniDoldur UMETA(DisplayName = "Tüm Silah Mermilerini Doldur (Full Ammo All Weapons)")
};

USTRUCT(BlueprintType)
struct CITYSAMPLE_API FCheatAliasEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	FString Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cheat Alias")
	ECheatAliasAction Action = ECheatAliasAction::None;
};
