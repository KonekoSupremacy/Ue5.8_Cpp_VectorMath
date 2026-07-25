#include "VectorMathDotProductDemo.h"

#include "VectorMathControlWidget.h"
#include "Components/StaticMeshComponent.h"

AVectorMathDotProductDemo::AVectorMathDotProductDemo() {
	const FVectorMathPointHandleComponents A = CreatePointHandle(TEXT("PointA"), VectorA.GetSafeNormal() * DisplayLength, FLinearColor::Red, TEXT("A"));
	PointAMarker = A.Marker;
	PointALabel = A.Label;
	RegisterBillboardLabel(PointALabel);

	const FVectorMathPointHandleComponents B = CreatePointHandle(TEXT("PointB"), BaseVectorB.GetSafeNormal() * DisplayLength, FLinearColor::Blue, TEXT("B"));
	PointBMarker = B.Marker;
	PointBLabel = B.Label;
	RegisterBillboardLabel(PointBLabel);
}

void AVectorMathDotProductDemo::Calculate() {
	if (!bAnimate) {
		AnglePhaseDegrees = 0.f;
	}

	const FVector Axis = AnimationAxis.IsNearlyZero() ? FVector::UpVector : AnimationAxis.GetSafeNormal();
	const FVector DirA = VectorA.GetSafeNormal();
	CachedVectorB = BaseVectorB.GetSafeNormal().RotateAngleAxis(AnglePhaseDegrees, Axis);

	if (PointAMarker) { PointAMarker->SetRelativeLocation(DirA * DisplayLength); }
	if (PointBMarker) { PointBMarker->SetRelativeLocation(CachedVectorB * DisplayLength); }

	const float TermX = DirA.X * CachedVectorB.X;
	const float TermY = DirA.Y * CachedVectorB.Y;
	const float TermZ = DirA.Z * CachedVectorB.Z;
	CachedDot = FMath::Clamp(TermX + TermY + TermZ, -1.f, 1.f);

	// Both are unit vectors, so the dot product IS cos(theta) directly - no magnitude division needed.
	const float ThetaDegrees = FMath::RadiansToDegrees(FMath::Acos(CachedDot));

	FString Relation;
	if (FMath::IsNearlyZero(ThetaDegrees - 90.f, 1.f)) {
		Relation = TEXT("perpendicular");
	} else if (CachedDot > 0.f) {
		Relation = TEXT("same general direction");
	} else {
		Relation = TEXT("opposite general direction");
	}

	SetResult(FString::Printf(TEXT("A · B = %.2f"), CachedDot), FLinearColor(1.f, 0.85f, 0.1f));

	SetTrace(FString::Printf(
		TEXT("A = (%.2f, %.2f, %.2f)\n")
		TEXT("B = (%.2f, %.2f, %.2f)\n")
		TEXT("Ax*Bx + Ay*By + Az*Bz = %.2f + %.2f + %.2f\n")
		TEXT("θ = %.1f°  ->  %s"),
		DirA.X, DirA.Y, DirA.Z,
		CachedVectorB.X, CachedVectorB.Y, CachedVectorB.Z,
		TermX, TermY, TermZ,
		ThetaDegrees, *Relation));
}

void AVectorMathDotProductDemo::Visualize() {
	ApplyPointMesh(PointAMarker, FLinearColor::Red);
	ApplyPointMesh(PointBMarker, FLinearColor::Blue);

	const FVector Origin = GetActorLocation();
	const FVector DirA = VectorA.GetSafeNormal();

	UpdateVectorVisual(TEXT("A"), Origin, GetWorldOffset(DirA * DisplayLength), FLinearColor::Red);
	UpdateVectorVisual(TEXT("B"), Origin, GetWorldOffset(CachedVectorB * DisplayLength), FLinearColor::Blue);

	if (bAnimate) {
		DrawOrbitPreview(TEXT("BOrbit"), BaseVectorB.GetSafeNormal() * DisplayLength, AnimationAxis, FLinearColor(0.6f, 0.6f, 0.6f, 1.f));
	}
}

void AVectorMathDotProductDemo::AnimateParameters(float DeltaSeconds) {
	AnglePhaseDegrees = FMath::Fmod(AnglePhaseDegrees + AnimationSpeed * DeltaSeconds, 360.f);
}

void AVectorMathDotProductDemo::BuildFunctionControls(UVectorMathControlWidget* Widget) {
	AddDirectionControls(Widget, FText::FromString(TEXT("A")),
		[this]() { return VectorA; },
		[this](FVector NewValue) { VectorA = NewValue; });

	AddDirectionControls(Widget, FText::FromString(TEXT("B")),
		[this]() { return BaseVectorB; },
		[this](FVector NewValue) { BaseVectorB = NewValue; });
}
