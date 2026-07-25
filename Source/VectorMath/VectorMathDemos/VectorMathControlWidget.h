#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VectorMathControlWidget.generated.h"

class UVerticalBox;
class UTextBlock;
class USlider;
class UButton;

/**
 * Small UObject that owns one lambda and forwards UMG's dynamic-multicast delegate calls
 * (OnValueChanged / OnClicked) into it, since those delegates can't bind lambdas directly.
 */
UCLASS()
class UVectorMathWidgetBinding : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void(float)> FloatCallback;
	TFunction<void()> VoidCallback;

	UFUNCTION()
	void HandleFloatChanged(float NewValue);

	UFUNCTION()
	void HandleClicked();
};

/**
 * Runtime/packaged-build tuning panel for a vector math demo, built entirely in C++
 * (no Widget Blueprint asset). Base AVectorMathDemoController spawns one of these per demo
 * and lets the concrete function register whichever slider/button rows it needs.
 */
UCLASS()
class UVectorMathControlWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;

	void SetDescription(const FString& Text);

	USlider* AddSliderRow(const FText& Label, float Min, float Max, float Current, TFunction<void(float)> OnChanged);
	UButton* AddButtonRow(const FText& Label, TFunction<void()> OnClicked);
	void SetButtonLabel(UButton* Button, const FText& NewLabel);

private:
	UPROPERTY()
	TObjectPtr<UVerticalBox> RootBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> DescriptionBlock;

	UPROPERTY()
	TArray<TObjectPtr<UVectorMathWidgetBinding>> Bindings;
};
