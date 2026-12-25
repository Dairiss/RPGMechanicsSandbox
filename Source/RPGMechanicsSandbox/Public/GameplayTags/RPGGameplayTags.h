#pragma once

#include "NativeGameplayTags.h"

namespace RPGTags
{
    // Gameplay Events
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Event_Interaction_PickLock );
    
    //Proficiency
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Proficiency );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Proficiency_Skill );
    
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Proficiency_Skill_Athletics ); 
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Proficiency_Skill_Thievery );
 
    //Check
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Skill );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute );
    
    //Skill check
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Skill_Athletics );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Skill_Thievery );
    
    //Attribute check
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Strength );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Dexterity );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Constitution );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Intelligence );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Wisdom );
    UE_DECLARE_GAMEPLAY_TAG_EXTERN( Check_Attribute_Charisma );
    
    //Tag validation
    bool IsProficiencyTag( FGameplayTag Tag );
    bool IsSkillProficiencyTag( FGameplayTag Tag );
    bool IsSkillCheckTag( FGameplayTag Tag );
}
