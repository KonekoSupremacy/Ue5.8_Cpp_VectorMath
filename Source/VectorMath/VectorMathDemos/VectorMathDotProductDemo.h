#pragma once

#include "CoreMinimal.h"
#include "VectorMathDemoController.h"
#include "VectorMathDotProductDemo.generated.h"

class AVectorMathInputActor;

/**
 * First concrete vector math demo: dot product of two points (PointA, PointB) relative to this
 * actor's own location. PointB orbits around the animation axis so the sign/magnitude of the dot
 * product is seen changing continuously, not just as a single static snapshot.
 */
UCLASS()
class AVectorMathDotProductDemo : public AVectorMathDemoController
{
	GENERATED_BODY()

public:
	AVectorMathDotProductDemo();

	UPROPERTY(EditAnywhere, Category = "Vector Math|Dot Product")
	TObjectPtr<AVectorMathInputActor> PointA;

	UPROPERTY(EditAnywhere, Category = "Vector Math|Dot Product")
	TObjectPtr<AVectorMathInputActor> PointB;

	UPROPERTY(EditAnywhere, Category = "Vector Math|Animation")
	FVector AnimationAxis = FVector::UpVector;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void Calculate() override;
	virtual void Visualize() override;
	virtual void AnimateParameters(float DeltaSeconds) override;
	virtual void OnAnimationStarted() override;
	virtual void BuildFunctionControls(UVectorMathControlWidget* Widget) override;

private:
	FVector CachedVectorA = FVector::ZeroVector;
	FVector CachedVectorB = FVector::ZeroVector;
	float CachedDot = 0.f;

	float AnglePhaseDegrees = 0.f;
	FVector BaseOffsetB = FVector::ZeroVector;
};
