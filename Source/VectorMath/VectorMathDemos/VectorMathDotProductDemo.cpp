#include "VectorMathDotProductDemo.h"
#include "VectorMathInputActor.h"
#include "VectorMathControlWidget.h"

AVectorMathDotProductDemo::AVectorMathDotProductDemo()
{
}

void AVectorMathDotProductDemo::OnConstruction(const FTransform& Transform)
{
	UWorld* World = GetWorld();
	if (World && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (!PointA)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			PointA = World->SpawnActor<AVectorMathInputActor>(GetActorLocation() + FVector(200.f, 0.f, 0.f), FRotator::ZeroRotator, SpawnParams);
			if (PointA)
			{
				PointA->HandleColor = FLinearColor::Red;
				PointA->DisplayLabel = TEXT("A");
				PointA->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
		if (!PointB)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			PointB = World->SpawnActor<AVectorMathInputActor>(GetActorLocation() + FVector(0.f, 200.f, 100.f), FRotator::ZeroRotator, SpawnParams);
			if (PointB)
			{
				PointB->HandleColor = FLinearColor::Blue;
				PointB->DisplayLabel = TEXT("B");
				PointB->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
			}
		}
	}

	Super::OnConstruction(Transform);
}

void AVectorMathDotProductDemo::Calculate()
{
	if (!PointA || !PointB)
	{
		SetTrace(TEXT("Assign PointA and PointB to see the dot product trace."));
		CachedVectorA = CachedVectorB = FVector::ZeroVector;
		CachedDot = 0.f;
		return;
	}

	const FVector Origin = GetActorLocation();
	CachedVectorA = PointA->GetActorLocation() - Origin;
	CachedVectorB = PointB->GetActorLocation() - Origin;

	const float TermX = CachedVectorA.X * CachedVectorB.X;
	const float TermY = CachedVectorA.Y * CachedVectorB.Y;
	const float TermZ = CachedVectorA.Z * CachedVectorB.Z;
	CachedDot = TermX + TermY + TermZ;

	const float MagA = CachedVectorA.Size();
	const float MagB = CachedVectorB.Size();
	const float Denominator = MagA * MagB;
	const float CosTheta = Denominator > KINDA_SMALL_NUMBER ? FMath::Clamp(CachedDot / Denominator, -1.f, 1.f) : 0.f;
	const float ThetaDegrees = FMath::RadiansToDegrees(FMath::Acos(CosTheta));

	FString Relation;
	if (FMath::IsNearlyZero(ThetaDegrees - 90.f, 1.f))
	{
		Relation = TEXT("perpendicular");
	}
	else if (CachedDot > 0.f)
	{
		Relation = TEXT("same general direction");
	}
	else
	{
		Relation = TEXT("opposite general direction");
	}

	SetTrace(FString::Printf(
		TEXT("Dot Product\n")
		TEXT("A = (%.0f, %.0f, %.0f)   |A| = %.1f\n")
		TEXT("B = (%.0f, %.0f, %.0f)   |B| = %.1f\n")
		TEXT("A·B = Ax*Bx + Ay*By + Az*Bz\n")
		TEXT("    = %.0f + %.0f + %.0f = %.1f\n")
		TEXT("cos(θ) = A·B / (|A||B|) = %.2f\n")
		TEXT("θ = %.1f°  ->  %s"),
		CachedVectorA.X, CachedVectorA.Y, CachedVectorA.Z, MagA,
		CachedVectorB.X, CachedVectorB.Y, CachedVectorB.Z, MagB,
		TermX, TermY, TermZ, CachedDot,
		CosTheta, ThetaDegrees, *Relation));
}

void AVectorMathDotProductDemo::Visualize()
{
	if (!PointA || !PointB)
	{
		return;
	}

	const FVector Origin = GetActorLocation();

	UpdateVectorVisual(TEXT("A"), Origin, PointA->GetActorLocation(), FLinearColor::Red);
	UpdateVectorVisual(TEXT("B"), Origin, PointB->GetActorLocation(), FLinearColor::Blue);

	const float MagBSq = CachedVectorB.SizeSquared();
	if (MagBSq > KINDA_SMALL_NUMBER)
	{
		const FVector Projection = Origin + CachedVectorB * (CachedDot / MagBSq);
		UpdateVectorVisual(TEXT("Proj"), Origin, Projection, FLinearColor::Green);
	}
}

void AVectorMathDotProductDemo::OnAnimationStarted()
{
	if (PointB)
	{
		BaseOffsetB = PointB->GetActorLocation() - GetActorLocation();
		AnglePhaseDegrees = 0.f;
	}
}

void AVectorMathDotProductDemo::AnimateParameters(float DeltaSeconds)
{
	if (!PointB)
	{
		return;
	}

	AnglePhaseDegrees = FMath::Fmod(AnglePhaseDegrees + AnimationSpeed * DeltaSeconds, 360.f);

	const FVector Axis = AnimationAxis.IsNearlyZero() ? FVector::UpVector : AnimationAxis.GetSafeNormal();
	const FVector NewOffset = BaseOffsetB.RotateAngleAxis(AnglePhaseDegrees, Axis);
	PointB->SetActorLocation(GetActorLocation() + NewOffset);
}

void AVectorMathDotProductDemo::BuildFunctionControls(UVectorMathControlWidget* Widget)
{
	AddHandleControls(Widget, PointA, FText::FromString(TEXT("A")), EVectorMathHandleAspect::Position);
	AddHandleControls(Widget, PointB, FText::FromString(TEXT("B")), EVectorMathHandleAspect::Position);
}
