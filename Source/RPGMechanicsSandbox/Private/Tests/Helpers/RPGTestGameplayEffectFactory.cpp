#include "Tests/Helpers/RPGTestGameplayEffectFactory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

#include "GAS/Components/RPGCheckModifiersGEComponent.h"

#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"


FRPGCheckModifierRule FRPGTestGameplayEffectFactory::CreateRule( const FName RuleId, const ERPGModifierType Type,
    const int32 Value, const FGameplayTag QueryTag )
{
    return CreateRule( RuleId, Type, Value, FGameplayTagQuery::MakeQuery_MatchTag( QueryTag ) );
}// CreateRule

FRPGCheckModifierRule FRPGTestGameplayEffectFactory::CreateRule( const FName RuleId, const ERPGModifierType Type,
    const int32 Value, const FGameplayTagQuery& Query )
{
    return FRPGCheckModifierRule
    {
        .RuleId = RuleId,
        .Type = Type,
        .Value = Value,
        .ApplicabilityQuery = Query
    };
}// CreateRule

UGameplayEffect* FRPGTestGameplayEffectFactory::CreateEffect( TArray<FRPGCheckModifierRule> Rules )
{
    auto* Effect = NewObject<UGameplayEffect>( GetTransientPackage() );
    Effect->DurationPolicy = EGameplayEffectDurationType::Infinite;
    auto& Component = Effect->AddComponent<URPGCheckModifiersGEComponent>();
    Component.Rules = MoveTemp( Rules );

    return Effect;
}// CreateEffect

FActiveGameplayEffectHandle FRPGTestGameplayEffectFactory::ApplyEffect( UAbilitySystemComponent& ASC, 
    UGameplayEffect* Effect )
{
    return ASC.ApplyGameplayEffectToSelf( Effect, 1.0f, ASC.MakeEffectContext() );
}// ApplyEffect

#endif