#include "VectorMathDemoController.h"
#include "VectorMathControlWidget.h"
#include "VectorMathInputActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"

DEFINE_LOG_CATEGORY(LogVectorMathDemo);

AVectorMathDemoController::AVectorMathDemoController()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
	ShaftMesh = CylinderAsset.Succeeded() ? CylinderAsset.Object : nullptr;
	HeadMesh = ConeAsset.Succeeded() ? ConeAsset.Object : nullptr;

	DescriptionText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DescriptionText"));
	DescriptionText->SetupAttachment(RootComponent);
	DescriptionText->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	DescriptionText->SetHorizontalAlignment(EHTA_Center);
	DescriptionText->SetVerticalAlignment(EVRTA_TextBottom);
	DescriptionText->SetWorldSize(16.f);
	DescriptionText->SetTextRenderColor(FColor::White);
	DescriptionText->SetText(FText::GetEmpty());
}

void AVectorMathDemoController::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RunFrame();
}

void AVectorMathDemoController::BeginPlay()
{
	Super::BeginPlay();
	EnsureControlWidget();
	RunFrame();
}

void AVectorMathDemoController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bAnimate && !bWasAnimating)
	{
		OnAnimationStarted();
	}
	bWasAnimating = bAnimate;

	if (bAnimate)
	{
		AnimateParameters(DeltaSeconds);
	}

	RunFrame();
	FaceCameraTowardsDescription();
}

void AVectorMathDemoController::RunFrame()
{
	Calculate();
	Visualize();

	if (DescriptionText)
	{
		DescriptionText->SetText(FText::FromString(CurrentTrace));
	}
	if (ControlWidget)
	{
		ControlWidget->SetDescription(CurrentTrace);
	}
}

void AVectorMathDemoController::FaceCameraTowardsDescription()
{
	if (!DescriptionText)
	{
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(World, 0))
		{
			const FVector ToCamera = CameraManager->GetCameraLocation() - DescriptionText->GetComponentLocation();
			if (!ToCamera.IsNearlyZero())
			{
				DescriptionText->SetWorldRotation(ToCamera.Rotation());
			}
		}
	}
}

