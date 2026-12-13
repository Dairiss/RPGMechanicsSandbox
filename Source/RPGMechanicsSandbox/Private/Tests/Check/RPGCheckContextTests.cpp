#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

#include "Checks/RPGCheckContext.h"
#include "GameplayTags/RPGGameplayTags.h"
#include "Data/Skills/RPGSkillDefinition.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckContextValidSkillTest, "RPGMechanicsSandbox.CheckContext.ValidSkill",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGCheckContextValidSkillTest::RunTest(
    const FString& Parameters )
{
    using EAttribute = ERPGAttribute;

    auto* SkillDefinition = NewObject<URPGSkillDefinition>();

    if( !TestNotNull( TEXT( "Skill definition" ), SkillDefinition ) )    
        return false;
    
    SkillDefinition->ProficiencyTag = RPGTags::Proficiency_Skill_Thievery;
    SkillDefinition->CheckTag = RPGTags::Check_Skill_Thievery;

    struct FTestCase
    {
        FString Name;
        EAttribute Attribute;
        FGameplayTag ExpectedTag;
    };

    const FTestCase TestCases[]
    {
        { TEXT( "Strength" ), EAttribute::Strength, RPGTags::Check_Attribute_Strength },
        { TEXT( "Dexterity" ), EAttribute::Dexterity, RPGTags::Check_Attribute_Dexterity  },
        { TEXT( "Constitution" ), EAttribute::Constitution, 
            RPGTags::Check_Attribute_Constitution },
        { TEXT( "Intelligence" ), EAttribute::Intelligence, 
            RPGTags::Check_Attribute_Intelligence },
        { TEXT( "Wisdom" ), EAttribute::Wisdom, RPGTags::Check_Attribute_Wisdom },
        { TEXT( "Charisma" ), EAttribute::Charisma, RPGTags::Check_Attribute_Charisma }
    };

    for( const auto& TestCase : TestCases )
    {
        SkillDefinition->DefaultAttribute = TestCase.Attribute;
        const auto Result = RPGChecks::BuildSkillCheckContext( SkillDefinition );
        TestFalse( TestCase.Name + TEXT( " - Has error" ), Result.HasError() );

        if( !TestTrue( TestCase.Name + TEXT( " - Has value" ), Result.HasValue() ) )        
            continue;        

        const auto& Context = Result.GetValue();

        TestEqual( TestCase.Name + TEXT( " - Proficiency tag" ), Context.ProficiencyTag,
            SkillDefinition->ProficiencyTag );
        TestEqual( TestCase.Name + TEXT( " - Primary check tag" ), Context.PrimaryCheckTag,
            SkillDefinition->CheckTag );
        TestEqual( TestCase.Name + TEXT( " - Attribute" ), Context.Attribute,
            TestCase.Attribute );
        TestEqual( TestCase.Name + TEXT( " - Explicit tags count" ),
            Context.CheckTags.Num(), 2 );
        TestTrue(TestCase.Name + TEXT( " - Skill tag" ),
            Context.CheckTags.HasTagExact( RPGTags::Check_Skill_Thievery ) );
        TestTrue( TestCase.Name + TEXT( " - Attribute tag" ),
            Context.CheckTags.HasTagExact( TestCase.ExpectedTag ) );
        TestTrue( TestCase.Name + TEXT( " - Parent check tag" ),
            Context.CheckTags.HasTag( RPGTags::Check ) );
        TestTrue( TestCase.Name + TEXT( " - Parent skill tag" ),
            Context.CheckTags.HasTag( RPGTags::Check_Skill ) );
        TestFalse( TestCase.Name + TEXT( " - Explicit parent tag" ),
            Context.CheckTags.HasTagExact( RPGTags::Check ) );
        TestFalse( TestCase.Name + TEXT( " - No proficiency tag" ),
            Context.CheckTags.HasTag( RPGTags::Proficiency ) );
        TestFalse( TestCase.Name + TEXT( " - Unrelated skill" ), 
            Context.CheckTags.HasTag( RPGTags::Check_Skill_Athletics ) );
    }

    return true;
}// FRPGCheckContextValidSkillTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckContextInvalidSkillTest, "RPGMechanicsSandbox.CheckContext.InvalidSkill",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckContextInvalidSkillTest::RunTest(
    const FString& Parameters )
{
    using EError = ERPGCheckPreparationError;
    using EAttribute = ERPGAttribute;


    const auto VerifyError = [this]( const FString& Name, const FRPGCheckContextResult& Result, EError ExpectedError )
    {
        TestFalse( Name + TEXT( " - Has value" ), Result.HasValue() );
        if( !TestTrue( Name + TEXT( " - Has error" ), Result.HasError() ) )        
            return;        

        TestEqual( Name + TEXT( " - Error value" ), Result.GetError(), ExpectedError );
    };


    VerifyError( TEXT( "Missing skill definition" ), RPGChecks::BuildSkillCheckContext( nullptr ),
        EError::MissingSkillDefinition );


    auto* SkillDefinition = NewObject<URPGSkillDefinition>();

    if( !TestNotNull( TEXT( "Skill definition" ), SkillDefinition ) )    
        return false;
    
    struct FTestCase
    {
        FString Name;

        FGameplayTag ProficiencyTag;
        FGameplayTag CheckTag;

        EAttribute Attribute;

        EError ExpectedError;
    };

    const FTestCase TestCases[]
    {
        { TEXT( "Missing proficiency tag" ), {}, RPGTags::Check_Skill_Thievery,
            EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Missing check tag" ), RPGTags::Proficiency_Skill_Thievery, {},
            EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Wrong proficiency category" ), RPGTags::Check_Skill_Thievery,
            RPGTags::Check_Skill_Thievery, EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Wrong check category" ), RPGTags::Proficiency_Skill_Thievery,
            RPGTags::Check_Attribute_Dexterity, EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Parent proficiency tag" ), RPGTags::Proficiency_Skill, RPGTags::Check_Skill_Thievery,
            EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Parent check tag" ), RPGTags::Proficiency_Skill_Thievery, RPGTags::Check_Skill,
            EAttribute::Dexterity, EError::InvalidSkillDefinition },
        { TEXT( "Invalid attribute" ), RPGTags::Proficiency_Skill_Thievery, RPGTags::Check_Skill_Thievery,
            static_cast<EAttribute>( 255 ), EError::InvalidAttribute }
    };

    for( const auto& TestCase : TestCases )
    {
        SkillDefinition->ProficiencyTag = TestCase.ProficiencyTag;
        SkillDefinition->CheckTag = TestCase.CheckTag;
        SkillDefinition->DefaultAttribute = TestCase.Attribute;

        VerifyError( TestCase.Name, RPGChecks::BuildSkillCheckContext( SkillDefinition ), TestCase.ExpectedError );
    }

    return true;
}// FRPGCheckContextInvalidSkillTest::RunTest

#endif
