#pragma once

#include "CoreMinimal.h"
#include "VectorMathDemoController.h"
#include "VectorMathDotProductDemo.generated.h"

// Forward Declarations
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * First concrete vector math demo: dot product of VectorA and BaseVectorB, both plain properties
 * on this actor - every setting lives here, nothing to dig for in a sub-component. Both are always
 * treated as unit (direction) vectors before use - dot product of arbitrary-magnitude vectors just
 * produces magnitude-scaled noise that isn't meaningful on its own, whereas the dot of two unit
 * vectors *is* cos(theta), directly and cleanly tying the number to the angle between them. While
 * bAnimate is on, the effective B sweeps around AnimationAxis starting from BaseVectorB; while off,
 * B sits exactly at BaseVectorB. Untick bAnimate (and bShowRuntimeControls) to make an instance a
 * stationary reference copy - place several side by side with only one animating so a player can
 * compare them.
 *
 * PointA/PointB markers are plain sibling components created in the constructor, purely to
 * visualize VectorA/BaseVectorB - they're not independently draggable inputs.
 */
UCLASS()
class AVectorMathDotProductDemo : public AVectorMathDemoController {
	GENERATED_BODY()

public:
	AVectorMathDotProductDemo();

	UPROPERTY(EditAnywhere, Category = "Properties|Dot Product")
	FVector VectorA = FVector(1.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Properties|Dot Product")
	FVector BaseVectorB = FVector(0.f, 1.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Properties|Animation")
	FVector AnimationAxis = FVector::UpVector;

protected:
	virtual void Calculate() override;
	virtual void Visualize() override;
	virtual void AnimateParameters(float DeltaSeconds) override;
	virtual void BuildFunctionControls(UVectorMathControlWidget* Widget) override;

private:
	// Unit vectors are 1uu long, far too small to see - scale them up purely for display.
	static constexpr float DisplayLength = 150.f;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PointAMarker;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> PointALabel;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PointBMarker;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> PointBLabel;

	FVector CachedVectorB = FVector::ZeroVector;
	float CachedDot = 0.f;

	float AnglePhaseDegrees = 0.f;
};
