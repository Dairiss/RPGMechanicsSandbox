#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyCalculator.h"

using PF2e::EProficiencyRank;
using PF2e::FProficiencyCalculator;

// Test 1 базовая проверка определения результата
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FProficiencyCalculatorBaseTest, "RPGRules.PF2e.Proficiency.Base",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FProficiencyCalculatorBaseTest::RunTest( const FString& Parameters )
{
    using EType = EProficiencyRank;
    struct FTestCase
    {
        int32 CharacterLevel;
        EProficiencyRank Rank;
        int32 ExpectedResult;
    };
    
    const FTestCase TestCases[]
{
    {1, EType::Untrained, 0},
    {5, EType::Untrained, 0},
    {10, EType::Untrained, 0},
    {20, EType::Untrained, 0},
    {1, EType::Trained, 3},
    {5, EType::Trained, 7},
    {10, EType::Trained, 12},
    {20, EType::Trained, 22},
    {1, EType::Expert, 5},
    {5, EType::Expert, 9},
    {10, EType::Expert, 14},
    {20, EType::Expert, 24},
    {1, EType::Master, 7},
    {5, EType::Master, 11},
    {10, EType::Master, 16},
    {20, EType::Master, 26},
    {1, EType::Legendary, 9},
    {5, EType::Legendary, 13},
    {10, EType::Legendary, 18},
    {20, EType::Legendary, 28}        
};

    for( const auto& TestCase : TestCases )
    {
        const FString TestCaseName = FString::Printf( TEXT( "Level: %d, Rank: %d" ),
        TestCase.CharacterLevel, static_cast<int32>( TestCase.Rank ) );
        
        const auto Result = FProficiencyCalculator::TryCalculateBonus( TestCase.CharacterLevel, TestCase.Rank );
        
        if( !TestTrue( TestCaseName + TEXT( " - Result exists" ), Result.IsSet() ) )
            continue;

        TestEqual( TestCaseName +  TEXT( "Expected Bonus " ), Result.GetValue(), TestCase.ExpectedResult );        
    }	
    return true;
}// FProficiencyCalculatorBaseTest::RunTest


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FProficiencyCalculatorInvalidLevelTest, "RPGRules.PF2e.Proficiency.Invalid.Level",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FProficiencyCalculatorInvalidLevelTest::RunTest( const FString& Parameters )
{
    using EType = EProficiencyRank;
    struct FTestCase
    {
        int32 CharacterLevel;
        EProficiencyRank Rank;
        bool ExpectedResult;
    };
    
    const FTestCase TestCases[]
    {
        {MIN_int32, EType::Trained, false },
        {-1, EType::Trained, false },
        {0, EType::Trained, false },
        {1, EType::Trained, true },
        {2, EType::Trained, true },
        {19, EType::Trained, true },
        {20, EType::Trained, true },
        {21, EType::Trained, false },
        {MAX_int32, EType::Trained, false },
        { 0,  EType::Untrained, false },
        { 1,  EType::Untrained, true  },
        { 20, EType::Untrained, true  },
        { 21, EType::Untrained, false }
    };
    
    for( const auto& TestCase : TestCases )
    {
        const auto Result = FProficiencyCalculator::TryCalculateBonus( TestCase.CharacterLevel, TestCase.Rank );
        TestEqual( TEXT( "Expected Result " ), Result.IsSet(), TestCase.ExpectedResult ); 
    }
    return true;
}// FProficiencyCalculatorInvalidLevelTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FProficiencyCalculatorInvalidRankTest, "RPGRules.PF2e.Proficiency.Invalid.Rank",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FProficiencyCalculatorInvalidRankTest::RunTest( const FString& Parameters )
{
    using EType = EProficiencyRank;
    struct FTestCase
    {
        int32 CharacterLevel;
        EProficiencyRank Rank;
        bool ExpectedResult;
    };
    
    const FTestCase TestCases[]
    {
        {1, EType::Untrained, true },
        {1, EType::Trained, true },
        {1, EType::Expert, true },
        {1, EType::Master, true },
        {1, EType::Legendary, true },
        {1, static_cast<EProficiencyRank>(5), false },
        {1, static_cast<EProficiencyRank>(255), false }    
    };
    
    for( const auto& TestCase : TestCases )
    {
        const auto Result = FProficiencyCalculator::TryCalculateBonus( TestCase.CharacterLevel, TestCase.Rank );
        TestEqual( TEXT( "Expected Result " ), Result.IsSet(), TestCase.ExpectedResult ); 
    }
    return true;
}// FProficiencyCalculatorInvalidRankTest::RunTest

#endif
