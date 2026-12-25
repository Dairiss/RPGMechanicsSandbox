#include "GameplayTags/RPGGameplayTags.h"

namespace 
{
    bool IsStrictChildTag( FGameplayTag Tag, FGameplayTag Paretnt )
    {
        return Tag.MatchesTag( Paretnt ) && !Tag.MatchesTagExact( Paretnt );
    }
}


namespace RPGTags
{
    // Gameplay Events
    UE_DEFINE_GAMEPLAY_TAG( Event_Interaction_PickLock, "Event.Interaction.PickLock" );
    
    // Proficiency
    UE_DEFINE_GAMEPLAY_TAG( Proficiency, "Proficiency" );
    UE_DEFINE_GAMEPLAY_TAG( Proficiency_Skill, "Proficiency.Skill" );
    UE_DEFINE_GAMEPLAY_TAG( Proficiency_Skill_Thievery, "Proficiency.Skill.Thievery" );
    UE_DEFINE_GAMEPLAY_TAG( Proficiency_Skill_Athletics, "Proficiency.Skill.Athletics" );

    // Check
    UE_DEFINE_GAMEPLAY_TAG( Check, "Check" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Skill, "Check.Skill" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute, "Check.Attribute" );

    // Skill checks
    UE_DEFINE_GAMEPLAY_TAG( Check_Skill_Thievery, "Check.Skill.Thievery" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Skill_Athletics, "Check.Skill.Athletics" );

    // Attribute checks
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Strength, "Check.Attribute.Strength" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Dexterity, "Check.Attribute.Dexterity" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Constitution, "Check.Attribute.Constitution" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Intelligence, "Check.Attribute.Intelligence" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Wisdom, "Check.Attribute.Wisdom" );
    UE_DEFINE_GAMEPLAY_TAG( Check_Attribute_Charisma, "Check.Attribute.Charisma" );
    
    bool IsProficiencyTag( FGameplayTag Tag )
    {
        return IsStrictChildTag( Tag, Proficiency ) && !Tag.MatchesTagExact( Proficiency_Skill );
    }// IsProficiencyTag
    
    bool IsSkillProficiencyTag( FGameplayTag Tag )
    {
        return IsStrictChildTag( Tag, Proficiency_Skill );
    }// IsSkillProficiencyTag
    
    bool IsSkillCheckTag( FGameplayTag Tag )
    {
        return IsStrictChildTag( Tag, Check_Skill );
    }//IsSkillCheckTag
}