#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/Helpers/ScriptedRandomSource.h"
#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"
#include "Rulesets/PF2e/Checks/CheckResolver.h"

using PF2e::FCheckRequest;
using PF2e::EDegreeOfSuccess;
using PF2e::EProficiencyRank;
using PF2e::FCheckResolver;
using PF2e::EModifierType;
using PF2e::FModifier;

// Test 1 базовая проверка определения результата
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverBaseTest, "RPGRules.PF2e.CheckResolver.Base",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverBaseTest::RunTest( const FString& Parameters )
{
    using EType = EProficiencyRank;
    struct FTestCase
    {
        FString Name;

        FCheckRequest Request;

        int32 NaturalRoll;
        int32 ExpectedProficiencyBonus;
        int32 ExpectedTotal;

        EDegreeOfSuccess ExpectedBaseDegree;
        EDegreeOfSuccess ExpectedFinalDegree;
    };
    
    const FTestCase TestCases[]
{
    {TEXT( "Critical Failure" ), {5, 4, EType::Expert, 25 }, 
        2, 9, 15, 
        EDegreeOfSuccess::CriticalFailure, EDegreeOfSuccess:: CriticalFailure }, 
    {TEXT("Failure" ), {5, 4, EType::Expert, 20 }, 
5, 9, 18, 
EDegreeOfSuccess::Failure, EDegreeOfSuccess::Failure}, 
    {TEXT( "Success" ), {5, 4, EType::Expert, 20 }, 
12, 9, 25, 
EDegreeOfSuccess::Success, EDegreeOfSuccess::Success }, 
    {TEXT( "Critical Success" ), {5, 3, EType::Expert, 20 }, 
18, 9, 30, 
EDegreeOfSuccess::CriticalSuccess, EDegreeOfSuccess::CriticalSuccess }, 
    {TEXT( "Natural Twenty" ), {1, 0, EType::Trained, 25 }, 
20, 3, 23, 
EDegreeOfSuccess::Failure, EDegreeOfSuccess::Success }, 
    {TEXT( "Natural One" ), {20, 1, EType::Legendary, 20 }, 
1, 28, 30, 
EDegreeOfSuccess::CriticalSuccess, EDegreeOfSuccess:: Success }, 
    {TEXT( "Untrained" ), {10, 3, EType::Untrained, 15 }, 
12, 0, 15, 
EDegreeOfSuccess::Success, EDegreeOfSuccess:: Success }, 
    {TEXT( "Negative Attribute" ), {1, -2, EType::Untrained, 10 }, 
10, 0, 8, 
EDegreeOfSuccess::Failure, EDegreeOfSuccess:: Failure }, 
};

    for( const auto& TestCase : TestCases )
    {
        FScriptedRandomSource Source( { TestCase.NaturalRoll } );
        const auto Result = FCheckResolver::TryResolve( TestCase.Request, Source );
        
        if( !TestTrue(TestCase.Name +  TEXT( " - Result exists" ), Result.IsSet() ) )
            continue;
        
        TestEqual( TestCase.Name + TEXT( " - Expected Natural Roll " ), Result.GetValue().NaturalRoll, 
            TestCase.NaturalRoll );  
        TestEqual( TestCase.Name + TEXT( " - Expected Attribute Modifier " ), Result.GetValue().AttributeModifier, 
            TestCase.Request.AttributeModifier );
        TestEqual( TestCase.Name + TEXT( " - Expected Proficiency Bonus " ), Result.GetValue().ProficiencyBonus, 
            TestCase.ExpectedProficiencyBonus );
        TestEqual( TestCase.Name + TEXT( " - Expected Difficulty Class " ), Result.GetValue().DifficultyClass, 
            TestCase.Request.DifficultyClass );
        TestEqual( TestCase.Name + TEXT( " - Expected Total Result " ), Result.GetValue().TotalResult, 
            TestCase.ExpectedTotal  );
        TestEqual( TestCase.Name + TEXT( " - Expected Total Modifier " ), Result.GetValue().ModifierResolution.TotalModifier, 
            0 );
        TestEqual( TestCase.Name + TEXT( " - Expected Entries Num " ), Result.GetValue().ModifierResolution.Entries.Num(), 
            TestCase.Request.Modifiers.Num() );
        TestEqual( TestCase.Name + TEXT( " - Expected Base Degree of Success " ), Result.GetValue().DegreeOfSuccess.BaseDegree, 
            TestCase.ExpectedBaseDegree );
        TestEqual(TestCase.Name +  TEXT( " - Expected Final Degree of Success " ), Result.GetValue().DegreeOfSuccess.FinalDegree, 
            TestCase.ExpectedFinalDegree );
        TestEqual( TestCase.Name + TEXT( " - Expected Source consumed counts " ), Source.GetConsumedCount(), 
            1 );      
    }	
    return true;
}// FCheckResolverBaseTest::RunTest


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverModifierStackingTest, "RPGRules.PF2e.CheckResolver.ModifierStacking",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverModifierStackingTest::RunTest( const FString& Parameters )
{
    FCheckRequest Request;

    Request.CharacterLevel = 5;
    Request.AttributeModifier = 4;
    Request.ProficiencyRank = EProficiencyRank::Expert;
    Request.DifficultyClass = 25;

    Request.Modifiers =
    {
        { EModifierType::Status, 1, TEXT( "Effect A" ) },
        { EModifierType::Status, 3, TEXT( "Effect B" ) },
        { EModifierType::Status, -2, TEXT( "Effect C" ) },
        { EModifierType::Item, 2, TEXT( "Effect D" ) },
        { EModifierType::Circumstance, 1, TEXT( "Effect E" ) },
        { EModifierType::Untyped, -1, TEXT( "Effect F" ) }
    };
    
    const TArray<bool> ExpectedApplied
    {
        false,
        true,
        true,
        true,
        true,
        true
    };

    FScriptedRandomSource Source( { 15 } );
    const auto Result = FCheckResolver::TryResolve( Request, Source );
    
    if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
        return false;
    
    const auto& Entries = Result->ModifierResolution.Entries;
    
    if( !TestEqual( TEXT( "Entries count" ), Entries.Num(), Request.Modifiers.Num() ) ||
        !TestEqual(TEXT( "Expected flags count" ),ExpectedApplied.Num(),Entries.Num() ) )   
        return false;

    for( int32 Ind = 0; Ind < ExpectedApplied.Num(); ++Ind )
    {
        const auto& Entry = Entries[Ind];
        const auto& ExpectedModifier = Request.Modifiers[Ind];
        const FString EntryName = FString::Printf( TEXT( "Modifier %d" ), Ind );

        TestEqual( EntryName + TEXT( " - Applied" ), Entry.bApplied, ExpectedApplied[Ind] );
        TestEqual( EntryName + TEXT( " - Type" ), static_cast<int32>( Entry.Modifier.Type ),
            static_cast<int32>( ExpectedModifier.Type ) );
        TestEqual( EntryName + TEXT( " - Value" ), Entry.Modifier.Value, ExpectedModifier.Value );
        TestEqual( EntryName + TEXT( " - Source" ), Entry.Modifier.Source, ExpectedModifier.Source );
    }
    
    TestEqual( TEXT( "Natural roll" ), Result->NaturalRoll, 15 );
    TestEqual( TEXT( "Attribute modifier" ), Result->AttributeModifier, 4 );
    TestEqual( TEXT( "Proficiency bonus" ), Result->ProficiencyBonus, 9 );
    TestEqual( TEXT( "Total modifier" ), Result->ModifierResolution.TotalModifier, 3 );
    TestEqual( TEXT( "Total result" ), Result->TotalResult, 31 );
    TestEqual( TEXT( "Difficulty class" ), Result->DifficultyClass, 25 );
    TestEqual( TEXT( "Base degree" ), static_cast<int32>( Result->DegreeOfSuccess.BaseDegree ),
        static_cast<int32>( EDegreeOfSuccess::Success ) );
    TestEqual(TEXT( "Final degree" ), static_cast<int32>( Result->DegreeOfSuccess.FinalDegree ),
        static_cast<int32>( EDegreeOfSuccess::Success ) );
    TestEqual( TEXT( "Consumed rolls" ), Source.GetConsumedCount(), 1 );
    return true;
}// FCheckResolverModifierStackingTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverInvalidRequestTest, "RPGRules.PF2e.CheckResolver.Invalid.Request",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverInvalidRequestTest::RunTest( const FString& Parameters )
{
    using EType = EProficiencyRank;
    
    const FCheckRequest TestCases[]
    {
        { 0, 0, EType::Trained, 10, {} },
        { 21, 0, EType::Trained, 10, {} },
        { -1, 0, EType::Untrained, 10, {} },

        { 1, 0, static_cast<EType>( 255 ), 10,{} },


        { 1, 0, EType::Untrained, 10, 
{{ EModifierType::Untyped, 2 } }
        },

        { 1, 0, EType::Untrained, 10,
            { { static_cast<EModifierType>( 255 ), 0 } } },

        { 1, 0, EType::Untrained, 10,
            {{ EModifierType::Circumstance, MAX_int32 },{ EModifierType::Item, MAX_int32 } } }
    };
    
    for( const auto& TestCase : TestCases )
    {
        FScriptedRandomSource Source( { 15 } );
        const auto Result = FCheckResolver::TryResolve( TestCase, Source );
        
        TestFalse( TEXT( "Invalid request rejected" ),Result.IsSet() );
        TestEqual( TEXT( "Random source was not consumed" ), Source.GetConsumedCount(), 0 ); 
    }
    return true;
}// FCheckResolverInvalidRequestTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverRandomSourceTest, "RPGRules.PF2e.CheckResolver.RandomSource",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverRandomSourceTest::RunTest( const FString& Parameters )
{
    struct FTestCase
    {
        FString Name;
        TArray<int32> Source;
        bool ExpectedSet;
        int32 ConsumedCount;
    };
    
    const FTestCase TestCases[]
    {
        { TEXT( "Minimum roll" ), { 1 }, true, 1 },
        { TEXT( "Maximum roll" ), { 20 }, true, 1 },
        { TEXT( "Zero roll" ), { 0 }, false, 1 },
        { TEXT( "Above maximum" ), { 21 }, false, 1 },
        { TEXT( "Negative roll" ), { -1 }, false, 1 },
        { TEXT( "Exhausted source" ), {}, false, 0 }
    };

    const FCheckRequest Request = {1,0,EProficiencyRank::Untrained,10, {} };    
    for( const auto& TestCase : TestCases )
    {
        FScriptedRandomSource Source( TestCase.Source );
        const auto Result = FCheckResolver::TryResolve( Request, Source );
        TestEqual( TestCase.Name + TEXT( " - Expected Set" ),Result.IsSet(), TestCase.ExpectedSet );
        TestEqual( TestCase.Name + TEXT( " - Consumed rolls" ), Source.GetConsumedCount(), 
            TestCase.ConsumedCount );         
    }
    
    return true;
}// FCheckResolverRandomSourceTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverOverflowTest, "RPGRules.PF2e.CheckResolver.OverflowTest",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverOverflowTest::RunTest( const FString& Parameters )
{
    struct FTestCase
    {
        FString Name;

        int32 NaturalRoll;
        int32 AttributeModifier;

        TArray<FModifier> Modifiers;

        bool ExpectedSet;
        int32 ExpectedTotal;
    };
    
    const FTestCase TestCases[]
    {
        { TEXT( "Positive overflow" ),1, MAX_int32,
            {},false, 0 },
        {TEXT( "Negative overflow" ),1, MIN_int32,
            {{ EModifierType::Untyped, -2 } },
            false, 0 },
        { TEXT( "Maximum valid result" ), 1, MAX_int32 - 1,
            {}, true, MAX_int32 },
        { TEXT( "Minimum valid result" ), 1, MIN_int32,
            {{ EModifierType::Untyped, -1 } },
            true, MIN_int32 },
        { TEXT( "Intermediate overflow" ), 20, MAX_int32,
            { { EModifierType::Untyped, -20 } },
            true, MAX_int32 }
    };    
    
    for( const auto& TestCase : TestCases )
    {
        const FCheckRequest Request
        {
            .CharacterLevel = 1,
            .AttributeModifier = TestCase.AttributeModifier,
            .ProficiencyRank = EProficiencyRank::Untrained,
            .DifficultyClass = 20,
            .Modifiers = TestCase.Modifiers
        };

        FScriptedRandomSource Source({ TestCase.NaturalRoll } );

        const auto Result = FCheckResolver::TryResolve( Request, Source );

        TestEqual( TestCase.Name + TEXT( " - Consumed rolls" ), Source.GetConsumedCount(), 1 );

        if( !TestEqual( TestCase.Name + TEXT( " - Result exists" ), Result.IsSet(), TestCase.ExpectedSet ) )
            continue;

        if( Result.IsSet() )
            TestEqual( TestCase.Name + TEXT( " - Total result" ), Result->TotalResult, TestCase.ExpectedTotal );
    }
    
    return true;
}// FCheckResolverOverflowTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
    FCheckResolverDetailedErrorsTest, "RPGRules.PF2e.CheckResolver.DetailedErrors",
    EAutomationTestFlags::EditorContext | 
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverDetailedErrorsTest::RunTest( const FString& Parameters )
{
    using EError = PF2e::ECheckResolveError;
    using ERank = EProficiencyRank;
    using EType = EModifierType;
    
    struct FTestCase
    {
        FString Name;
        FCheckRequest Request;
        EError ExpectedError;
        int32 ExpectedConsumedCount;      
        TArray<int32> Source;
    };
    
    const FTestCase TestCases[] = 
    {
        {
            TEXT( "Level 0" ),
            { 0, 0, ERank::Untrained, 20 },
            EError::InvalidProficiencyInput,
            0,
            { 10 }
        },
        {
            TEXT( "Unknown Rank" ),
            {
                1, 0,
                static_cast<ERank>( 255 ), 20
            },
            EError::InvalidProficiencyInput,
            0,
            { 10 }
        },
        {
            TEXT( "Positive Untyped" ),
            {
                1, 0, ERank::Untrained, 20,
                {
                    { EType::Untyped, 1 }
                }
            },
            EError::ModifierResolutionFailed,
            0,
            { 10 }
        },
        {
            TEXT( "Overflow modifiers sum" ),
            {
                1, 0, ERank::Untrained, 20,
                {
                    { EType::Circumstance, MAX_int32 },
                    { EType::Item, 1 }
                }
            },
            EError::ModifierResolutionFailed,
            0,
            { 10 }
        },
        {
            TEXT( "Empty RNG source" ),
            { 1, 0, ERank::Untrained, 20 },
            EError::DiceRollFailed,
            0,
            {}
        },
        {
            TEXT( "RNG returns 21" ),
            { 1, 0, ERank::Untrained, 20 },
            EError::DiceRollFailed,
            1,
            { 21 }
        },
        {
            TEXT( "Positive overflow total sum" ),
            {
                1, MAX_int32, ERank::Untrained, 20
            },
            EError::TotalOutOfRange,
            1,
            { 1 }
        },
        {
            TEXT( "Negative overflow total sum" ),
            {
                1, MIN_int32, ERank::Untrained, 20,
                {
                    { EType::Circumstance, -11 }
                }
            },
            EError::TotalOutOfRange,
            1,
            { 10 }
        }   
    };
    
    for( const auto& TestCase : TestCases )
    {
        FScriptedRandomSource Source( TestCase.Source );

        const auto Result =
            FCheckResolver::Resolve(
                TestCase.Request, Source );

        TestEqual( TestCase.Name + TEXT( " - Expected consumed count" ), Source.GetConsumedCount(),
            TestCase.ExpectedConsumedCount );
        TestFalse( TestCase.Name + TEXT( " - No result value" ), Result.HasValue() );

        if( !TestTrue( TestCase.Name + TEXT( " - Result has error" ), Result.HasError() ) )        
            continue;        

        TestEqual( TestCase.Name + TEXT( " - Expected error" ), Result.GetError(), TestCase.ExpectedError );
    }
    
    return true;
}// FCheckResolverDetailedErrorsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverDetailedSuccessTest, "RPGRules.PF2e.CheckResolver.DetailedSuccess",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FCheckResolverDetailedSuccessTest::RunTest( const FString& Parameters )
{
     using EDegree = EDegreeOfSuccess;

    struct FTestCase
    {
        FString Name;
        int32 NaturalRoll;
        EDegree ExpectedBaseDegree;
        EDegree ExpectedFinalDegree;
    };

    const FCheckRequest Request
    {
        .CharacterLevel = 1,
        .AttributeModifier = 0,
        .ProficiencyRank = EProficiencyRank::Untrained,
        .DifficultyClass = 15
    };

    const FTestCase TestCases[]
    {
        {
            TEXT( "Critical Failure" ),
            5,
            EDegree::CriticalFailure,
            EDegree::CriticalFailure
        },
        {
            TEXT( "Failure" ),
            10,
            EDegree::Failure,
            EDegree::Failure
        },
        {
            TEXT( "Success" ),
            15,
            EDegree::Success,
            EDegree::Success
        },
        {
            TEXT( "Critical Success" ),
            20,
            EDegree::Success,
            EDegree::CriticalSuccess
        }
    };

    for( const auto& TestCase : TestCases )
    {
        FScriptedRandomSource Source( { TestCase.NaturalRoll } );

        const auto Result = FCheckResolver::Resolve( Request, Source );

        TestFalse( TestCase.Name + TEXT( " - No technical error" ), Result.HasError() );
        TestEqual( TestCase.Name + TEXT( " - Consumed count" ), Source.GetConsumedCount(), 1 );

        if( !TestTrue( TestCase.Name + TEXT( " - Result exists" ), Result.HasValue() ) )
            continue;
        
        const auto& CheckResult = Result.GetValue();

        TestEqual( TestCase.Name + TEXT( " - Natural roll" ), CheckResult.NaturalRoll, 
            TestCase.NaturalRoll );

        TestEqual( TestCase.Name + TEXT( " - Total result" ), CheckResult.TotalResult,
            TestCase.NaturalRoll );

        TestEqual( TestCase.Name + TEXT( " - Base degree" ), CheckResult.DegreeOfSuccess.BaseDegree,
            TestCase.ExpectedBaseDegree );

        TestEqual( TestCase.Name + TEXT( " - Final degree" ), CheckResult.DegreeOfSuccess.FinalDegree,
            TestCase.ExpectedFinalDegree );
    }
    
    return true;
}// FCheckResolverDetailedSuccessTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCheckResolverErrorLexToStringTest,
    "RPGRules.PF2e.Checks.ErrorLexToString",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FCheckResolverErrorLexToStringTest::RunTest(
    const FString& Parameters )
{
    using EError = PF2e::ECheckResolveError;

    struct FTestCase
    {
        EError Error;
        const TCHAR* ExpectedText;
    };

    const FTestCase TestCases[]
    {
        { EError::InvalidProficiencyInput, TEXT( "InvalidProficiencyInput" ) },
        { EError::ModifierResolutionFailed, TEXT( "ModifierResolutionFailed" ) },
        { EError::DiceRollFailed, TEXT( "DiceRollFailed" ) },
        { EError::TotalOutOfRange, TEXT( "TotalOutOfRange" ) },
        { EError::DegreeResolutionFailed, TEXT( "DegreeResolutionFailed" ) },
        { static_cast<EError>( 255 ), TEXT( "UnknownCheckResolveError" ) }
    };

    for( const auto& TestCase : TestCases )
    {
        TestEqual( FString::Printf( TEXT( "Error %d" ), static_cast<int32>( TestCase.Error ) ),
            FString( PF2e::LexToString( TestCase.Error ) ), FString( TestCase.ExpectedText ) );
    }

    return true;
}// RunTest

#endif
