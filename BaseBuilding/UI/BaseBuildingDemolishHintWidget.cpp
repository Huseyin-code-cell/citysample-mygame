#include "MyGame/BaseBuilding/UI/BaseBuildingDemolishHintWidget.h"

#include "Styling/SlateColor.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"

TSharedRef<SWidget> UBaseBuildingDemolishHintWidget::RebuildWidget()
{
	return SNew(SBox)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(24.0f, 0.0f, 0.0f, 92.0f))
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.09f, 0.018f, 0.012f, 0.88f))
			.Padding(FMargin(16.0f, 9.0f))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("G:Y\u0131k")))
				.ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.82f, 0.62f, 1.0f)))
			]
		];
}
