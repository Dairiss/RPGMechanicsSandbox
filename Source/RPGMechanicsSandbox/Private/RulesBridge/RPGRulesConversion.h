#pragma once

#include "Misc/Optional.h"
#include "Data/RPGProficiencyTypes.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"

namespace RPGRulesConversion
{
    TOptional<PF2e::EProficiencyRank> TryToCore( ERPGProficiencyRank Rank );
}
