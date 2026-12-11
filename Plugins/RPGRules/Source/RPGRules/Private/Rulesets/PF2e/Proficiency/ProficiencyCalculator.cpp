// Fill out your copyright notice in the Description page of Project Settings.


#include "Rulesets/PF2e/Proficiency/ProficiencyCalculator.h"

namespace PF2e
{
    TOptional<int32> FProficiencyCalculator::TryCalculateBonus( int32 CharacterLevel, EProficiencyRank Rank )
    {
        if( !IsValidLevel( CharacterLevel ) )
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
                return TOptional<int32>( CharacterLevel + static_cast<int32>( Rank ) * 2);
            default:
                return {};            
        }
    }// ProficiencyCalculator::TryCalculateBonus

    bool FProficiencyCalculator::IsValidLevel( int32 CharacterLevel )
    {
        return ( CharacterLevel >= MinCharacterLevel && CharacterLevel <= MaxCharacterLevel );
    }// ProficiencyCalculator::IsValidLevel
}

