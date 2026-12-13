#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"
#include "Tests/AutomationCommon.h"

#include "Components/RPGCheckTypes.h"
#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"
#include "Data/RPGCharacterStatsData.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "Tests/Helpers/FixedCheckRandomSource.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
    FRPGCheckComponentResolveSuccessTest, "RPGMechanicsSandbox.CheckComponent.Resolve.Success",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGCheckComponentResolveSuccessTest::RunTest( const FString& Parameters )
{
    using EDegree = PF2e::EDegreeOfSuccess;
    
    const auto* Component = NewObject<URPGCheckComponent>();
    
    if( !TestNotNull( TEXT( "Check Component" ), Component ) )
        return false;
    
    const PF2e::FCheckRequest Request
    {
      .CharacterLevel = 1,
      .AttributeModifier = 4,
      .ProficiencyRank = PF2e::EProficiencyRank::Trained,
      .DifficultyClass = 20
    };
    
    struct FTestCase
    {
        FString Name;
        int32 NaturalRoll;
        int32 ExpectedTotal;
        EDegree ExpectedDegree;
    };
    
    const FTestCase TestCases[] = 
    {
        { TEXT( "Critical Failure" ), 2, 9, EDegree::CriticalFailure },
        { TEXT( "Failure" ),10, 17, EDegree::Failure },
        { TEXT( "Success" ),15, 22, EDegree::Success },
        { TEXT( "Critical Success" ), 20, 27, EDegree::CriticalSuccess }
    };
    
    for( auto TestCase : TestCases )
    {
        FFixedCheckRandomSource Source( TestCase.NaturalRoll );
        
        const auto Result = Component->ResolvePreparedCheck( Request, Source );
        
        TestEqual( TestCase.Name + TEXT( " - RNG calls" ), Source.GetCallCount(), 1 );
        TestFalse( TestCase.Name + TEXT( " - No error" ), Result.HasError() );

        if( !TestTrue( TestCase.Name + TEXT( " - Has value" ), Result.HasValue() ) )
            continue;
        
        const auto& CheckResult = Result.GetValue();

        TestEqual( TestCase.Name + TEXT( " - Natural roll" ), CheckResult.NaturalRoll, 
                    TestCase.NaturalRoll );
        TestEqual( TestCase.Name + TEXT( " - Total" ), CheckResult.TotalResult, TestCase.ExpectedTotal );
        TestEqual( TestCase.Name + TEXT( " - Final degree" ), CheckResult.DegreeOfSuccess.FinalDegree,
            TestCase.ExpectedDegree );
    }
    
    return true;
}// FRPGCheckComponentResolveSuccessTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckComponentCoreErrorTest, "RPGMechanicsSandbox.CheckComponent.CoreError",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGCheckComponentCoreErrorTest::RunTest( const FString& Parameters )
{
    using EError = PF2e::ECheckResolveError;
    using ERank = PF2e::EProficiencyRank;

    const auto* Component = NewObject<URPGCheckComponent>();

    if( !TestNotNull( TEXT( "Check Component" ), Component ) )
        return false;
    
    struct FTestCase
    {
        FString Name;
        PF2e::FCheckRequest Request;
        TOptional<int32> RandomValue;
        EError ExpectedError;
        int32 ExpectedCallCount;
    };

    const FTestCase TestCases[]
    {
        {TEXT( "Invalid level" ), 
            { 0, 0, ERank::Untrained, 20 },
            10, EError::InvalidProficiencyInput,0 },
        { TEXT( "Empty random source" ),
            { 1, 0, ERank::Untrained, 20 },
            {}, EError::DiceRollFailed, 1 },
        {TEXT( "Invalid random value" ),
            { 1, 0, ERank::Untrained, 20 },
            21, EError::DiceRollFailed, 1 },
        { TEXT( "Total overflow" ),
            { 1, MAX_int32, ERank::Untrained, 20 },
            1, EError::TotalOutOfRange, 1 }
    };

    for( const auto& TestCase : TestCases )
    {
        FFixedCheckRandomSource Source( TestCase.RandomValue );

        const auto Result = Component->ResolvePreparedCheck( TestCase.Request, Source );

        TestEqual( TestCase.Name + TEXT( " - RNG calls" ), Source.GetCallCount(),
            TestCase.ExpectedCallCount );
        TestFalse( TestCase.Name + TEXT( " - No value" ), Result.HasValue() );

        if( !TestTrue( TestCase.Name + TEXT( " - Has error" ), Result.HasError() ) )
            continue;        

        const auto* Error = Result.GetError().TryGet<EError>();

        if( !TestNotNull( TestCase.Name + TEXT( " - Core error type" ), Error ) )
            continue;        

        TestEqual( TestCase.Name + TEXT( " - Expected error" ), *Error, TestCase.ExpectedError );
    }
    
    return true;
}// FRPGCheckComponentCoreErrorTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckComponentDependencyErrorsTest, "RPGMechanicsSandbox.CheckComponent.Resolve.DependencyErrors",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckComponentDependencyErrorsTest::RunTest( const FString& Parameters )
{
    const auto* Component = NewObject<URPGCheckComponent>();

    if( !TestNotNull( TEXT( "Check Component" ), Component ) )
        return false;

    // Test 1. Отсутствует определение навыка.
    {
        using EError = ERPGCheckPreparationError;

        if( const auto Result = Component->ResolveSkillCheck( nullptr, 20 ); 
            TestTrue( TEXT( "Missing skill - Has error" ), Result.HasError() ) )
        {
            if( const auto* Error = Result.GetError().TryGet<EError>(); 
                TestNotNull( TEXT( "Preparation error type" ), Error ) )
                TestEqual( TEXT( "Missing skill error" ), *Error, EError::MissingSkillDefinition );            
        }
    }

    // Test 2. Не правильное определение навыка
    {
        using EError = ERPGCheckPreparationError;
        const auto* SkillDefinition = NewObject<URPGSkillDefinition>();

        if( const auto Result = Component->ResolveSkillCheck( SkillDefinition, 20 ); 
            TestTrue( TEXT( "Invalid skill - Has error" ), Result.HasError() ) )
        {
            if( const auto* Error = Result.GetError().TryGet<EError>(); 
                TestNotNull( TEXT( "Preparation error type" ), Error ) )
                TestEqual( TEXT( "Invalid skill error" ), *Error, EError::InvalidSkillDefinition );
        }
    }

    // 3. Отсутствует World.
    {
        using EError = ERPGCheckRuntimeError;
        const PF2e::FCheckRequest Request
        {
            .CharacterLevel = 1,
            .AttributeModifier = 0,
            .ProficiencyRank =
                PF2e::EProficiencyRank::Untrained,
            .DifficultyClass = 20
        };

        if( const auto Result = Component->ResolvePreparedCheck( Request ); 
            TestTrue( TEXT( "Missing world - Has error" ), Result.HasError() ) )
        {
            if( const auto* Error = Result.GetError().TryGet<EError>(); 
                TestNotNull( TEXT( "Runtime error type" ), Error ) )
                TestEqual( TEXT( "Missing world error" ), *Error, EError::MissingWorld );            
        }
    }

    return true;
}// RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGCheckComponentPrepareTest, "RPGMechanicsSandbox.CheckComponent.Prepare",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGCheckComponentPrepareTest::RunTest( const FString& Parameters )
{
    using ERank = ERPGProficiencyRank;
    using ECoreRank = PF2e::EProficiencyRank;
    using EDegree = PF2e::EDegreeOfSuccess;
    using EError = ERPGCheckPreparationError;

    FTestWorldWrapper TestWorld;

    if( !TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* World = TestWorld.GetTestWorld();

    if( !TestNotNull( TEXT( "World" ), World ) )
        return false;

    AActor* Actor = World->SpawnActor<AActor>();

    if( !TestNotNull( TEXT( "Test actor" ), Actor ) )
        return false;

    // Создание Check Component.
    auto* Check = NewObject<URPGCheckComponent>( Actor );
    Actor->AddInstanceComponent( Check );
    Check->RegisterComponent();

    // Создание определение навыка.
    auto* Thievery = NewObject<URPGSkillDefinition>( Actor );

    Thievery->ProficiencyTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Proficiency.Skill.Thievery" ) ) );
    Thievery->CheckTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Check.Skill.Thievery" ) ) );
    Thievery->DefaultAttribute = ERPGAttribute::Dexterity;

    auto* Athletics = NewObject<URPGSkillDefinition>( Actor );

    Athletics->ProficiencyTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Proficiency.Skill.Athletics" ) ) );
    Athletics->CheckTag = FGameplayTag::RequestGameplayTag( FName( TEXT( "Check.Skill.Athletics" ) ) );
    Athletics->DefaultAttribute = ERPGAttribute::Strength;

    // 1. Отсутствует Stats Component.
    {
        const auto Result = Check->PrepareSkillCheck( Thievery, 20 );

        if( TestTrue( TEXT( "Missing stats - Has error" ), Result.HasError() ) )
            TestEqual( TEXT( "Missing stats error" ), Result.GetError(), EError::MissingCharacterStats );
    }
    
    // Создание и настройка Stats Component.
    auto* Stats = NewObject<URPGCharacterStatsComponent>( Actor );
    Actor->AddInstanceComponent( Stats );
    Stats->RegisterComponent();

    FRPGCharacterStatsData Data;
    Data.CharacterLevel = 1;
    Data.AttributeModifiers.Dexterity = 4;
    Data.AttributeModifiers.Strength = 1;
    Data.Proficiencies.Add( Thievery->ProficiencyTag, ERank::Trained );
    Data.Proficiencies.Add( Athletics->ProficiencyTag, ERank::Untrained );

    if( !TestTrue( TEXT( "Apply stats data" ), Stats->TryApplyStatsData( Data ) ) )
        return false;  

    // 2. Корректные скил чеки.
    struct FTestCase
    {
        FString Name;

        const URPGSkillDefinition* SkillDefinition;

        int32 ExpectedAttribute;
        ECoreRank ExpectedRank;

        int32 ExpectedProficiency;
        int32 ExpectedTotal;
        EDegree ExpectedDegree;
    };

    const FTestCase TestCases[]
    {
        { TEXT( "Thievery" ), Thievery, 4, ECoreRank::Trained,
            3, 22, EDegree::Success },
        { TEXT( "Athletics" ), Athletics, 1, ECoreRank::Untrained,
            0, 16, EDegree::Failure }
    };

    constexpr int32 DifficultyClass = 20;
    constexpr int32 NaturalRoll = 15;

    for( const auto& TestCase : TestCases )
    {
        const auto Prepared = Check->PrepareSkillCheck( TestCase.SkillDefinition, DifficultyClass );

        if( !TestTrue( TestCase.Name + TEXT( " - Prepared value" ), Prepared.HasValue() ) )        
            continue;
        
        const auto& Request = Prepared.GetValue();

        TestEqual( TestCase.Name + TEXT( " - Character level" ), Request.CharacterLevel, 1 );
        TestEqual( TestCase.Name + TEXT( " - Attribute" ), Request.AttributeModifier, 
            TestCase.ExpectedAttribute );
        TestEqual( TestCase.Name + TEXT( " - Proficiency rank" ), Request.ProficiencyRank,
            TestCase.ExpectedRank );
        TestEqual( TestCase.Name + TEXT( " - DC" ), Request.DifficultyClass, DifficultyClass );
        TestEqual( TestCase.Name + TEXT( " - Modifiers count" ), Request.Modifiers.Num(), 0 );
        
        FFixedCheckRandomSource Source( NaturalRoll );
        const auto Resolved = Check->ResolvePreparedCheck( Request, Source );

        TestEqual( TestCase.Name + TEXT( " - RNG calls" ), Source.GetCallCount(), 1 );

        if( !TestTrue( TestCase.Name + TEXT( " - Resolved value" ), Resolved.HasValue() ) )
            continue;        

        const auto& Result = Resolved.GetValue();

        TestEqual( TestCase.Name + TEXT( " - Proficiency bonus" ), Result.ProficiencyBonus, 
            TestCase.ExpectedProficiency );
        TestEqual( TestCase.Name + TEXT( " - Total" ), Result.TotalResult, TestCase.ExpectedTotal );
        TestEqual( TestCase.Name + TEXT( " - Final degree" ), Result.DegreeOfSuccess.FinalDegree,
            TestCase.ExpectedDegree );
    }
    
    // 3. Отсутствие proficiency.
    Data.Proficiencies.Remove( Thievery->ProficiencyTag );

    if( !TestTrue( TEXT( "Apply data without Thievery" ), Stats->TryApplyStatsData( Data ) ) )
        return false;

    if( const auto MissingRankResult = Check->PrepareSkillCheck( Thievery, 20 ); 
        TestTrue( TEXT( "Missing proficiency - Has error" ), MissingRankResult.HasError() ) )
        TestEqual( TEXT( "Missing proficiency error" ), MissingRankResult.GetError(),
            EError::MissingOrInvalidProficiency );
    
    return true;
}// RunTest

#endif
