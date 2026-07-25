#include "VectorMathDemoController.h"

#include "VectorMathControlWidget.h"
#include "VectorMathTypes.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/UserWidget.h"

DEFINE_LOG_CATEGORY(LogVectorMathDemo);

AVectorMathDemoController::AVectorMathDemoController() {
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ResultText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ResultText"));
	ResultText->SetupAttachment(RootComponent);
	ResultText->SetRelativeLocation(FVector(0.f, 0.f, 270.f));
	ResultText->SetHorizontalAlignment(EHTA_Center);
	ResultText->SetVerticalAlignment(EVRTA_TextBottom);
	ResultText->SetWorldSize(40.f);
	ResultText->SetTextRenderColor(FColor::White);
	ResultText->SetText(FText::GetEmpty());

	DescriptionText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DescriptionText"));
	DescriptionText->SetupAttachment(RootComponent);
	DescriptionText->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	DescriptionText->SetHorizontalAlignment(EHTA_Center);
	DescriptionText->SetVerticalAlignment(EVRTA_TextBottom);
	DescriptionText->SetWorldSize(24.f);
	DescriptionText->SetTextRenderColor(FColor(200, 200, 200));
	DescriptionText->SetText(FText::GetEmpty());
}

void AVectorMathDemoController::OnConstruction(const FTransform& Transform) {
	Super::OnConstruction(Transform);
	RunFrame();
}

void AVectorMathDemoController::BeginPlay() {
	Super::BeginPlay();
	RunFrame();
}

void AVectorMathDemoController::Tick(float DeltaSeconds) {
	Super::Tick(DeltaSeconds);

	if (bShowRuntimeControls) {
		UpdateControlWidgetProximity();
	}

	if (bAnimate && !bWasAnimating) {
		OnAnimationStarted();
	}
	bWasAnimating = bAnimate;

	if (bAnimate) {
		AnimateParameters(DeltaSeconds);
	}

	RunFrame();

	FaceCameraTowards(ResultText);
	FaceCameraTowards(DescriptionText);
	for (UTextRenderComponent* Label : BillboardLabels) {
		FaceCameraTowards(Label);
	}
}

void AVectorMathDemoController::RunFrame() {
	Calculate();
	Visualize();

	if (ResultText) {
		ResultText->SetText(FText::FromString(CurrentResultText));
		ResultText->SetTextRenderColor(CurrentResultColor.ToFColor(true));
	}
	if (DescriptionText) {
		DescriptionText->SetText(FText::FromString(CurrentTrace));
	}
	if (ControlWidget) {
		ControlWidget->SetResult(CurrentResultText, CurrentResultColor);
		ControlWidget->SetDescription(CurrentTrace);
	}
}

void AVectorMathDemoController::FaceCameraTowards(USceneComponent* Component) {
	if (!Component) {
		return;
	}

	if (const UWorld* World = GetWorld()) {
		if (const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(World, 0)) {
			const FVector ToCamera = CameraManager->GetCameraLocation() - Component->GetComponentLocation();
			if (!ToCamera.IsNearlyZero()) {
				Component->SetWorldRotation(ToCamera.Rotation());
			}
		}
	}
}

FVectorMathPointHandleComponents AVectorMathDemoController::CreatePointHandle(FName BaseName, const FVector& DefaultRelativeLocation, const FLinearColor& Color, const FString& LabelText) {
	const FString BaseNameStr = BaseName.ToString();

	UStaticMeshComponent* Marker = CreateDefaultSubobject<UStaticMeshComponent>(*(BaseNameStr + TEXT("Marker")));
	Marker->SetupAttachment(RootComponent);
	Marker->SetRelativeLocation(DefaultRelativeLocation);
	Marker->SetRelativeScale3D(FVector(0.3f));
	Marker->SetMobility(EComponentMobility::Movable);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);

	UTextRenderComponent* Label = CreateDefaultSubobject<UTextRenderComponent>(*(BaseNameStr + TEXT("Label")));
	Label->SetupAttachment(Marker);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextBottom);
	Label->SetWorldSize(28.f);
	Label->SetText(FText::FromString(LabelText));
	Label->SetTextRenderColor(Color.ToFColor(true));

	FVectorMathPointHandleComponents Result;
	Result.Marker = Marker;
	Result.Label = Label;
	return Result;
}

void AVectorMathDemoController::ApplyPointMesh(UStaticMeshComponent* Marker, const FLinearColor& Color) {
	if (!Marker) {
		return;
	}

	Marker->SetStaticMesh(PointMesh);
	VectorMathVisuals::ApplyHandleColor(Marker, ColorableMaterial, Color);
}

void AVectorMathDemoController::RegisterBillboardLabel(UTextRenderComponent* Label) {
	if (Label) {
		BillboardLabels.AddUnique(Label);
	}
}

