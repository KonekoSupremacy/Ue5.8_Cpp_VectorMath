#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VectorMathControlWidget.generated.h"

// Forward Declarations
class UVerticalBox;
class UTextBlock;
class USlider;
class UButton;

/**
 * Small UObject that owns one lambda and forwards UMG's dynamic-multicast delegate calls
 * (OnValueChanged / OnClicked) into it, since those delegates can't bind lambdas directly.
 */
UCLASS()
class UVectorMathWidgetBinding : public UObject {
	GENERATED_BODY()

public:
	TFunction<void(float)> FloatCallback;
	TFunction<void()> VoidCallback;

	UFUNCTION()
	void HandleFloatChanged(float NewValue) const;

	UFUNCTION()
	void HandleClicked() const;
};

/**
 * Runtime/packaged-build tuning panel for a vector math demo. Base AVectorMathDemoController
 * spawns one of these per demo and lets the concrete function register whichever slider/button
 * rows it needs via AddSliderRow()/AddButtonRow(), which append rows into RootBox at runtime
 * regardless of where RootBox came from.
 *
 * The visual tree (background, sizing, RootBox/ResultBlock/DescriptionBlock placement) is meant
 * to be designed in a Widget Blueprint subclass (e.g. WBP_VectorMathControlWidget) using UMG's
 * designer, with widgets named to match the BindWidgetOptional members below. If a subclass
 * doesn't provide them (or this class is used directly with no BP), NativeConstruct falls back
 * to building a minimal tree in code so the widget still functions.
 */
UCLASS()
class UVectorMathControlWidget : public UUserWidget {
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	/** Headline value (e.g. the actual dot product result), shown large and in Color, above the detail text. */
	void SetResult(const FString& Text, const FLinearColor& Color);

	/** Secondary/detail text (formula breakdown, angle, etc.), shown smaller and muted below the result. */
	void SetDescription(const FString& Text);

	USlider* AddSliderRow(const FText& Label, float Min, float Max, float Current, TFunction<void(float)> OnChanged);
	UButton* AddButtonRow(const FText& Label, TFunction<void()> OnClicked);
	void SetButtonLabel(UButton* Button, const FText& NewLabel);

	/** Shows/collapses the whole label+control row a prior AddSliderRow()/AddButtonRow() call returned (not just the control itself). */
	void SetRowVisibility(UWidget* RowControl, bool bVisible);

protected:
	/** Container that AddSliderRow()/AddButtonRow() append generated rows into. Name a VerticalBox "RootBox" in the BP designer to supply this; otherwise NativeConstruct builds one. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> RootBox;

	/** Name a TextBlock "ResultBlock" in the BP designer to supply this; otherwise NativeConstruct builds one. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultBlock;

	/** Name a TextBlock "DescriptionBlock" in the BP designer to supply this; otherwise NativeConstruct builds one. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionBlock;

private:
	/** Builds a minimal RootBox/ResultBlock/DescriptionBlock tree in code, only for whichever of the three a subclass didn't already provide. */
	void BuildFallbackTreeForUnboundWidgets();

	UPROPERTY()
	TArray<TObjectPtr<UVectorMathWidgetBinding>> Bindings;
};
