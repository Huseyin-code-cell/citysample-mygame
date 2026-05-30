#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseBuildingConstructionStatusWidget.generated.h"

class ABaseBuildingActor;
class ABaseBuildingPieceActor;
class SWidget;
class UProgressBar;
class UTextBlock;

UCLASS(BlueprintType, meta = (DisplayName = "Bina Insa Durumu Widget"))
class CITYSAMPLE_API UBaseBuildingConstructionStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Insa", meta = (DisplayName = "Izlenen Binayi Ayarla"))
	void SetObservedBuilding(ABaseBuildingActor* InBuildingActor);

	UFUNCTION(BlueprintCallable, Category = "Us Kurma|Insa", meta = (DisplayName = "Izlenen Yapi Parcasini Ayarla"))
	void SetObservedPiece(ABaseBuildingPieceActor* InPieceActor);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildDefaultLayout();
	void UpdateFromObservedBuilding();
	float CalculateResourceProgress(const TArray<struct FBaseBuildingConstructionResourceStatus>& Statuses) const;

	UPROPERTY(Transient)
	TWeakObjectPtr<ABaseBuildingActor> ObservedBuilding;

	UPROPERTY(Transient)
	TWeakObjectPtr<ABaseBuildingPieceActor> ObservedPiece;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StateTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ActionHintTextBlock = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> ProgressBar = nullptr;
};
