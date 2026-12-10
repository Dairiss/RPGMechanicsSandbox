#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"
#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"

using PF2e::EModifierType;
using PF2e::FModifierResolver;
using PF2e::FModifier;
using PF2e::FModifierResolutionEntry;
using PF2e::FModifierResolutionResult;

// Test 1 базовая проверка определения результата
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FModifierResolverBaseTest, "RPGRules.PF2e.Modifiers.BaseResolver",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FModifierResolverBaseTest::RunTest( const FString& Parameters )
{
    using EType = EModifierType;
    struct FTestCase
    {
        FString Name = "";
        TArray<FModifier> Modifiers;
        bool bExpectedResult;
        int32 ExpectedTotal = 0;
        TArray<bool> ExpectedApplied;
    };
    
    const FTestCase TestCases[]
{
    {
        TEXT( "Empty" ),
        {},
        true, 0, {}
    },

    {
        TEXT( "SingleBonus" ),
        {
            { EType::Status, 2, TEXT( "Effect A" ) }
        },
        true, 2, { true }
    },

    {
        TEXT( "SinglePenalty" ),
        {
            { EType::Status, -2, TEXT( "Effect A" ) }
        },
        true, -2, { true }
    },

    {
        TEXT( "SameTypeBonuses" ),
        {
            { EType::Status, 1, TEXT( "Effect A" ) },
            { EType::Status, 3, TEXT( "Effect B" ) },
            { EType::Status, 2, TEXT( "Effect C" ) }
        },
        true, 3, { false, true, false }
    },

    {
        TEXT( "SameTypePenalties" ),
        {
            { EType::Status, -1, TEXT( "Effect A" ) },
            { EType::Status, -3, TEXT( "Effect B" ) },
            { EType::Status, -2, TEXT( "Effect C" ) }
        },
        true, -3, { false, true, false }
    },

    {
        TEXT( "BonusAndPenalty" ),
        {
            { EType::Status, 3, TEXT( "Effect A" ) },
            { EType::Status, 1, TEXT( "Effect B" ) },
            { EType::Status, -2, TEXT( "Effect C" ) },
            { EType::Status, -1, TEXT( "Effect D" ) }
        },
        true, 1, { true, false, true, false }
    },

    {
        TEXT( "DifferentTypes" ),
        {
            { EType::Status, 2, TEXT( "Effect A" ) },
            { EType::Item, 1, TEXT( "Effect B" ) },
            { EType::Circumstance, 3, TEXT( "Effect C" ) }
        },
        true, 6, { true, true, true }
    },

    {
        TEXT( "UntypedPenalties" ),
        {
            { EType::Untyped, -5, TEXT( "Effect A" ) },
            { EType::Untyped, -2, TEXT( "Effect B" ) },
            { EType::Untyped, -1, TEXT( "Effect C" ) }
        },
        true, -8, { true, true, true }
    },

    {
        TEXT( "EqualBonuses" ),
        {
            { EType::Status, 2, TEXT( "Effect A" ) },
            { EType::Status, 2, TEXT( "Effect B" ) }
        },
        true, 2, { true, false }
    },

    {
        TEXT( "EqualPenalties" ),
        {
            { EType::Status, -2, TEXT( "Effect A" ) },
            { EType::Status, -2, TEXT( "Effect B" ) }
        },
        true, -2, { true, false }
    },

    {
        TEXT( "ZeroModifiers" ),
        {
            { EType::Status, 0, TEXT( "Effect A" ) },
            { EType::Item, 0, TEXT( "Effect B" ) },
            { EType::Untyped, 0, TEXT( "Effect C" ) }
        },
        true, 0, { false, false, false }
    },

    {
        TEXT( "MixedModifiers" ),
        {
            { EType::Status, 3, TEXT( "Effect A" ) },
            { EType::Status, 1, TEXT( "Effect B" ) },
            { EType::Status, -2, TEXT( "Effect C" ) },
            { EType::Item, 2, TEXT( "Effect D" ) },
            { EType::Circumstance, 1, TEXT( "Effect E" ) },
            { EType::Untyped, -5, TEXT( "Effect F" ) },
            { EType::Item, -2, TEXT( "Effect G" ) }
        },
        true, -3,
        { true, false, true, true, true, true, true }
    },

    {
        TEXT( "InvalidUntypedBonus" ),
        {
            { EType::Untyped, 2, TEXT( "Effect A" ) }
        },
        false, 0, {}
    },

    {
        TEXT( "InvalidModifierType" ),
        {
            { static_cast<EType>( 255 ), 2, TEXT( "Effect A" ) }
        },
        false, 0, {}
    },

    {
        TEXT( "PositiveOverflow" ),
        {
            { EType::Status, MAX_int32, TEXT( "Effect A" ) },
            { EType::Item, 2, TEXT( "Effect B" ) }
        },
        false, 0, {}
    },

    {
        TEXT( "NegativeOverflow" ),
        {
            { EType::Untyped, MIN_int32, TEXT( "Effect A" ) },
            { EType::Untyped, -1, TEXT( "Effect B" ) }
        },
        false, 0, {}
    },

    {
        TEXT( "ZeroTotal" ),
        {
            { EType::Status, 3, TEXT( "Effect A" ) },
            { EType::Item, -3, TEXT( "Effect B" ) }
        },
        true, 0, { true, true }
    },

    {
        TEXT( "PartiallyInvalidInput" ),
        {
            { EType::Status, 2, TEXT( "Effect A" ) },
            { EType::Untyped, 3, TEXT( "Invalid effect" ) },
            { EType::Item, 1, TEXT( "Effect B" ) }
        },
        false, 0, {}
    },

    // 19. Intermediate sum outside int32, but the final result is valid
    {
        TEXT( "IntermediateOverflow" ),
        {
            { EType::Status, MAX_int32, TEXT( "Effect A" ) },
            { EType::Item, 1, TEXT( "Effect B" ) },
            { EType::Circumstance, -1, TEXT( "Effect C" ) }
        },
        true, MAX_int32, { true, true, true }
    }
};

    for( const auto& TestCase : TestCases )
    {
        const auto Result = FModifierResolver::TryResolve( TestCase.Modifiers );
        
        if( !TestEqual( TestCase.Name + TEXT(" - Resolution success" ), Result.IsSet(), TestCase.bExpectedResult ) )
            continue;

        if( !Result.IsSet() )
            continue;
        
        TestEqual( TestCase.Name + TEXT( " - Total modifier" ), Result->TotalModifier, TestCase.ExpectedTotal );
        if( !TestEqual( TestCase.Name + TEXT(" - Entries count" ), Result->Entries.Num(), TestCase.Modifiers.Num() ) )
            continue;
        
        if( !TestEqual( TestCase.Name + TEXT( " - Expected flags count" ), TestCase.ExpectedApplied.Num(), TestCase.Modifiers.Num() ) )
            continue;
        
        for( int32 Ind = 0; Ind < Result->Entries.Num(); Ind++ )
        {
            const FModifierResolutionEntry& Entry = Result->Entries[Ind];
            const FModifier& ExpectedModifier = TestCase.Modifiers[Ind];
            const FString EntryName = FString::Printf( TEXT( "%s - Entry %d" ), *TestCase.Name,Ind );
            
            TestEqual( EntryName + TEXT( " - type" ), static_cast<int32>( Entry.Modifier.Type ), static_cast<int32>( ExpectedModifier.Type ) );
            TestEqual( EntryName + TEXT( " - Value" ), Entry.Modifier.Value, ExpectedModifier.Value );
            TestEqual( EntryName + TEXT( " - Source" ), Entry.Modifier.Source, ExpectedModifier.Source );
            TestEqual( EntryName + TEXT( " - Applied" ), Entry.bApplied, TestCase.ExpectedApplied[Ind] );
        }
    }
	
    return true;
}// DegreeOfSuccessBaseTest::RunTest

#endif