void AVectorMathDemoController::UpdateVectorVisual(FName Id, const FVector& Start, const FVector& End, const FLinearColor& Color)
{
	FVectorMathVisualHandles& Handles = VectorVisuals.FindOrAdd(Id);

	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (Length < KINDA_SMALL_NUMBER)
	{
		if (Handles.Shaft) { Handles.Shaft->SetVisibility(false); }
		if (Handles.Head) { Handles.Head->SetVisibility(false); }
		return;
	}

	if (!Handles.Shaft)
	{
		Handles.Shaft = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Handles.Shaft->SetupAttachment(RootComponent);
		Handles.Shaft->RegisterComponent();
		Handles.Shaft->SetStaticMesh(ShaftMesh);
		Handles.Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Handles.Shaft->SetCastShadow(false);
		Handles.Shaft->SetMobility(EComponentMobility::Movable);
	}
	if (!Handles.Head)
	{
		Handles.Head = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Handles.Head->SetupAttachment(RootComponent);
		Handles.Head->RegisterComponent();
		Handles.Head->SetStaticMesh(HeadMesh);
		Handles.Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Handles.Head->SetCastShadow(false);
		Handles.Head->SetMobility(EComponentMobility::Movable);
	}

	Handles.Shaft->SetVisibility(true);
	Handles.Head->SetVisibility(true);

	const FVector Direction = Delta / Length;
	const FQuat AlignRotation = FQuat::FindBetweenVectors(FVector::UpVector, Direction);

	const float HeadLength = FMath::Min(20.f, Length * 0.25f);
	const float ShaftLength = FMath::Max(Length - HeadLength, 1.f);

	// Engine basic shapes (Cylinder/Cone) are ~100uu tall along local Z, ~100uu across.
	const float ShaftRadiusScale = 0.04f;
	const float HeadRadiusScale = 0.09f;

	Handles.Shaft->SetWorldLocation(Start + Direction * (ShaftLength * 0.5f));
	Handles.Shaft->SetWorldRotation(AlignRotation);
	Handles.Shaft->SetWorldScale3D(FVector(ShaftRadiusScale, ShaftRadiusScale, ShaftLength / 100.f));

	Handles.Head->SetWorldLocation(Start + Direction * (ShaftLength + HeadLength * 0.5f));
	Handles.Head->SetWorldRotation(AlignRotation);
	Handles.Head->SetWorldScale3D(FVector(HeadRadiusScale, HeadRadiusScale, HeadLength / 100.f));

	if (UMaterialInstanceDynamic* ShaftMID = Handles.Shaft->CreateAndSetMaterialInstanceDynamic(0))
	{
		ShaftMID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	if (UMaterialInstanceDynamic* HeadMID = Handles.Head->CreateAndSetMaterialInstanceDynamic(0))
	{
		HeadMID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AVectorMathDemoController::EnsureControlWidget()
{
	if (ControlWidget)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	ControlWidget = CreateWidget<UVectorMathControlWidget>(PC, UVectorMathControlWidget::StaticClass());
	if (!ControlWidget)
	{
		return;
	}

	ControlWidget->AddToViewport();
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(ControlWidget->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f));
		CanvasSlot->SetAlignment(FVector2D(0.f, 0.f));
		CanvasSlot->SetPosition(FVector2D(24.f, 24.f));
		CanvasSlot->SetAutoSize(true);
	}

	ControlWidget->AddSliderRow(FText::FromString(TEXT("Speed")), 0.f, 180.f, AnimationSpeed,
		[this](float NewValue)
		{
			AnimationSpeed = NewValue;
		});

	PlayPauseButton = ControlWidget->AddButtonRow(FText::FromString(bAnimate ? TEXT("Pause") : TEXT("Play")),
		[this]()
		{
			bAnimate = !bAnimate;
			if (ControlWidget && PlayPauseButton)
			{
				ControlWidget->SetButtonLabel(PlayPauseButton, FText::FromString(bAnimate ? TEXT("Pause") : TEXT("Play")));
			}
		});

	BuildFunctionControls(ControlWidget);
}

void AVectorMathDemoController::AddHandleControls(UVectorMathControlWidget* Widget, AVectorMathInputActor* Handle, const FText& Label, EVectorMathHandleAspect Aspects)
{
	if (!Widget || !Handle)
	{
		return;
	}

	const FString LabelStr = Label.ToString();

	if (EnumHasAnyFlags(Aspects, EVectorMathHandleAspect::Position))
	{
		const FVector Offset = Handle->GetActorLocation() - GetActorLocation();
		const float CurrentLength = Offset.Size();
		const float CurrentYaw = Offset.Rotation().Yaw;

		Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" Length")), 10.f, 500.f, CurrentLength,
			[this, Handle](float NewLength)
			{
				FVector Current = Handle->GetActorLocation() - GetActorLocation();
				FVector Dir = Current.GetSafeNormal();
				if (Dir.IsNearlyZero())
				{
					Dir = FVector::ForwardVector;
				}
				Handle->SetActorLocation(GetActorLocation() + Dir * NewLength);
			});

		Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" Yaw")), -180.f, 180.f, CurrentYaw,
			[this, Handle](float NewYaw)
			{
				const FVector Current = Handle->GetActorLocation() - GetActorLocation();
				const float CurLength = Current.Size();
				const float CurPitch = Current.Rotation().Pitch;
				const FRotator NewRot(CurPitch, NewYaw, 0.f);
				Handle->SetActorLocation(GetActorLocation() + NewRot.Vector() * CurLength);
			});
	}

	if (EnumHasAnyFlags(Aspects, EVectorMathHandleAspect::Direction))
	{
		Widget->AddSliderRow(FText::FromString(LabelStr + TEXT(" Facing Yaw")), -180.f, 180.f, Handle->GetActorRotation().Yaw,
			[Handle](float NewYaw)
			{
				FRotator Rot = Handle->GetActorRotation();
				Rot.Yaw = NewYaw;
				Handle->SetActorRotation(Rot);
			});
	}
}
