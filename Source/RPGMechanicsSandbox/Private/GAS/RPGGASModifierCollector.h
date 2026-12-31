#pragma once

#include "AbilitySystemComponent.h"
#include "Containers/Array.h"
#include "Templates/ValueOrError.h"
#include "Containers/UnrealString.h"

#include "Checks/RPGCheckModifierTypes.h"
#include "Checks/RPGCheckModifierValidation.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"

class UAbilitySystemComponent;
struct FRPGCheckContext;

struct FRPGCollectedCheckModifiers
{
    TArray<PF2e::FModifier> Modifiers;
    TArray<FRPGModifierSourceSnapshot> Sources;
};

struct FRPGGASModifierCollectionError
{
    FString EffectName;
    FRPGCheckModifierValidationFailure Failure;
};

using FRPGGASModifierCollectionResult = TValueOrError<FRPGCollectedCheckModifiers, FRPGGASModifierCollectionError>;

namespace RPGChecks
{
    FRPGGASModifierCollectionResult CollectGASModifiers( const UAbilitySystemComponent& AbilitySystem, 
        const FRPGCheckContext& Context );
}
