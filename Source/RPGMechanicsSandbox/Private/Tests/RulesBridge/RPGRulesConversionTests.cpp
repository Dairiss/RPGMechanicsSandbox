#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/Optional.h"

#include "RulesBridge/RPGRulesConversion.h"
#include "Data/RPGProficiencyTypes.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
    FRPGRulesBridgeProficiencyConversionTest, "RPGMechanicsSandBox.RulesBridge.ProficiencyConversion",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGRulesBridgeProficiencyConversionTest::RunTest( const FString& Parameters )
{
    using enum ERPGProficiencyRank;
    using FCoreRank = PF2e::EProficiencyRank;
    
    struct FTestCase
    {
        FString Name;
        ERPGProficiencyRank Rank;
        FCoreRank ExpectedRank;
        bool ExpectedSet;
    };
    
    const FTestCase TestCases[] =
    {
        {TEXT( "Untrained" ),Untrained, FCoreRank::Untrained, true },
        {TEXT( "Trained" ),Trained, FCoreRank::Trained, true },
        {TEXT( "Expert" ),Expert, FCoreRank::Expert, true },
        {TEXT( "Master" ),Master, FCoreRank::Master, true },
        {TEXT( "Legendary" ),Legendary, FCoreRank::Legendary, true },
        {TEXT( "Wrong Rank 5" ),static_cast<ERPGProficiencyRank>( 5 ), {}, false },
        {TEXT( "Wrong Rank 255" ),static_cast<ERPGProficiencyRank>( 255 ), {}, false }
    };
    
    for( const auto& TestCase : TestCases )
    {
        const auto Result = RPGRulesConversion::TryToCore( TestCase.Rank );
        
        if( !TestEqual( TestCase.Name + TEXT( " - Result exist" ), Result.IsSet(), TestCase.ExpectedSet ) )
            continue;
        
        if( Result.IsSet() )
            TestEqual( TestCase.Name + TEXT( " - Expected Rank" ), Result.GetValue(), TestCase.ExpectedRank );
    }
    
    return true;
}// FRPGRulesBridgeProficiencyConversionTest::RunTest

#endif
