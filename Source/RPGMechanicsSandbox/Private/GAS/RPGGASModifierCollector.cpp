#include "GAS/RPGGASModifierCollector.h"

#include "GameplayEffect.h"
#include "AbilitySystemComponent.h"
#include "IAssetTools.h"
#include "Templates/UnrealTemplate.h"

#include "Checks/RPGCheckContext.h"
#include "RulesBridge/RPGRulesConversion.h"
#include "GAS/Components/RPGCheckModifiersGEComponent.h"


namespace RPGChecks
{
    FRPGGASModifierCollectionResult CollectGASModifiers( const UAbilitySystemComponent& AbilitySystem,
        const FRPGCheckContext& Context )
    {
        TArray<PF2e::FModifier> Modifiers;
        
        // Получаем идентификаторы всех активных эффектов
        const auto EffectHandles = AbilitySystem.GetActiveEffects( FGameplayEffectQuery{} );
        
        for( const auto& Handle : EffectHandles )
        {
            // Получаем конкретный экземпляр эффекта
            const auto* ActiveEffect = AbilitySystem.GetActiveGameplayEffect( Handle );
            
            if( !ActiveEffect || ActiveEffect->bIsInhibited || ActiveEffect->IsPendingRemove )
                continue;
            
            // Получаем определение Gameplay Effect
            const UGameplayEffect* Definition = ActiveEffect->Spec.Def.Get();
            
            if( !Definition )
                continue;
            
            // Ищем наш компонент в определении эффекта
            const auto* ModifierComponent = Definition->FindComponent<URPGCheckModifiersGEComponent>();
            
            if( !ModifierComponent )
                continue;
            
            const auto& Rules = ModifierComponent->GetRules();
            
            // Проверяем конфигурацию массива правил
            if( const auto Failure = ValidateModifierRules( Rules );
                Failure.IsSet() )
                return MakeError( FRPGGASModifierCollectionError
                        {
                            .EffectName = Definition->GetName(),
                            .Failure = Failure.GetValue()
                        } );
            
            // Собираем применимые модификаторы
            for( int32 Index = 0; Index < Rules.Num(); ++Index )
            {
                const auto& Rule = Rules[Index];
                
                if( !Rule.ApplicabilityQuery.Matches( Context.CheckTags ) )
                    continue;
                
                const auto CoreType = RPGRulesConversion::TryToCore( Rule.Type );
                
                if( !CoreType.IsSet() )
                    return MakeError( FRPGGASModifierCollectionError
                            {
                                .EffectName = Definition->GetName(),
                                .Failure = 
                             {
                                    .Error = ERPGCheckModifierValidationError::InvalidModifierType,
                                    .RuleIndex = Index
                                }
                            });                
                
                PF2e::FModifier Modifier
                {
                    .Type = CoreType.GetValue(),
                    .Value = Rule.Value,
                    .Source = FString::Printf( TEXT( "%s:%s" ), *Definition->GetName(), *Rule.RuleId.ToString() )
                };
                
                Modifiers.Add( MoveTemp( Modifier ) );
            }
        }
        
        return MakeValue( MoveTemp( Modifiers ) );
    }// CollectGASModifiers
}
