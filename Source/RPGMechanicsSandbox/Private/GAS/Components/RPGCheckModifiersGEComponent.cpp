#include "GAS/Components/RPGCheckModifiersGEComponent.h"

#if WITH_EDITOR

#include "Checks/RPGCheckModifierValidation.h"
#include "GameplayEffect.h"
#include "Misc/DataValidation.h"

EDataValidationResult URPGCheckModifiersGEComponent::IsDataValid( class FDataValidationContext& Context ) const
{
    const auto SuperResult =  Super::IsDataValid( Context );
    
    bool bIsValid = true;
    
    // Проверка длительности
    if( const auto* Effect = GetTypedOuter<UGameplayEffect>(); 
        !Effect || Effect->DurationPolicy == EGameplayEffectDurationType::Instant )
    {
        Context.AddError( FText::FromString( TEXT( "RPG Check Modifiers require a "
                                                   "duration-based or infinite Gameplay Effect." ) ) );
        bIsValid = false;
    }
    
    // Валидация правил модификатора
    if( const auto Failure = RPGChecks::ValidateModifierRules( Rules ); 
        Failure.IsSet() )
    {
        const auto& Error = Failure.GetValue();
        
        const FString ErrorText = FString::Printf( TEXT( "Modifier validation failed. "
                  "Rule index: %d. Error: %s" ), Error.RuleIndex, RPGChecks::LexToString( Error.Error ) );
        Context.AddError( FText::FromString( ErrorText ) );
        bIsValid = false;
    }
    
    if( !bIsValid || SuperResult == EDataValidationResult::Invalid )
        return EDataValidationResult::Invalid;
    
    return EDataValidationResult::Valid;
}// IsDataValid


#endif

