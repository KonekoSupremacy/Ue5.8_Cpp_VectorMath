#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumClassFlags.h"
#include "VectorMathTypes.generated.h"

/** Which aspects of an AVectorMathInputActor's transform a given demo function cares about. */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EVectorMathHandleAspect : uint8
{
	None      = 0 UMETA(Hidden),
	Position  = 1 << 0,
	Direction = 1 << 1,
	Scale     = 1 << 2,
};
ENUM_CLASS_FLAGS(EVectorMathHandleAspect)
