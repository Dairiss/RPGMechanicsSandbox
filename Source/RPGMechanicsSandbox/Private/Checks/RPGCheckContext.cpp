#include "Checks/RPGCheckContext.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"

namespace 
{
    FGameplayTag GetAttributeCheckTag( ERPGAttribute Attribute )
    {
        using enum ERPGAttribute;

        switch( Attribute )
        {
            case Strength:
                return RPGTags::Check_Attribute_Strength;
            case Dexterity:
                return RPGTags::Check_Attribute_Dexterity;
            case Constitution:
                return RPGTags::Check_Attribute_Constitution;
            case Intelligence:
                return RPGTags::Check_Attribute_Intelligence;
            case Wisdom:
                return RPGTags::Check_Attribute_Wisdom;
            case Charisma:
                return RPGTags::Check_Attribute_Charisma;
        }
        
        return {};
    }// GetAttributeCheckTag
}

namespace RPGChecks
{
    FRPGCheckContextResult BuildSkillCheckContext( const URPGSkillDefinition* SkillDefinition  )
    {
        using EError = ERPGCheckPreparationError;
        
        if( !IsValid( SkillDefinition ) )
            return MakeError( EError::MissingSkillDefinition );
        
        if( !RPGTags::IsSkillProficiencyTag( SkillDefinition->ProficiencyTag ) || 
            !RPGTags::IsSkillCheckTag( SkillDefinition->CheckTag ) )
            return MakeError( EError::InvalidSkillDefinition );
        
        const FGameplayTag AttributeTag = GetAttributeCheckTag( SkillDefinition->DefaultAttribute );
        
        if( !AttributeTag.IsValid() )
            return MakeError( EError::InvalidAttribute );
        
        FRPGCheckContext Context
        {
            .ProficiencyTag = SkillDefinition->ProficiencyTag,
            .PrimaryCheckTag = SkillDefinition->CheckTag,
            .Attribute = SkillDefinition->DefaultAttribute,
            .CheckTags = {}
        };
        
        Context.CheckTags.AddTag( Context.PrimaryCheckTag );
        Context.CheckTags.AddTag( AttributeTag );
        
        return MakeValue( MoveTemp( Context ) );        
    }// BuildSkillCheckContext
}
