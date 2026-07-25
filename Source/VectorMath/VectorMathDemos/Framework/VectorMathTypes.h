#pragma once

#include "CoreMinimal.h"

// Forward Declarations
class UMeshComponent;
class UMaterialInterface;

namespace VectorMathVisuals {
	/** Assigns ColorableMaterial (if set) to Component's slot 0 and tints it via its "Color" vector param. */
	void ApplyHandleColor(UMeshComponent* Component, UMaterialInterface* ColorableMaterial, const FLinearColor& Color);
}
