#include "Components/RPGCharacterStatsComponent.h"

#include "Data/RPGCharacterStatsData.h"
#include "Rulesets/PF2e/PF2eConstants.h"
#include "GameplayTags/RPGGameplayTags.h"

namespace
{
    bool IsValidProficiencyRank( ERPGProficiencyRank Rank )
    {
        using enum ERPGProficiencyRank;

        switch( Rank )
        {
            case Untrained:
            case Trained:
            case Expert:
            case Master:
            case Legendary:
                return true;
        }

        return false;
    }
}

URPGCharacterStatsComponent::URPGCharacterStatsComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}// URPGCharacterStatsComponent

int32 URPGCharacterStatsComponent::GetCharacterLevel() const
{
    return CharacterLevel;
}// GetCharacterLevel

TOptional<int32> URPGCharacterStatsComponent::TryGetAttributeModifier( ERPGAttribute Attribute ) const
{
    return AttributeModifiers.TryGetModifier( Attribute );
}// TryGetAttributeModifier

TOptional<ERPGProficiencyRank> URPGCharacterStatsComponent::TryGetProficiencyRank( FGameplayTag ProficiencyTag ) const
{
    if( !RPGTags::IsProficiencyTag( ProficiencyTag ))
        return {};
    
    const ERPGProficiencyRank* Rank = Proficiencies.Find( ProficiencyTag );
    if( !Rank || !IsValidProficiencyRank( *Rank ) )
        return {};
    
    return *Rank;
}// TryGetProficiencyRank

bool URPGCharacterStatsComponent::TryApplyStatsData( const FRPGCharacterStatsData& Data )
{
    if( !PF2e::IsValidCharacterLevel( Data.CharacterLevel ) )
        return false;

    for( const auto& Entry : Data.Proficiencies )
    {
        if( !RPGTags::IsProficiencyTag( Entry.Key ) || !IsValidProficiencyRank( Entry.Value ) )
            return false;
    }
    
    CharacterLevel = Data.CharacterLevel;
    AttributeModifiers = Data.AttributeModifiers;
    Proficiencies = Data.Proficiencies;
       
    return true;
}// TryApplyStatsData
