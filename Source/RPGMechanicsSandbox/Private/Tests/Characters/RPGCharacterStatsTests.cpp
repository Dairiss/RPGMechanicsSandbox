#if WITH_DEV_AUTOMATION_TESTS

#include "GameplayTagContainer.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

#include "Data/RPGCharacterStatsData.h"
#include "Data/RPGCharacterStatsTypes.h"
#include "GameplayTags/RPGGameplayTags.h"
#include "Components/RPGCharacterStatsComponent.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST( FRPGAttributeModifiersTest, "RPGMechanicsSandbox.Character.Stats.Attributes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCharacterStatsApplyDataTest,
    "RPGMechanicsSandbox.Character.Stats.ApplyData",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCharacterStatsApplyDataTest::RunTest( const FString& Parameters )
{
    using ERank = ERPGProficiencyRank;
    using EAttribute = ERPGAttribute;

    auto* Stats = NewObject<URPGCharacterStatsComponent>();

    if( !TestNotNull( TEXT( "Stats component" ), Stats ) )
        return false;

    const FGameplayTag ThieveryTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Proficiency.Skill.Thievery" ) ) );
    const FGameplayTag AthleticsTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Proficiency.Skill.Athletics" ) ) );

    FRPGCharacterStatsData Data;

    Data.CharacterLevel = 3;
    Data.AttributeModifiers.Dexterity = 4;
    Data.AttributeModifiers.Strength = 1;

    Data.Proficiencies.Add( ThieveryTag, ERank::Expert );
    Data.Proficiencies.Add( AthleticsTag, ERank::Untrained );

    if( !TestTrue( TEXT( "Apply valid data" ), Stats->TryApplyStatsData( Data ) ) )
        return false;
    
    // Проверка текущего состояния компонента.
    const auto VerifyOriginalState = [&]()
    {
        TestEqual( TEXT( "Character level" ), Stats->GetCharacterLevel(), 3 );

        if( const auto Dexterity = Stats->TryGetAttributeModifier( EAttribute::Dexterity ); 
            TestTrue( TEXT( "Dexterity exists" ), Dexterity.IsSet() ) )
            TestEqual( TEXT( "Dexterity value" ), Dexterity.GetValue(), 4 );
        
        if( const auto Strength = Stats->TryGetAttributeModifier( EAttribute::Strength );
             TestTrue( TEXT( "Strength exists" ), Strength.IsSet() ) )
            TestEqual( TEXT( "Strength value" ), Strength.GetValue(), 1 );        

        if( const auto Rank = Stats->TryGetProficiencyRank( ThieveryTag ); 
            TestTrue( TEXT( "Thievery exists" ), Rank.IsSet() ) )
            TestEqual( TEXT( "Thievery rank" ), Rank.GetValue(), ERank::Expert );

        if( const auto AthleticsRank = Stats->TryGetProficiencyRank( AthleticsTag ); 
            TestTrue( TEXT( "Athletics exists" ), AthleticsRank.IsSet() ) )
            TestEqual( TEXT( "Athletics rank" ), AthleticsRank.GetValue(), ERank::Untrained );
    };

    VerifyOriginalState();

    // Test 1 Не правильный лвл
    {
        auto InvalidData = Data;

        InvalidData.CharacterLevel = 0;
        InvalidData.AttributeModifiers.Dexterity = 9;

        TestFalse( TEXT( "Reject level 0" ),Stats->TryApplyStatsData( InvalidData ) );
        VerifyOriginalState();

        InvalidData.CharacterLevel = 21;
        TestFalse( TEXT( "Reject level 21" ), Stats->TryApplyStatsData( InvalidData ) );

        VerifyOriginalState();
    }

    // Test 2 Не правильный тег
    {
        auto InvalidData = Data;

        InvalidData.CharacterLevel = 5;
        InvalidData.Proficiencies.Add( FGameplayTag{}, ERank::Trained );

        TestFalse( TEXT( "Reject invalid tag" ), Stats->TryApplyStatsData( InvalidData ) );
        VerifyOriginalState();
    }

    // Test 3 Не правильный ранк
    {
        auto InvalidData = Data;

        InvalidData.CharacterLevel = 5;
        InvalidData.Proficiencies.Add( ThieveryTag, static_cast<ERank>( 255 ) );

        TestFalse( TEXT( "Reject invalid rank" ), Stats->TryApplyStatsData( InvalidData ) );
        VerifyOriginalState();
    }
    
    // Test 4 Отклонение неправильной компоненты
    {
        auto InvalidData = Data;
        InvalidData.CharacterLevel = 5;
        InvalidData.Proficiencies.Add( RPGTags::Check_Skill_Thievery, ERank::Trained );
        TestFalse( TEXT( "Reject wrong proficiency category" ), Stats->TryApplyStatsData( InvalidData ) );

        VerifyOriginalState();
    }
    
    // Test 5 Проверка невозможности использования самой категории в качестве владения
    {
        auto InvalidData = Data;
        InvalidData.CharacterLevel = 5;
        InvalidData.Proficiencies.Add( RPGTags::Proficiency_Skill, ERank::Trained );
        TestFalse( TEXT( "Reject parent proficiency tag" ), Stats->TryApplyStatsData( InvalidData ) );

        VerifyOriginalState();
    }
    
    // Test 6 Замена данных
    {
        FRPGCharacterStatsData NewData;

        NewData.CharacterLevel = 5;
        NewData.AttributeModifiers.Dexterity = 2;

        if( !TestTrue( TEXT( "Replace stats data" ), Stats->TryApplyStatsData( NewData ) ) )
            return false;
        
        TestEqual( TEXT( "New character level" ), Stats->GetCharacterLevel(), 5 );

        if( const auto Dexterity = Stats->TryGetAttributeModifier( EAttribute::Dexterity ); 
            TestTrue( TEXT( "New dexterity exists" ), Dexterity.IsSet() ) )
            TestEqual( TEXT( "New dexterity value" ), Dexterity.GetValue(), 2 );
        
        TestFalse( TEXT( "Old Thievery removed" ), Stats->TryGetProficiencyRank( ThieveryTag ).IsSet() );
        TestFalse( TEXT( "Old Athletics removed" ), Stats->TryGetProficiencyRank( AthleticsTag ).IsSet() );
    }
    
    

    return true;
}// RunTest

#endif
