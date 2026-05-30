#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BaseBuildingHUDWidget.generated.h"

class UBaseBuildingSubsystem;
class UTextBlock;
class UVerticalBox;

USTRUCT()
struct FBaseBuildingHUDFeedEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FText Message;

	UPROPERTY()
	float RemainingSeconds = 0.0f;
};

UCLASS(BlueprintType, meta = (DisplayName = "Us Kurma HUD Widget"))
class CITYSAMPLE_API UBaseBuildingHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Us Kurma|HUD", meta = (DisplayName = "Yenile"))
	void RefreshHUD();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildDefaultLayout();
	void BindToSubsystem();
	void UnbindFromSubsystem();
	void RefreshResourcePanel();
	void RefreshFeedPanel();
	UBaseBuildingSubsystem* ResolveBaseSubsystem() const;

	UFUNCTION()
	void HandleResourceAmountChanged(FName ResourceId, int32 NewAmount);

	UFUNCTION()
	void HandleProductionResourceCompleted(FName RecipeId, FName ResourceId, int32 Amount);

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ResourceRowsBox = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> FeedRowsBox = nullptr;

	UPROPERTY(Transient)
	TArray<FBaseBuildingHUDFeedEntry> FeedEntries;

	UPROPERTY(Transient)
	TObjectPtr<UBaseBuildingSubsystem> BoundSubsystem = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Us Kurma|HUD", meta = (AllowPrivateAccess = "true", ClampMin = "1.0", DisplayName = "Bildirim Suresi"))
	float FeedEntryLifetimeSeconds = 6.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Us Kurma|HUD", meta = (AllowPrivateAccess = "true", ClampMin = "1", DisplayName = "Maksimum Bildirim"))
	int32 MaxFeedEntries = 5;
};
