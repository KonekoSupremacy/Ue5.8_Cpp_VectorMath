#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VectorMathDemoController.generated.h"

// Forward Declarations
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class USceneComponent;
class UVectorMathControlWidget;
class USlider;
class UButton;
class UMaterialInterface;

DECLARE_LOG_CATEGORY_EXTERN(LogVectorMathDemo, Log, All);

/** Persistent mesh components for one drawn vector arrow (shaft + head), keyed by a stable FName. */
USTRUCT()
struct FVectorMathVisualHandles {
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Shaft = nullptr;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Head = nullptr;
};

/** Marker + label pair returned by CreatePointHandle(); not reflected, just a constructor-time helper return value. */
struct FVectorMathPointHandleComponents {
	UStaticMeshComponent* Marker = nullptr;
	UTextRenderComponent* Label = nullptr;
};

/**
 * Abstract base for a vector math function demo. Handles the shared plumbing every function needs:
 * drawing vector arrows as persistent meshes, an in-world description text (visible with no PIE),
 * a runtime tuning widget (visible in PIE/packaged), and a play/pause animation loop. Concrete
 * functions (dot product, cross product, ...) implement Calculate()/Visualize() and optionally
 * AnimateParameters()/BuildFunctionControls().
 *
 * Two different kinds of property here, deliberately editable in different places:
 *  - Mesh/material ASSETS (ShaftMesh, HeadMesh, PointMesh, ColorableMaterial) are EditDefaultsOnly:
 *    no hardcoded C++ paths, set once in a Blueprint's class defaults, shared by every instance.
 *  - Function-specific VALUES (e.g. VectorA/BaseVectorB on the dot product demo) are plain
 *    EditAnywhere members on the concrete actor class, directly searchable per-instance in the
 *    Details panel - not something you have to open a sub-component to find. CreatePointHandle()
 *    gives you a marker+label pair to *visualize* such a value with, but the value itself belongs
 *    on the actor.
 */
UCLASS(Abstract)
class AVectorMathDemoController : public AActor {
	GENERATED_BODY()

public:
	AVectorMathDemoController();

	UPROPERTY(EditAnywhere, Category = "Properties|Animation")
	bool bAnimate = true;

	UPROPERTY(EditAnywhere, Category = "Properties|Animation", meta = (ClampMin = "0", UIMin = "0", UIMax = "180"))
	float AnimationSpeed = 45.f;

	/** Untick to make this instance a stationary reference copy - no widget gets spawned, nothing moves on its own. Handy for placing several side by side with only one animating. */
	UPROPERTY(EditAnywhere, Category = "Properties|Animation")
	bool bShowRuntimeControls = true;

	/** The runtime widget only shows while the player is within this distance (uu) of the actor - with many of these placed around a level, only the one you're standing next to lights up. */
	UPROPERTY(EditAnywhere, Category = "Properties|Animation", meta = (EditCondition = "bShowRuntimeControls"))
	float ControlsInteractionRadius = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Assets")
	TObjectPtr<UStaticMesh> ShaftMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Assets")
	TObjectPtr<UStaticMesh> HeadMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Assets")
	TObjectPtr<UStaticMesh> PointMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Properties|Assets")
	TObjectPtr<UMaterialInterface> ColorableMaterial;

	/** Widget class to spawn for the runtime tuning panel. Point this at a Widget Blueprint (parented to UVectorMathControlWidget) to design the panel's look in UMG; leave unset to fall back to the plain C++-built layout. */
	UPROPERTY(EditDefaultsOnly, Category = "Properties|Assets")
	TSubclassOf<UVectorMathControlWidget> ControlWidgetClass;

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Pure math for this frame; must call SetTrace() with a human-readable step-by-step breakdown. */
	virtual void Calculate() PURE_VIRTUAL(AVectorMathDemoController::Calculate, );

	/** Draw this frame's result via UpdateVectorVisual(). */
	virtual void Visualize() PURE_VIRTUAL(AVectorMathDemoController::Visualize, );

