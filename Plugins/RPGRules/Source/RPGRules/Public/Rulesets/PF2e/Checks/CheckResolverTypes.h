#pragma once

#include "CoreTypes.h"
#include "Containers/Array.h"
#include "Templates/ValueOrError.h"

#include "Rulesets/PF2e/Checks/CheckTypes.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"

namespace PF2e
{
    enum class ECheckResolveError : uint8
    {
        InvalidProficiencyInput,
        ModifierResolutionFailed,
        DiceRollFailed,
        TotalOutOfRange,
        DegreeResolutionFailed
    };
    
    RPGRULES_API const TCHAR* LexToString( ECheckResolveError Error );
    
    
    struct RPGRULES_API FCheckRequest
    {
        int32 CharacterLevel = 1;
        int32 AttributeModifier = 0;
        EProficiencyRank ProficiencyRank = EProficiencyRank::Untrained;
        int32 DifficultyClass = 0;
        TArray<FModifier> Modifiers;
    };
    
    struct RPGRULES_API FCheckResult
    {
        int32 NaturalRoll = 0;
        int32 AttributeModifier = 0;
        int32 ProficiencyBonus = 0;
        int32 DifficultyClass = 0;
        int32 TotalResult = 0;
        FModifierResolutionResult ModifierResolution;
        FDegreeOfSuccessResult DegreeOfSuccess;
    };
    
    using FCheckResolveResult = TValueOrError<FCheckResult, ECheckResolveError>;
}
