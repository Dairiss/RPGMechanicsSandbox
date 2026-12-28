#pragma once

#include "CoreTypes.h"
#include "UObject/ObjectMacros.h"
#include "RPGThievesToolkitTypes.generated.h"

UENUM( BlueprintType )
enum class ERPGThievesToolkitState : uint8 
{
    Missing = 0,
    Ready = 1,
    Broken = 2
};
