#include "VectorMathInputActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

AVectorMathInputActor::AVectorMathInputActor()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	MarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MarkerMesh"));
	MarkerMesh->SetupAttachment(RootComponent);
	MarkerMesh->SetRelativeScale3D(FVector(0.3f));
	MarkerMesh->SetMobility(EComponentMobility::Movable);
	MarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MarkerMesh->SetCastShadow(false);
	if (SphereMeshAsset.Succeeded())
	{
		MarkerMesh->SetStaticMesh(SphereMeshAsset.Object);
	}

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextBottom);
	Label->SetWorldSize(24.f);
	Label->SetText(FText::FromString(DisplayLabel));
}

void AVectorMathInputActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshVisuals();
}

void AVectorMathInputActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshVisuals();
	FaceCameraTowardsLabel();
}

void AVectorMathInputActor::RefreshVisuals()
{
	if (Label)
	{
		Label->SetText(FText::FromString(DisplayLabel));
		Label->SetTextRenderColor(HandleColor.ToFColor(true));
	}

	if (MarkerMesh)
	{
		if (UMaterialInstanceDynamic* MID = MarkerMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), HandleColor);
		}
	}
}

void AVectorMathInputActor::FaceCameraTowardsLabel()
{
	if (!Label)
	{
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(World, 0))
		{
			const FVector ToCamera = CameraManager->GetCameraLocation() - Label->GetComponentLocation();
			if (!ToCamera.IsNearlyZero())
			{
				Label->SetWorldRotation(ToCamera.Rotation());
			}
		}
	}
}