void AVectorMathDemoController::UpdateVectorVisual(FName Id, const FVector& Start, const FVector& End, const FLinearColor& Color, bool bShowHead, float ThicknessScale) {
	FVectorMathVisualHandles& Handles = VectorVisuals.FindOrAdd(Id);

	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER) {
		if (Handles.Shaft) { Handles.Shaft->SetVisibility(false); }
		if (Handles.Head) { Handles.Head->SetVisibility(false); }
		return;
	}

	if (!Handles.Shaft) {
		Handles.Shaft = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Handles.Shaft->SetupAttachment(RootComponent);
		Handles.Shaft->RegisterComponent();
		Handles.Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Handles.Shaft->SetCastShadow(false);
		Handles.Shaft->SetMobility(EComponentMobility::Movable);
	}

	Handles.Shaft->SetVisibility(true);
	Handles.Shaft->SetStaticMesh(ShaftMesh);

	const FVector Direction = Delta / Length;
	const FQuat AlignRotation = FQuat::FindBetweenVectors(FVector::UpVector, Direction);

	const float HeadLength = bShowHead ? FMath::Min(20.f, Length * 0.25f) : 0.f;
	const float ShaftLength = FMath::Max(Length - HeadLength, 1.f);

	// Engine basic shapes (Cylinder/Cone) are ~100uu tall along local Z, ~100uu across.
	const float ShaftRadiusScale = 0.04f * ThicknessScale;
	const float HeadRadiusScale = 0.09f * ThicknessScale;

	Handles.Shaft->SetWorldLocation(Start + Direction * (ShaftLength * 0.5f));
	Handles.Shaft->SetWorldRotation(AlignRotation);
	Handles.Shaft->SetWorldScale3D(FVector(ShaftRadiusScale, ShaftRadiusScale, ShaftLength / 100.f));
	VectorMathVisuals::ApplyHandleColor(Handles.Shaft, ColorableMaterial, Color);

	if (bShowHead) {
		if (!Handles.Head) {
			Handles.Head = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
			Handles.Head->SetupAttachment(RootComponent);
			Handles.Head->RegisterComponent();
			Handles.Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Handles.Head->SetCastShadow(false);
			Handles.Head->SetMobility(EComponentMobility::Movable);
		}

		Handles.Head->SetVisibility(true);
		Handles.Head->SetStaticMesh(HeadMesh);
		Handles.Head->SetWorldLocation(Start + Direction * (ShaftLength + HeadLength * 0.5f));
		Handles.Head->SetWorldRotation(AlignRotation);
		Handles.Head->SetWorldScale3D(FVector(HeadRadiusScale, HeadRadiusScale, HeadLength / 100.f));
		VectorMathVisuals::ApplyHandleColor(Handles.Head, ColorableMaterial, Color);
	} else if (Handles.Head) {
		Handles.Head->SetVisibility(false);
	}
}

void AVectorMathDemoController::DrawOrbitPreview(FName BaseId, const FVector& RadiusOffset, const FVector& Axis, const FLinearColor& Color, int32 Segments) {
	if (RadiusOffset.IsNearlyZero() || Segments < 3) {
		return;
	}

	const FVector NormalizedAxis = Axis.IsNearlyZero() ? FVector::UpVector : Axis.GetSafeNormal();
	const float StepDegrees = 360.f / Segments;
	const FString BaseIdStr = BaseId.ToString();

	FVector Prev = GetWorldOffset(RadiusOffset);
	for (int32 i = 1; i <= Segments; ++i) {
		const FVector Next = GetWorldOffset(RadiusOffset.RotateAngleAxis(StepDegrees * i, NormalizedAxis));
		UpdateVectorVisual(*FString::Printf(TEXT("%s_Seg%d"), *BaseIdStr, i), Prev, Next, Color, false, 0.35f);
		Prev = Next;
	}

	// Tangent direction at the starting point shows which way it will spin (v = axis x radius).
	const FVector Tangent = FVector::CrossProduct(NormalizedAxis, RadiusOffset).GetSafeNormal();
	if (!Tangent.IsNearlyZero()) {
		const FVector TangentStart = GetWorldOffset(RadiusOffset);
		const FVector TangentEnd = GetWorldOffset(RadiusOffset + Tangent * 40.f);
		UpdateVectorVisual(*FString::Printf(TEXT("%s_Dir"), *BaseIdStr), TangentStart, TangentEnd, FLinearColor::Yellow, true, 0.6f);
	}
}

