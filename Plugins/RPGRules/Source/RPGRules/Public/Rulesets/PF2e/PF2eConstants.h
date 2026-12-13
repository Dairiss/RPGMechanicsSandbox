#pragma once
#include "CoreTypes.h"

namespace PF2e
{
    namespace Constants
    {
        inline constexpr int32 MinCharacterLevel = 1;
        inline constexpr int32 MaxCharacterLevel = 20;
        
        inline constexpr int32 ProficiencyBonusPerRank = 2;
        
        inline constexpr int32 CheckDiceSides = 20;
        inline constexpr int32 NaturalOne = 1;
        inline constexpr int32 NaturalTwenty = CheckDiceSides;
        
        inline constexpr int32 CriticalDegreeThreshold = 10;
    }
    
    constexpr bool IsValidCharacterLevel( int32 Level )
    {
        return Level >= Constants::MinCharacterLevel && 
               Level <= Constants::MaxCharacterLevel;
    }
    
    constexpr bool IsValidNaturalRoll( int32 Roll )
    {
        return Roll >= Constants::NaturalOne &&
               Roll <= Constants::NaturalTwenty;
    }
}
