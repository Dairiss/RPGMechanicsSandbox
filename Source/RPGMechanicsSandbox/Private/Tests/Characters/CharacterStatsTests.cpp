#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Data/RPGCharacterStatsTypes.h"
#include "Components/RPGCharacterStatsComponent.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
    FRPGAttributeModifiersTest, "RPGMechanicsSandBox.Character.Stats.Attributes",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGAttributeModifiersTest::RunTest( const FString& Parameters )
{
    FRPGAttributeModifiers Modifiers;
    
    Modifiers.Strength = 1;
    Modifiers.Dexterity = 4;
    Modifiers.Constitution = 2;
    Modifiers.Intelligence = 0;
    Modifiers.Wisdom = 3;
    Modifiers.Charisma = -1;
    
    struct FTestCase
    {
        ERPGAttribute Attribute;
        int32 ExpectedValue;
    };
    
    const FTestCase TestCases[] =
    {
        { ERPGAttribute::Strength,1 },
        { ERPGAttribute::Dexterity,4 },
        { ERPGAttribute::Constitution,2 },
        { ERPGAttribute::Intelligence,0 },
        { ERPGAttribute::Wisdom,3 },
        { ERPGAttribute::Charisma,-1 },
    };
    
    for( const auto& TestCase : TestCases )
    {
        const auto Result = Modifiers.TryGetModifier( TestCase.Attribute );
        
        const FString Name = FString::Printf(
            TEXT( "Attribute %d" ), static_cast<int32>( TestCase.Attribute ) );
        
        if( !TestTrue( Name + TEXT( " - Result exists" ), Result.IsSet() ) )
            continue;
        
        TestEqual( Name + TEXT( " - Value" ), Result.GetValue(), TestCase.ExpectedValue );
    }
    
    TestFalse( TEXT( "Invalid attribute rejected" ), Modifiers.TryGetModifier( static_cast<ERPGAttribute>(255) ).IsSet() );
    
    return true;
}// FRPGAttributeModifiersTest::RunTest


IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
    FRPGCharacterStatsDefaultsTest, "RPGMechanicsSandbox.Character.Stats.Defaults", 
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGCharacterStatsDefaultsTest::RunTest( const FString& Parameters )
{
    const auto* Stats = NewObject<URPGCharacterStatsComponent>();
    
    if( !TestNotNull( TEXT( "Stats component created"), Stats ) )
        return false;
    
    TestEqual( TEXT( "Default character level" ), Stats->GetCharacterLevel(), 1 );
    
    const auto Result = Stats->TryGetAttributeModifier( ERPGAttribute::Dexterity );
    
    if( TestTrue( TEXT( "Dexterity result exists" ), Result.IsSet() ) )    
        TestEqual( TEXT( "Defaults Dexterity" ), Result.GetValue(), 0);
    
    TestFalse( TEXT( "Invalid proficiency tag rejected" ), Stats->TryGetProficiencyRank( FGameplayTag {} ).IsSet() );
    
    return true;
}// FRPGCharacterStatsDefaultsTest::RunTest

#endif
