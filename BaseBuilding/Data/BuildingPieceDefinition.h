#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyGame/BaseBuilding/Types/BaseBuildingTypes.h"
#include "BuildingPieceDefinition.generated.h"

class ABaseBuildingPieceActor;
class UStaticMesh;

UENUM(BlueprintType)
enum class EBaseBuildingPieceCategory : uint8
{
	Foundation UMETA(DisplayName = "Zemin"),
	Wall UMETA(DisplayName = "Duvar"),
	Roof UMETA(DisplayName = "Cati"),
	Door UMETA(DisplayName = "Kapi"),
	Stairs UMETA(DisplayName = "Merdiven")
};

UENUM(BlueprintType)
enum class EBaseBuildingPieceSnapRule : uint8
{
	GroundGrid UMETA(DisplayName = "Zemin Grid"),
	FoundationEdge UMETA(DisplayName = "Zemin Kenari"),
	PieceTop UMETA(DisplayName = "Parca Ustu"),
	FreeGround UMETA(DisplayName = "Serbest Zemin")
};

UENUM(BlueprintType)
enum class EBaseBuildingSnapSocketType : uint8
{
	FoundationEdge UMETA(DisplayName = "Zemin Kenari"),
	FoundationTop UMETA(DisplayName = "Zemin Ustu"),
	WallBottom UMETA(DisplayName = "Duvar Alti"),
	WallSide UMETA(DisplayName = "Duvar Yani"),
	WallTop UMETA(DisplayName = "Duvar Ustu"),
	RoofBottom UMETA(DisplayName = "Cati Alti")
};

USTRUCT(BlueprintType, meta = (DisplayName = "Yapi Snap Soketi"))
struct CITYSAMPLE_API FBaseBuildingSnapSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Soket Kimligi"))
	FName SocketId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Soket Tipi"))
	EBaseBuildingSnapSocketType SocketType = EBaseBuildingSnapSocketType::FoundationEdge;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Yerel Transform"))
	FTransform RelativeTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Kaynak Soket Olabilir"))
	bool bCanBeSource = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Hedef Soket Olabilir"))
	bool bCanBeTarget = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma|Yapi|Snap", meta = (DisplayName = "Uyumlu Hedef Tipleri"))
	TArray<EBaseBuildingSnapSocketType> CompatibleTargetTypes;
};

UCLASS(BlueprintType, meta = (DisplayName = "Yapi Parcasi Tanimi"))
class CITYSAMPLE_API UBuildingPieceDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	UFUNCTION(BlueprintPure, Category = "Us Kurma|Yapi", meta = (DisplayName = "Parca Kimligi Al"))
	FName GetPieceId() const;

	void BuildDefaultSnapSockets(TArray<FBaseBuildingSnapSocket>& OutSockets) const;
	void GetEffectiveSnapSockets(TArray<FBaseBuildingSnapSocket>& OutSockets) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi", meta = (DisplayName = "Parca Kimligi"))
	FName PieceId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi", meta = (DisplayName = "Gorunen Ad"))
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi", meta = (DisplayName = "Kategori"))
	EBaseBuildingPieceCategory Category = EBaseBuildingPieceCategory::Foundation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Spawn", meta = (DisplayName = "Yapi Parcasi Actor Sinifi"))
	TSubclassOf<ABaseBuildingPieceActor> PieceActorClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Yerlestirme", meta = (DisplayName = "Onizleme Meshi"))
	TSoftObjectPtr<UStaticMesh> PreviewMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Yerlestirme", meta = (DisplayName = "Parca Olcegi"))
	FVector PieceScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Yerlestirme", meta = (DisplayName = "Snap Kurali"))
	EBaseBuildingPieceSnapRule SnapRule = EBaseBuildingPieceSnapRule::GroundGrid;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Yerlestirme", meta = (ClampMin = "25.0", ForceUnits = "cm", DisplayName = "Grid Boyutu"))
	float GridSize = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Yerlestirme", meta = (ClampMin = "50.0", ForceUnits = "cm", DisplayName = "Kat Yuksekligi"))
	float LevelHeight = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (ClampMin = "1", DisplayName = "Merdiven Alt Uzunluk Hucre"))
	int32 StairLengthCells = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (ClampMin = "1", DisplayName = "Merdiven Alt Genislik Hucre"))
	int32 StairWidthCells = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (ClampMin = "0", DisplayName = "Merdiven Ust Cikis Ileri Hucre"))
	int32 StairExitForwardCells = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (DisplayName = "Merdiven Ust Cikis Sag Hucre"))
	int32 StairExitRightCells = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (ClampMin = "1", DisplayName = "Merdiven Ciktigi Kat"))
	int32 StairRiseLevels = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (DisplayName = "Merdiven Baslangic Mesh Soketi"))
	FName StairBaseSocketName = TEXT("BB_Stair_Base");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Merdiven", meta = (DisplayName = "Merdiven Ust Bitis Mesh Soketi"))
	FName StairExitSocketName = TEXT("BB_Stair_Exit");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Snap", meta = (DisplayName = "Snap Soketleri"))
	TArray<FBaseBuildingSnapSocket> SnapSockets;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Maliyet", meta = (DisplayName = "Kurulum Maliyeti"))
	TArray<FBaseResourceAmount> BuildCost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Saglik", meta = (ClampMin = "1.0", DisplayName = "Maksimum Saglik"))
	float MaxHealth = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Yapi|Insa", meta = (ClampMin = "0.01", DisplayName = "Insa Suresi Saniye"))
	float BuildDurationSeconds = 3.0f;
};
