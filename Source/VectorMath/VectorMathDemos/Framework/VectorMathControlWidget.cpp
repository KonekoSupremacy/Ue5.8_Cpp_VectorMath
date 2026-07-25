#include "VectorMathControlWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/Button.h"

void UVectorMathWidgetBinding::HandleFloatChanged(const float NewValue) const {
	if (FloatCallback) {
		FloatCallback(NewValue);
	}
}

void UVectorMathWidgetBinding::HandleClicked() const {
	if (VoidCallback) {
		VoidCallback();
	}
}

void UVectorMathControlWidget::NativeConstruct() {
	Super::NativeConstruct();

	if (!RootBox || !ResultBlock || !DescriptionBlock) {
		BuildFallbackTreeForUnboundWidgets();
	}
}

void UVectorMathControlWidget::BuildFallbackTreeForUnboundWidgets() {
	if (!WidgetTree) {
		return;
	}

	// A BP subclass may have already set RootWidget/named widgets via its own designer tree; only
	// fabricate an Overlay+Border wrapper here if there's truly nothing to hang RootBox off of.
	if (!WidgetTree->RootWidget) {
		// AddToViewport() gives this widget a full-screen stretch slot by default - that part is
		// reliable and immediate. Pinning to a corner is handled entirely inside our own tree (an
		// Overlay + alignment) instead of depending on casting/repositioning the outer viewport slot,
		// which isn't guaranteed to be populated synchronously the instant AddToViewport() returns.
		UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RootOverlay"));
		WidgetTree->RootWidget = RootOverlay;

		UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
		Background->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.75f));
		Background->SetPadding(FMargin(14.f));
		if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(Background)) {
			OverlaySlot->SetHorizontalAlignment(HAlign_Left);
			OverlaySlot->SetVerticalAlignment(VAlign_Top);
			OverlaySlot->SetPadding(FMargin(24.f));
		}

		USizeBox* PanelSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PanelSizeBox"));
		PanelSizeBox->SetWidthOverride(380.f);
		Background->SetContent(PanelSizeBox);

		RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
		PanelSizeBox->SetContent(RootBox);
	}

	if (!ResultBlock) {
		ResultBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ResultBlock"));
		ResultBlock->SetAutoWrapText(true);
		FSlateFontInfo ResultFont = ResultBlock->GetFont();
		ResultFont.Size = 24;
		ResultBlock->SetFont(ResultFont);
		if (RootBox) {
			if (UVerticalBoxSlot* ResultSlot = RootBox->AddChildToVerticalBox(ResultBlock)) {
				ResultSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
			}
		}
	}

	if (!DescriptionBlock) {
		DescriptionBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DescriptionBlock"));
		DescriptionBlock->SetAutoWrapText(true);
		DescriptionBlock->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.75f, 0.75f)));
		FSlateFontInfo Font = DescriptionBlock->GetFont();
		Font.Size = 13;
		DescriptionBlock->SetFont(Font);
		if (RootBox) {
			if (UVerticalBoxSlot* DescSlot = RootBox->AddChildToVerticalBox(DescriptionBlock)) {
				DescSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
			}
		}
	}
}

void UVectorMathControlWidget::SetResult(const FString& Text, const FLinearColor& Color) {
	if (ResultBlock) {
		ResultBlock->SetText(FText::FromString(Text));
		ResultBlock->SetColorAndOpacity(FSlateColor(Color));
	}
}

void UVectorMathControlWidget::SetDescription(const FString& Text) {
	if (DescriptionBlock) {
		DescriptionBlock->SetText(FText::FromString(Text));
	}
}

USlider* UVectorMathControlWidget::AddSliderRow(const FText& Label, float Min, float Max, float Current, TFunction<void(float)> OnChanged) {
	if (!RootBox || !WidgetTree) {
		return nullptr;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UTextBlock* LabelBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelBlock->SetText(Label);
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBlock)) {
		LabelSlot->SetPadding(FMargin(0.f, 4.f, 8.f, 4.f));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	}

	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetMinValue(Min);
	Slider->SetMaxValue(Max);
	Slider->SetValue(Current);
	if (UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider)) {
		SliderSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
		SliderSlot->SetVerticalAlignment(VAlign_Center);
		SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UVectorMathWidgetBinding* Binding = NewObject<UVectorMathWidgetBinding>(this);
	Binding->FloatCallback = MoveTemp(OnChanged);
	Bindings.Add(Binding);
	Slider->OnValueChanged.AddDynamic(Binding, &UVectorMathWidgetBinding::HandleFloatChanged);

	RootBox->AddChildToVerticalBox(Row);
	return Slider;
}

UButton* UVectorMathControlWidget::AddButtonRow(const FText& Label, TFunction<void()> OnClicked) {
	if (!RootBox || !WidgetTree) {
		return nullptr;
	}

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* ButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ButtonText->SetText(Label);
	ButtonText->SetJustification(ETextJustify::Center);
	Button->AddChild(ButtonText);

	UVectorMathWidgetBinding* Binding = NewObject<UVectorMathWidgetBinding>(this);
	Binding->VoidCallback = MoveTemp(OnClicked);
	Bindings.Add(Binding);
	Button->OnClicked.AddDynamic(Binding, &UVectorMathWidgetBinding::HandleClicked);

	if (UVerticalBoxSlot* ButtonSlot = RootBox->AddChildToVerticalBox(Button)) {
		ButtonSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
	}

	return Button;
}

void UVectorMathControlWidget::SetRowVisibility(UWidget* RowControl, bool bVisible) {
	if (!RowControl) {
		return;
	}

	// AddSliderRow()/AddButtonRow() wrap the control in its own HorizontalBox row before adding
	// it to RootBox - hide that wrapper (the control's immediate parent) so the label goes with it.
	if (UWidget* Row = RowControl->GetParent()) {
		Row->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UVectorMathControlWidget::SetButtonLabel(UButton* Button, const FText& NewLabel) {
	if (!Button || Button->GetChildrenCount() == 0) {
		return;
	}

	if (UTextBlock* TextBlock = Cast<UTextBlock>(Button->GetChildAt(0))) {
		TextBlock->SetText(NewLabel);
	}
}
