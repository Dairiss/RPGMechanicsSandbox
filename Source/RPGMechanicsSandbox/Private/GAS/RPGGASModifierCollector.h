#pragma once

#include "AbilitySystemComponent.h"
#include "Containers/Array.h"
#include "Templates/ValueOrError.h"
#include "Containers/UnrealString.h"

#include "Checks/RPGCheckModifierValidation.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"

class UAbilitySystemComponent;
struct FRPGCheckContext;


struct FRPGGASModifierCollectionError
{
    FString EffectName;
    FRPGCheckModifierValidationFailure Failure;
};

using FRPGGASModifierCollectionResult = TValueOrError<TArray<PF2e::FModifier>, FRPGGASModifierCollectionError>;

namespace RPGChecks
{
    FRPGGASModifierCollectionResult CollectGASModifiers( const UAbilitySystemComponent& AbilitySystem, 
        const FRPGCheckContext& Context );
}