	/** Called once per tick while bAnimate is true, before Calculate(). Advance your own animation phase here. */
	virtual void AnimateParameters(float DeltaSeconds) {}

	/** Called once, the frame bAnimate transitions from false to true. */
	virtual void OnAnimationStarted() {}

	/** Register function-specific slider/button rows; the base already added Speed + Play/Pause. */
	virtual void BuildFunctionControls(UVectorMathControlWidget* Widget) {}

	/** Secondary/detail trace text (formula breakdown, angle, etc.) - shown smaller and less prominent. */
	void SetTrace(const FString& Text) { CurrentTrace = Text; }

	/** Headline result text (e.g. the actual dot product value) - shown large, in Color, above the detail trace. */
	void SetResult(const FString& Text, const FLinearColor& Color) { CurrentResultText = Text; CurrentResultColor = Color; }

	/** Converts a vector expressed in the actor's own local space to world space, respecting the actor's rotation. Use this (not GetActorLocation() + LocalVector) when computing arrow endpoints, so arrows stay in sync with marker components when the actor is rotated - marker components use relative transforms, which are rotation-aware automatically. */
	FVector GetWorldOffset(const FVector& LocalOffset) const { return GetActorLocation() + GetActorQuat().RotateVector(LocalOffset); }

	/** Call ONLY from a subclass constructor: creates a non-interactive marker+label pair attached to RootComponent, purely for visualizing a value that lives on the actor. */
	FVectorMathPointHandleComponents CreatePointHandle(FName BaseName, const FVector& DefaultRelativeLocation, const FLinearColor& Color, const FString& LabelText);

	/** Applies PointMesh/ColorableMaterial to a marker created by CreatePointHandle(); call every Visualize() so edits show live. */
	void ApplyPointMesh(UStaticMeshComponent* Marker, const FLinearColor& Color);

	/** Keeps Label facing the camera every tick (PIE/packaged only - no reliable camera in the plain editor viewport). */
	void RegisterBillboardLabel(UTextRenderComponent* Label);

	/** Creates (on first use) or repositions the shaft (+ optional head) mesh pair for the arrow keyed by Id. */
	void UpdateVectorVisual(FName Id, const FVector& Start, const FVector& End, const FLinearColor& Color, bool bShowHead = true, float ThicknessScale = 1.f);

	/** Draws a segmented ring preview (centered on this actor) of the circular path RadiusOffset would sweep around Axis, plus a tangent arrow showing spin direction - visible in-editor with no PIE needed. RadiusOffset/Axis are in the actor's local space. */
	void DrawOrbitPreview(FName BaseId, const FVector& RadiusOffset, const FVector& Axis, const FLinearColor& Color, int32 Segments = 24);

	/** Adds Yaw/Pitch slider rows to Widget that read/write an actor-level FVector direction property via GetVector/SetVector. Always reads/writes a normalized (unit) vector - there's no length/magnitude control, since dot product and friends only care about direction here. */
	void AddDirectionControls(UVectorMathControlWidget* Widget, const FText& Label, TFunction<FVector()> GetVector, TFunction<void(FVector)> SetVector);

private:
	void RunFrame();
	void EnsureControlWidget();
	void UpdateControlWidgetProximity();
	void FaceCameraTowards(USceneComponent* Component);

	FString CurrentTrace;
	FString CurrentResultText;
	FLinearColor CurrentResultColor = FLinearColor::White;
	bool bWasAnimating = false;
	bool bWasInControlRange = false;

	UPROPERTY(Transient)
	TMap<FName, FVectorMathVisualHandles> VectorVisuals;

	UPROPERTY(VisibleAnywhere, Category = "Properties", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTextRenderComponent> ResultText;

	UPROPERTY(VisibleAnywhere, Category = "Properties", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTextRenderComponent> DescriptionText;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> BillboardLabels;

	UPROPERTY()
	TObjectPtr<UVectorMathControlWidget> ControlWidget;

	UPROPERTY()
	TObjectPtr<UButton> PlayPauseButton;
};
