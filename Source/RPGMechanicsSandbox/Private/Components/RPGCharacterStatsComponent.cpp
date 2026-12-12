#include "Components/RPGCharacterStatsComponent.h"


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
    if( !ProficiencyTag.IsValid() )
        return {};
    
    const ERPGProficiencyRank* Rank = Proficiencies.Find( ProficiencyTag );
    if( !Rank )
        return {};

    switch( *Rank )
    {
        case ERPGProficiencyRank::Untrained:
        case ERPGProficiencyRank::Trained:
        case ERPGProficiencyRank::Expert:
        case ERPGProficiencyRank::Master:
        case ERPGProficiencyRank::Legendary:
            return *Rank;
        default:
            return {};
    }
}// TryGetProficiencyRank
