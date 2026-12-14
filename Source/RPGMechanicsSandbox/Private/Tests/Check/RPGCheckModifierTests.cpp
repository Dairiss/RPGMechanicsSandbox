#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Checks/RPGCheckModifierValidation.h"
#include "Checks/RPGCheckModifierTypes.h"
#include "GameplayTags/RPGGameplayTags.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckModifierRuleValidationTest, "RPGMechanicsSandbox.CheckModifiers.RuleValidation",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckModifierRuleValidationTest::RunTest( const FString& Parameters )
{
    using EError = ERPGCheckModifierValidationError;
    using EType = ERPGModifierType;

    FRPGCheckModifierRule ValidRule;

    ValidRule.RuleId = FName( TEXT( "TestModifier" ) );
    ValidRule.Type = EType::Status;
    ValidRule.Value = -1;
    ValidRule.ApplicabilityQuery = FGameplayTagQuery::MakeQuery_MatchTag( RPGTags::Check );

    TestFalse( TEXT( "Valid rule" ), RPGChecks::ValidateModifierRule( ValidRule ).IsSet() );

    const auto VerifyError = [this]( const FString& Name, const FRPGCheckModifierRule& Rule, EError ExpectedError )
    {
        if( const auto Error = RPGChecks::ValidateModifierRule( Rule ); 
            TestTrue( Name + TEXT( " - Has error" ), Error.IsSet() ) )
            TestEqual( Name + TEXT( " - Error value" ), Error.GetValue(), ExpectedError );        
    };

    // Test 1 Пропущен RuleId
    {
        auto Rule = ValidRule;
        Rule.RuleId = NAME_None;

        VerifyError( TEXT( "Missing RuleId" ), Rule, EError::MissingRuleId );
    }

    // Test 2 Неправильный тип модификатора
    {
        auto Rule = ValidRule;
        Rule.Type = static_cast<EType>( 255 );

        VerifyError( TEXT( "Invalid modifier type" ), Rule, EError::InvalidModifierType );
    }

    // Test 3 Положительный Untyped
    {
        auto Rule = ValidRule;
        Rule.Type = EType::Untyped;
        Rule.Value = 1;

        VerifyError( TEXT( "Positive Untyped modifier" ), Rule, EError::PositiveUntypedModifier );
    }

    // Test 4 Пустая очередь
    {
        auto Rule = ValidRule;
        Rule.ApplicabilityQuery = FGameplayTagQuery{};

        VerifyError( TEXT( "Empty applicability query" ), Rule, EError::EmptyApplicabilityQuery );
    }

    // Test 5 Отрицательный Untyped
    {
        auto Rule = ValidRule;
        Rule.Type = EType::Untyped;
        Rule.Value = -2;

        TestFalse( TEXT( "Negative Untyped is valid" ), RPGChecks::ValidateModifierRule( Rule ).IsSet() );
    }

    // Test 6 Нулевой модификатор
    {
        auto Rule = ValidRule;
        Rule.Value = 0;

        TestFalse( TEXT( "Zero modifier is valid" ), RPGChecks::ValidateModifierRule( Rule ).IsSet() );
    }
    return true;
}// FRPGCheckModifierRuleValidationTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckModifierApplicabilityTest, "RPGMechanicsSandbox.CheckModifiers.Applicability",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckModifierApplicabilityTest::RunTest( const FString& Parameters )
{
    FGameplayTagContainer ThieveryTags;
    ThieveryTags.AddTag( RPGTags::Check_Skill_Thievery );
    ThieveryTags.AddTag( RPGTags::Check_Attribute_Dexterity );

    FGameplayTagContainer AthleticsTags;
    AthleticsTags.AddTag( RPGTags::Check_Skill_Athletics );
    AthleticsTags.AddTag( RPGTags::Check_Attribute_Strength );

    struct FTestCase
    {
        FString Name;
        FGameplayTag QueryTag;

        bool bExpectedThievery;
        bool bExpectedAthletics;
    };

    const FTestCase TestCases[]
    {
        { TEXT( "All checks" ), RPGTags::Check, true, true },
        { TEXT( "Skill checks" ), RPGTags::Check_Skill,true, true },
        { TEXT( "Dexterity checks" ), RPGTags::Check_Attribute_Dexterity, true, 
            false },
        { TEXT( "Strength checks" ), RPGTags::Check_Attribute_Strength, false, 
            true },
        { TEXT( "Thievery checks" ), RPGTags::Check_Skill_Thievery, true, 
            false },
        { TEXT( "Athletics checks" ), RPGTags::Check_Skill_Athletics, false, 
            true }
    };

    for( const auto& TestCase : TestCases )
    {
        const auto Query = FGameplayTagQuery::MakeQuery_MatchTag( TestCase.QueryTag );

        TestFalse( TestCase.Name + TEXT( " - Query is empty" ), Query.IsEmpty() );
        TestEqual( TestCase.Name + TEXT( " - Thievery" ), Query.Matches( ThieveryTags ),
            TestCase.bExpectedThievery );
        TestEqual( TestCase.Name + TEXT( " - Athletics" ), Query.Matches( AthleticsTags ),
            TestCase.bExpectedAthletics );
    }

    // Thievery + Dexterity.
    FGameplayTagContainer RequiredTags;
    RequiredTags.AddTag( RPGTags::Check_Skill_Thievery );
    RequiredTags.AddTag( RPGTags::Check_Attribute_Dexterity );

    const auto CompoundQuery = FGameplayTagQuery::MakeQuery_MatchAllTags( RequiredTags );

    TestTrue( TEXT( "Compound query - Thievery" ), CompoundQuery.Matches( ThieveryTags ) );
    TestFalse( TEXT( "Compound query - Athletics" ), CompoundQuery.Matches( AthleticsTags ) );

    FGameplayTagContainer PartialMatch;
    PartialMatch.AddTag( RPGTags::Check_Skill_Thievery );

    TestFalse( TEXT( "Compound query - Missing attribute" ), CompoundQuery.Matches( PartialMatch ) );

    return true;
}// FRPGCheckModifierApplicabilityTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckModifierRulesValidationTest, "RPGMechanicsSandbox.CheckModifiers.RulesValidation",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckModifierRulesValidationTest::RunTest(
    const FString& Parameters )
{
    using EError = ERPGCheckModifierValidationError;
    using EType = ERPGModifierType;

    const auto CreateRule = []( const FName RuleId, const EType Type, const int32 Value, const FGameplayTag QueryTag )
    {
        FRPGCheckModifierRule Rule;

        Rule.RuleId = RuleId;
        Rule.Type = Type;
        Rule.Value = Value;

        Rule.ApplicabilityQuery = FGameplayTagQuery::MakeQuery_MatchTag( QueryTag );

        return Rule;
    };

    const auto VerifyError = [this]( const FString& Name, const TArray<FRPGCheckModifierRule>& Rules, 
        EError ExpectedError, int32 ExpectedIndex )
    {
        const auto Result = RPGChecks::ValidateModifierRules( Rules );

        if( !TestTrue( Name + TEXT( " - Has error" ), Result.IsSet() ) )        
            return;        

        const auto& Failure = Result.GetValue();

        TestEqual( Name + TEXT( " - Error" ), Failure.Error,ExpectedError );
        TestEqual( Name + TEXT( " - Rule index" ), Failure.RuleIndex, ExpectedIndex );
    };

    const TArray<FRPGCheckModifierRule> ValidRules
    {
        CreateRule( FName( TEXT( "FrightenedPenalty" ) ), EType::Status, -1, RPGTags::Check ),
        CreateRule( FName( TEXT( "ClumsyPenalty" ) ), EType::Status, -2,
            RPGTags::Check_Attribute_Dexterity )
    };

    // Test 1 Валидные правила
    TestFalse( TEXT( "Valid rules" ),RPGChecks::ValidateModifierRules( ValidRules ).IsSet() );

    // Test 2 Пустые правила
    VerifyError( TEXT( "Empty rules" ), {}, EError::EmptyRules, INDEX_NONE );

    // Test 3 Дублирующийся RuleId
    {
        auto Rules = ValidRules;
        Rules.Add( ValidRules[0] );

        VerifyError( TEXT( "Duplicate RuleId" ), Rules, EError::DuplicateRuleId, 2 );
    }

    // Test 4 Невалидное правило
    {
        auto Rules = ValidRules;
        Rules[1].ApplicabilityQuery = FGameplayTagQuery{};

        VerifyError( TEXT( "Invalid second rule" ), Rules, EError::EmptyApplicabilityQuery, 1 );
    }

    // Test 5 Одинаковые значения с разными ID валидны
    {
        auto Rules = ValidRules;

        Rules[1] = Rules[0];
        Rules[1].RuleId = FName( TEXT( "AnotherPenalty" ) );

        TestFalse( TEXT( "Same modifiers with different IDs" ), 
            RPGChecks::ValidateModifierRules( Rules ).IsSet() );
    }
    
    return true;
}// FRPGCheckModifierRulesValidationTest::RunTest

#endif