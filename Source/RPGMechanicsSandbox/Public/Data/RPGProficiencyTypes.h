#pragma once

#include "CoreTypes.h"
#include "UObject/ObjectMacros.h"
#include "RPGProficiencyTypes.generated.h"

UENUM(BlueprintType)
enum class ERPGProficiencyRank : uint8 
{
    Untrained = 0,
    Trained = 1,
    Expert = 2,
    Master = 3,
    Legendary = 4
};