void AVectorMathDemoController::UpdateControlWidgetProximity() {
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) {
		return;
	}

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	const bool bInRange = PlayerPawn && FVector::DistSquared(PlayerPawn->GetActorLocation(), GetActorLocation()) <= FMath::Square(ControlsInteractionRadius);

	if (!PlayerPawn) {
		UE_LOG(LogTemp, Warning, TEXT("[VMDemo] UpdateControlWidgetProximity: no player pawn found for %s"), *GetName());
	} else if (bInRange != bWasInControlRange) {
		UE_LOG(LogTemp, Warning, TEXT("[VMDemo] %s: bInRange changed to %d (dist=%.0f radius=%.0f)"), *GetName(), bInRange, FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation()), ControlsInteractionRadius);
	}
	bWasInControlRange = bInRange;

	if (bInRange) {
		EnsureControlWidget();
	}

	if (ControlWidget) {
		ControlWidget->SetVisibility(bInRange ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void AVectorMathDemoController::EnsureControlWidget() {
	if (ControlWidget) {
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) {
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC || !PC->GetLocalPlayer()) {
		// LocalPlayer isn't ready yet on some early frames - bail out and let the next tick retry.
		return;
	}

	const TSubclassOf<UVectorMathControlWidget> WidgetClass = ControlWidgetClass;
	UE_LOG(LogTemp, Warning, TEXT("[VMDemo] EnsureControlWidget: creating %s for %s"), *WidgetClass->GetName(), *GetName());

	UVectorMathControlWidget* NewWidget = CreateWidget<UVectorMathControlWidget>(PC, WidgetClass);
	if (!NewWidget) {
		UE_LOG(LogTemp, Warning, TEXT("[VMDemo] EnsureControlWidget: CreateWidget FAILED"));
		return;
	}

	// Corner pinning is handled inside the widget's own tree (see NativeConstruct) - AddToViewport()
	// just needs to give it the default full-screen stretch slot, which is immediate and reliable.
	NewWidget->AddToViewport();
	UE_LOG(LogTemp, Warning, TEXT("[VMDemo] EnsureControlWidget: AddToViewport done. IsInViewport=%d Visibility=%d ZOrder-ish-Slot=%s"),
		NewWidget->IsInViewport(), (int32)NewWidget->GetVisibility(), NewWidget->Slot ? *NewWidget->Slot->GetClass()->GetName() : TEXT("NULL"));
	ControlWidget = NewWidget;

	// The Third Person template defaults to Game-only input with the cursor hidden and mouse
	// captured for camera look, so clicks/drags never reach the widget unless we explicitly
	// switch to a UI-aware input mode and show the cursor.
	PC->SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(ControlWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(InputMode);

	USlider* SpeedSlider = ControlWidget->AddSliderRow(FText::FromString(TEXT("Speed")), 0.f, 180.f, AnimationSpeed, [this](float NewValue) {
		AnimationSpeed = NewValue;
	});
	ControlWidget->SetRowVisibility(SpeedSlider, bAnimate);

	PlayPauseButton = ControlWidget->AddButtonRow(FText::FromString(bAnimate ? TEXT("Pause") : TEXT("Play")), [this, SpeedSlider]() {
		bAnimate = !bAnimate;
		if (ControlWidget && PlayPauseButton) {
			ControlWidget->SetButtonLabel(PlayPauseButton, FText::FromString(bAnimate ? TEXT("Pause") : TEXT("Play")));
			ControlWidget->SetRowVisibility(SpeedSlider, bAnimate);
		}
	});

	BuildFunctionControls(ControlWidget);

	UE_LOG(LogTemp, Warning, TEXT("[VMDemo] EnsureControlWidget: done. Final IsInViewport=%d Visibility=%d"), ControlWidget->IsInViewport(), (int32)ControlWidget->GetVisibility());
}

void AVectorMathDemoController::AddDirectionControls(UVectorMathControlWidget* Widget, const FText& Label, TFunction<FVector()> GetVector, TFunction<void(FVector)> SetVector) {
	if (!Widget || !GetVector || !SetVector) {
		return;
	}

	// Mirrors the raw X/Y/Z fields the Details panel shows for this FVector property - not a
	// derived Yaw/Pitch - so the runtime widget matches what you'd edit in the editor.
	const FString LabelStr = Label.ToString();
	const FVector CurrentVector = GetVector();

	Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" X")), -1.f, 1.f, CurrentVector.X, [GetVector, SetVector](float NewX) {
		FVector Vec = GetVector();
		Vec.X = NewX;
		SetVector(Vec);
	});

	Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" Y")), -1.f, 1.f, CurrentVector.Y, [GetVector, SetVector](float NewY) {
		FVector Vec = GetVector();
		Vec.Y = NewY;
		SetVector(Vec);
	});

	Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" Z")), -1.f, 1.f, CurrentVector.Z, [GetVector, SetVector](float NewZ) {
		FVector Vec = GetVector();
		Vec.Z = NewZ;
		SetVector(Vec);
	});
}
