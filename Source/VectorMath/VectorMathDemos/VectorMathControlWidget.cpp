#include "VectorMathControlWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Slider.h"
#include "Components/Button.h"

void UVectorMathWidgetBinding::HandleFloatChanged(float NewValue)
{
	if (FloatCallback)
	{
		FloatCallback(NewValue);
	}
}

void UVectorMathWidgetBinding::HandleClicked()
{
	if (VoidCallback)
	{
		VoidCallback();
	}
}

void UVectorMathControlWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!WidgetTree)
	{
		return;
	}

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	Background->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	Background->SetPadding(FMargin(14.f));
	WidgetTree->RootWidget = Background;

	USizeBox* PanelSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PanelSizeBox"));
	PanelSizeBox->SetWidthOverride(380.f);
	Background->SetContent(PanelSizeBox);

	RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
	PanelSizeBox->SetContent(RootBox);

	DescriptionBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("DescriptionBlock"));
	DescriptionBlock->SetAutoWrapText(true);
	FSlateFontInfo Font = DescriptionBlock->GetFont();
	Font.Size = 14;
	DescriptionBlock->SetFont(Font);
	if (UVerticalBoxSlot* DescSlot = RootBox->AddChildToVerticalBox(DescriptionBlock))
	{
		DescSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	}
}

void UVectorMathControlWidget::SetDescription(const FString& Text)
{
	if (DescriptionBlock)
	{
		DescriptionBlock->SetText(FText::FromString(Text));
	}
}

USlider* UVectorMathControlWidget::AddSliderRow(const FText& Label, float Min, float Max, float Current, TFunction<void(float)> OnChanged)
{
	if (!RootBox || !WidgetTree)
	{
		return nullptr;
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	UTextBlock* LabelBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	LabelBlock->SetText(Label);
	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBlock))
	{
		LabelSlot->SetPadding(FMargin(0.f, 4.f, 8.f, 4.f));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	}

	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetMinValue(Min);
	Slider->SetMaxValue(Max);
	Slider->SetValue(Current);
	if (UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider))
	{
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

UButton* UVectorMathControlWidget::AddButtonRow(const FText& Label, TFunction<void()> OnClicked)
{
	if (!RootBox || !WidgetTree)
	{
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

	if (UVerticalBoxSlot* ButtonSlot = RootBox->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
	}

	return Button;
}

void UVectorMathControlWidget::SetButtonLabel(UButton* Button, const FText& NewLabel)
{
	if (!Button || Button->GetChildrenCount() == 0)
	{
		return;
	}

	if (UTextBlock* TextBlock = Cast<UTextBlock>(Button->GetChildAt(0)))
	{
		TextBlock->SetText(NewLabel);
	}
}
