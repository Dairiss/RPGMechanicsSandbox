#pragma once

#include "Misc/Optional.h"
#include "Data/RPGProficiencyTypes.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"

enum class ERPGModifierType : uint8;

namespace RPGRulesConversion
{
    TOptional<PF2e::EProficiencyRank> TryToCore( ERPGProficiencyRank Rank );
    
    TOptional<PF2e::EModifierType> TryToCore( ERPGModifierType Type );
}
