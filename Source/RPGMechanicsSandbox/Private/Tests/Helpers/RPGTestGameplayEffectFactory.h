#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreTypes.h"
#include "Containers/Array.h"
#include "ActiveGameplayEffectHandle.h"

#include "Checks/RPGCheckModifierTypes.h"

class UGameplayEffect;
class UAbilitySystemComponent;


class FRPGTestGameplayEffectFactory final
{
public:

    static FRPGCheckModifierRule CreateRule( FName RuleId, ERPGModifierType Type, int32 Value, FGameplayTag QueryTag );

    static FRPGCheckModifierRule CreateRule( FName RuleId, ERPGModifierType Type, int32 Value, 
        const FGameplayTagQuery& Query );

    static UGameplayEffect* CreateEffect( TArray<FRPGCheckModifierRule> Rules );

    static FActiveGameplayEffectHandle ApplyEffect( UAbilitySystemComponent& ASC, UGameplayEffect* Effect );
};

#endif