#pragma once

#include "CoreTypes.h"
#include "Containers/Map.h"
#include "GameplayTagContainer.h"

#include "Data/RPGProficiencyTypes.h"
#include "Data/RPGCharacterStatsTypes.h"

struct  FRPGCharacterStatsData
{
    int32 CharacterLevel = 1;
    FRPGAttributeModifiers AttributeModifiers;
    TMap<FGameplayTag, ERPGProficiencyRank> Proficiencies;
};
