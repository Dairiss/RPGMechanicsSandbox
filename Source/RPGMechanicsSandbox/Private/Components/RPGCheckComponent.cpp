#include "Components/RPGCheckComponent.h"

#include "Components/RPGCharacterStatsComponent.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "RulesBridge/RPGRulesConversion.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"

URPGCheckComponent::URPGCheckComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}// URPGCheckComponent

FRPGPrepareCheckResult URPGCheckComponent::PrepareSkillCheck( const URPGSkillDefinition* SkillDefinition,
    int32 DifficultyClass ) const
{
    using EError = ERPGCheckPreparationError;
    
    if(!IsValid( SkillDefinition ) )
        return MakeError( EError::MissingSkillDefinition );
    
    if( !SkillDefinition->ProficiencyTag.IsValid() ||
        !SkillDefinition->CheckTag.IsValid() )
        return MakeError( EError::InvalidSkillDefinition );
    
    const AActor* Owner = GetOwner();
    
    if( !IsValid( Owner ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto* Stats = Owner->FindComponentByClass<URPGCharacterStatsComponent>();
    
    if( !IsValid( Stats ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto AttributeModifier = Stats->TryGetAttributeModifier( SkillDefinition->DefaultAttribute );
    
    if( !AttributeModifier.IsSet() )
        return MakeError( EError::InvalidAttribute );
    
    const auto ProficiencyRank = Stats->TryGetProficiencyRank( SkillDefinition->ProficiencyTag );
    
    if( !ProficiencyRank.IsSet() )
        return MakeError( EError::MissingOrInvalidProficiency );
    
    const auto CoreRank = RPGRulesConversion::TryToCore( ProficiencyRank.GetValue() );
    
    if( !CoreRank.IsSet() )
        return MakeError( EError::InvalidProficiencyMapping );
    
    PF2e::FCheckRequest Request
    {
        .CharacterLevel = Stats->GetCharacterLevel(),
        .AttributeModifier = AttributeModifier.GetValue(),
        .ProficiencyRank = CoreRank.GetValue(),
        .DifficultyClass = DifficultyClass,
        .Modifiers = {}
    };
    
    return MakeValue( MoveTemp( Request ) );
}//PrepareSkillCheck

