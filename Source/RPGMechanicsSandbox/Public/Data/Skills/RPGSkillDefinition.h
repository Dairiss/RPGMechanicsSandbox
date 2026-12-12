#pragma once

#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Internationalization/Text.h"
#include "Data/RPGCharacterStatsTypes.h"

#include "RPGSkillDefinition.generated.h"

UCLASS( BlueprintType )
class RPGMECHANICSSANDBOX_API URPGSkillDefinition : public UDataAsset
{
    GENERATED_BODY()
    
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill", meta = ( Categories = "Proficiency.Skill") )
    FGameplayTag ProficiencyTag;
    
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Skill", meta = ( Categories = "Check.Skill") )
    FGameplayTag CheckTag;
    
    UPROPERTY( EditDefaultsOnly, BlueprintReadOnly, Category = "Skill" )
    FText DisplayName;
    
    UPROPERTY( EditDefaultsOnly, BlueprintReadOnly, Category = "Skill" )
    ERPGAttribute DefaultAttribute = ERPGAttribute::Intelligence;
};
