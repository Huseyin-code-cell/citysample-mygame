#pragma once

#include "CoreMinimal.h"
#include "BaseBuildingTypes.generated.h"

class UResourceDefinition;

UENUM(BlueprintType)
enum class EBaseBuildingState : uint8
{
	Unregistered UMETA(DisplayName = "Kayitsiz"),
	WaitingForResources UMETA(DisplayName = "Kaynak Bekliyor"),
	UnderConstruction UMETA(DisplayName = "Insa Ediliyor"),
	Operational UMETA(DisplayName = "Calisiyor"),
	Disabled UMETA(DisplayName = "Devre Disi"),
	Destroyed UMETA(DisplayName = "Yikildi")
};

USTRUCT(BlueprintType, meta = (DisplayName = "Kaynak Miktari"))
struct CITYSAMPLE_API FBaseResourceAmount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Kaynak"))
	TObjectPtr<UResourceDefinition> Resource = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (DisplayName = "Kaynak Kimligi"))
	FName ResourceId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Us Kurma", meta = (ClampMin = "0", DisplayName = "Miktar"))
	int32 Amount = 0;

	bool IsValid() const;
	FName GetResourceId() const;
};

USTRUCT(BlueprintType, meta = (DisplayName = "Kaynak Durumu"))
struct CITYSAMPLE_API FBaseResourceSnapshot
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Kaynak Kimligi"))
	FName ResourceId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Us Kurma|Kaynak", meta = (DisplayName = "Miktar"))
	int32 Amount = 0;
};
