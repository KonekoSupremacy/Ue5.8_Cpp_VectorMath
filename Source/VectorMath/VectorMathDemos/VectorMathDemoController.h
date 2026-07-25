#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VectorMathTypes.h"
#include "VectorMathDemoController.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class UVectorMathControlWidget;
class AVectorMathInputActor;
class USlider;
class UButton;

DECLARE_LOG_CATEGORY_EXTERN(LogVectorMathDemo, Log, All);

/** Persistent mesh components for one drawn vector arrow (shaft + head), keyed by a stable FName. */
USTRUCT()
struct FVectorMathVisualHandles
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Shaft = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Head = nullptr;
};

/**
 * Abstract base for a vector math function demo. Handles the shared plumbing every function needs:
 * drawing vector arrows as persistent meshes, an in-world description text (visible with no PIE),
 * a runtime tuning widget (visible in PIE/packaged), and a play/pause animation loop. Concrete
 * functions (dot product, cross product, ...) implement Calculate()/Visualize() and optionally
 * AnimateParameters()/BuildFunctionControls().
 */
UCLASS(Abstract)
class AVectorMathDemoController : public AActor
{
	GENERATED_BODY()

public:
	AVectorMathDemoController();

	UPROPERTY(EditAnywhere, Category = "Vector Math|Animation")
	bool bAnimate = true;

	UPROPERTY(EditAnywhere, Category = "Vector Math|Animation", meta = (ClampMin = "0", UIMin = "0", UIMax = "180"))
	float AnimationSpeed = 45.f;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Pure math for this frame; must call SetTrace() with a human-readable step-by-step breakdown. */
	virtual void Calculate() PURE_VIRTUAL(AVectorMathDemoController::Calculate, );

	/** Draw this frame's result via UpdateVectorVisual(). */
	virtual void Visualize() PURE_VIRTUAL(AVectorMathDemoController::Visualize, );

	/** Called once per tick while bAnimate is true, before Calculate(). Move your own handle(s) here. */
	virtual void AnimateParameters(float DeltaSeconds) {}

	/** Called once, the frame bAnimate transitions from false to true. Use to (re)capture animation baselines. */
	virtual void OnAnimationStarted() {}

	/** Register function-specific slider/button rows; the base already added Speed + Play/Pause. */
	virtual void BuildFunctionControls(UVectorMathControlWidget* Widget) {}

	void SetTrace(const FString& Text) { CurrentTrace = Text; }

	/** Creates (on first use) or repositions the shaft+head mesh pair for the arrow keyed by Id. */
	void UpdateVectorVisual(FName Id, const FVector& Start, const FVector& End, const FLinearColor& Color);

	/** Adds Length/Yaw and/or Facing-Yaw slider rows for Handle, depending on Aspects, to Widget. */
	void AddHandleControls(UVectorMathControlWidget* Widget, AVectorMathInputActor* Handle, const FText& Label, EVectorMathHandleAspect Aspects);

private:
	void RunFrame();
	void EnsureControlWidget();
	void FaceCameraTowardsDescription();

	FString CurrentTrace;
	bool bWasAnimating = false;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ShaftMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> HeadMesh;

	UPROPERTY(Transient)
	TMap<FName, FVectorMathVisualHandles> VectorVisuals;

	UPROPERTY(VisibleAnywhere, Category = "Vector Math", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTextRenderComponent> DescriptionText;

	UPROPERTY()
	TObjectPtr<UVectorMathControlWidget> ControlWidget;

	UPROPERTY()
	TObjectPtr<UButton> PlayPauseButton;
};
