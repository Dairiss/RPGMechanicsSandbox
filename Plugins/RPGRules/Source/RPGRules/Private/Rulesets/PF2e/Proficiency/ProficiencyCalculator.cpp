#include "Rulesets/PF2e/Proficiency/ProficiencyCalculator.h"
#include "Rulesets/PF2e/PF2eConstants.h"

namespace PF2e
{
    TOptional<int32> FProficiencyCalculator::TryCalculateBonus( int32 CharacterLevel, EProficiencyRank Rank )
    {
        if( !IsValidCharacterLevel( CharacterLevel ) )
            return {};

        using enum EProficiencyRank;
        switch( Rank )
        {            
            case Untrained:
                return 0;
            case Trained:
            case Expert:
            case Master:
            case Legendary:
                return TOptional<int32>( CharacterLevel + static_cast<int32>( Rank ) * Constants::ProficiencyBonusPerRank );
            default:
                return {};            
        }
    }// ProficiencyCalculator::TryCalculateBonus
}

