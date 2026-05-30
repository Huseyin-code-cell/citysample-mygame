#include "MyGame/Npc/Combat/CombatNPCStatusWidget.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"

void UCombatNPCStatusWidget::SetIndicatorState(const ECombatNPCStatusIndicatorState NewState)
{
	if (IndicatorState == NewState)
	{
		return;
	}

	IndicatorState = NewState;
	RefreshVisualState();
}

void UCombatNPCStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshVisualState();
}

void UCombatNPCStatusWidget::RefreshVisualState()
{
	const bool bVisible = IndicatorState != ECombatNPCStatusIndicatorState::Hidden;
	SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	if (StatusBorder)
	{
		const FLinearColor StatusColor = IndicatorState == ECombatNPCStatusIndicatorState::Hostile
			? HostileColor
			: ReadyColor;
		StatusBorder->SetBrushColor(StatusColor);
	}

	if (StatusText)
	{
		StatusText->SetText(IndicatorState == ECombatNPCStatusIndicatorState::Hostile ? HostileText : ReadyText);
		StatusText->SetColorAndOpacity(FSlateColor(TextColor));
	}
}
