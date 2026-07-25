#include "VectorMathTypes.h"

#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void VectorMathVisuals::ApplyHandleColor(UMeshComponent* Component, UMaterialInterface* ColorableMaterial, const FLinearColor& Color) {
	if (!Component) {
		return;
	}
	constexpr auto ColorParam = TEXT("Color");
	// Reuse the dynamic instance once created
	if (UMaterialInstanceDynamic* ExistingMID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0))) {
		ExistingMID->SetVectorParameterValue(ColorParam, Color);
		return;
	}

	if (ColorableMaterial) {
		Component->SetMaterial(0, ColorableMaterial);
	}

	if (UMaterialInstanceDynamic* NewMID = Component->CreateAndSetMaterialInstanceDynamic(0)) {
		NewMID->SetVectorParameterValue(ColorParam, Color);
	}
}
