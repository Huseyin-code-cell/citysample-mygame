#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MyGame/Npc/Combat/CombatNPCStatusTypes.h"
#include "CombatNPCStatusWidget.generated.h"

class UBorder;
class UTextBlock;

UCLASS()
class CITYSAMPLE_API UCombatNPCStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetIndicatorState(ECombatNPCStatusIndicatorState NewState);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Combat Status")
	TObjectPtr<UBorder> StatusBorder = nullptr;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Combat Status")
	TObjectPtr<UTextBlock> StatusText = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status")
	FLinearColor ReadyColor = FLinearColor(1.0f, 0.78f, 0.12f, 0.92f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status")
	FLinearColor HostileColor = FLinearColor(0.95f, 0.05f, 0.03f, 0.95f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status")
	FLinearColor TextColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status")
	FText ReadyText = FText::FromString(TEXT("!"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Status")
	FText HostileText = FText::FromString(TEXT("!"));

private:
	void RefreshVisualState();

	ECombatNPCStatusIndicatorState IndicatorState = ECombatNPCStatusIndicatorState::Hidden;
};
