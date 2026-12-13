#pragma once

#include "GameplayTagContainer.h"
#include "Components/RPGCheckTypes.h"
#include "Data/RPGCharacterStatsTypes.h"

class URPGSkillDefinition;

struct FRPGCheckContext
{
    FGameplayTag ProficiencyTag;
    FGameplayTag PrimaryCheckTag;
    ERPGAttribute Attribute = ERPGAttribute::Intelligence;
    FGameplayTagContainer CheckTags;
};

using FRPGCheckContextResult = TValueOrError<FRPGCheckContext, ERPGCheckPreparationError>;

namespace RPGChecks
{
    FRPGCheckContextResult BuildSkillCheckContext( const URPGSkillDefinition* SkillDefinition );
}
