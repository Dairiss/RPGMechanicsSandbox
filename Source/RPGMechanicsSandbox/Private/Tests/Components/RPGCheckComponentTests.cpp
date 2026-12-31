#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"

#include "Components/RPGCheckTypes.h"
#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "GameplayTags/RPGGameplayTags.h"

#include "Data/RPGCharacterStatsData.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "Tests/AutomationCommon.h"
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
    
    for( const auto& TestCase : TestCases )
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
    FRPGCheckComponentCoreErrorTest, "RPGMechanicsSandbox.CheckComponent.Resolve.CoreErrors",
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

    const auto VerifyError = [&]( const FString& Name, const FRPGSkillCheckResult& Result, auto ExpectedError )
    {
        using EError = decltype( ExpectedError );

        TestFalse( Name + TEXT( " - Has value" ), Result.HasValue() );
        if( !TestTrue( Name + TEXT( " - Has error" ), Result.HasError() ) )
            return;        

        const auto* Error = Result.GetError().TryGet<EError>();
        if( !TestNotNull( Name + TEXT( " - Error type" ), Error ) )
            return;
        
        TestEqual( Name + TEXT( " - Error value" ), *Error, ExpectedError );
    };
    
    // Test 1. Отсутствует определение навыка.
    VerifyError( TEXT( "Missing skill" ), Component->ResolveSkillCheck( nullptr, 20 ),
        ERPGCheckPreparationError::MissingSkillDefinition );

    // Test 2. Не правильное определение навыка
    const auto* SkillDefinition = NewObject<URPGSkillDefinition>();

    VerifyError( TEXT( "Invalid skill" ), Component->ResolveSkillCheck( SkillDefinition, 20 ),
        ERPGCheckPreparationError::InvalidSkillDefinition );

    // 3. Отсутствует World.
    const PF2e::FCheckRequest Request
    {
        .CharacterLevel = 1,
        .AttributeModifier = 0,
        .ProficiencyRank = PF2e::EProficiencyRank::Untrained,
        .DifficultyClass = 20
    };

    VerifyError( TEXT( "Missing world" ), Component->ResolvePreparedCheck( Request ),
        ERPGCheckRuntimeError::MissingWorld );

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

    constexpr int32 DifficultyClass = 20;
    constexpr int32 NaturalRoll = 15;

    // Создание test world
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

    // Хелпер для создания определения скилов
    const auto CreateSkillDefinition = [Actor](
        FGameplayTag ProficiencyTag,
        FGameplayTag CheckTag,
        ERPGAttribute Attribute )
    {
        auto* Skill = NewObject<URPGSkillDefinition>( Actor );

        Skill->ProficiencyTag = ProficiencyTag;
        Skill->CheckTag = CheckTag;
        Skill->DefaultAttribute = Attribute;

        return Skill;
    };

    // Хелпер для подготовки верификации ошибок
    const auto VerifyPreparationError = [this]( const FString& Name, const FRPGPrepareCheckResult& Result,
        EError ExpectedError )
    {
        TestFalse( Name + TEXT( " - Has value" ), Result.HasValue() );
        if( !TestTrue( Name + TEXT( " - Has error" ), Result.HasError() ) )        
            return;        

        TestEqual( Name + TEXT( " - Error value" ), Result.GetError(), ExpectedError );
    };


    // Создаем определение навыка
    const auto* Thievery = CreateSkillDefinition( FGameplayTag::RequestGameplayTag(
            FName( TEXT( "Proficiency.Skill.Thievery" ) ) ), FGameplayTag::RequestGameplayTag(
            FName( TEXT( "Check.Skill.Thievery" ) ) ), ERPGAttribute::Dexterity );

    const auto* Athletics = CreateSkillDefinition(
        FGameplayTag::RequestGameplayTag( FName( TEXT( "Proficiency.Skill.Athletics" ) ) ),
        FGameplayTag::RequestGameplayTag( FName( TEXT( "Check.Skill.Athletics" ) ) ), ERPGAttribute::Strength );

    // 1. Пропущенный Stats Component
    VerifyPreparationError( TEXT( "Missing stats" ), Check->PrepareSkillCheck( Thievery, DifficultyClass ),
        EError::MissingCharacterStats );

    // Создаем Stats Component
    auto* Stats = NewObject<URPGCharacterStatsComponent>( Actor );
    Actor->AddInstanceComponent( Stats );
    Stats->RegisterComponent();

    // Создаем статы персонажа
    FRPGCharacterStatsData Data;
    Data.CharacterLevel = 1;
    Data.AttributeModifiers.Dexterity = 4;
    Data.AttributeModifiers.Strength = 1;
    Data.Proficiencies.Add( Thievery->ProficiencyTag, ERank::Trained );
    Data.Proficiencies.Add( Athletics->ProficiencyTag, ERank::Untrained );

    if( !TestTrue( TEXT( "Apply stats data" ), Stats->TryApplyStatsData( Data ) ) )    
        return false;
    
    // 2. Корректные скил чеки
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
        { TEXT( "Athletics" ), Athletics, 1,
            ECoreRank::Untrained, 0, 16, EDegree::Failure }
    };

    for( const auto& TestCase : TestCases )
    {
        const auto Prepared = Check->PrepareSkillCheck( TestCase.SkillDefinition, DifficultyClass );
        TestFalse( TestCase.Name + TEXT( " - Preparation has error" ), Prepared.HasError() );

        if( !TestTrue( TestCase.Name + TEXT( " - Prepared value" ), Prepared.HasValue() ) )        
            continue;       

        // Подтверждение подготовленного запроса
        const auto& Snapshot = Prepared.GetValue();
        const auto& Request = Snapshot.Request;
        TestEqual( TestCase.Name + TEXT( " - Character level" ), Request.CharacterLevel, 1 );
        TestEqual( TestCase.Name + TEXT( " - Attribute" ), Request.AttributeModifier,
            TestCase.ExpectedAttribute );
        TestEqual( TestCase.Name + TEXT( " - Proficiency rank" ), Request.ProficiencyRank,
            TestCase.ExpectedRank );
        TestEqual( TestCase.Name + TEXT( " - DC" ), Request.DifficultyClass, DifficultyClass );
        TestEqual( TestCase.Name + TEXT( " - Modifiers count" ), Request.Modifiers.Num(), 0 );
        TestEqual( TestCase.Name + TEXT( " - Modifier sources count" ), Snapshot.ModifierSources.Num(), 0 );

        // Подготовленная проверка
        FFixedCheckRandomSource Source( NaturalRoll );
        const auto Resolved = Check->ResolvePreparedCheck( Request, Source );
        TestEqual( TestCase.Name + TEXT( " - RNG calls" ), Source.GetCallCount(), 1 );
        TestFalse( TestCase.Name + TEXT( " - Resolution has error" ), Resolved.HasError() );

        if( !TestTrue( TestCase.Name + TEXT( " - Resolved value" ), Resolved.HasValue() ) )
            continue;        

        // Подтверждение результатов
        const auto& Result = Resolved.GetValue();
        TestEqual( TestCase.Name + TEXT( " - Natural roll" ), Result.NaturalRoll, NaturalRoll );
        TestEqual( TestCase.Name + TEXT( " - Result attribute" ), Result.AttributeModifier,
            TestCase.ExpectedAttribute );
        TestEqual( TestCase.Name + TEXT( " - Proficiency bonus" ), Result.ProficiencyBonus,
            TestCase.ExpectedProficiency );
        TestEqual( TestCase.Name + TEXT( " - Result DC" ), Result.DifficultyClass, DifficultyClass );
        TestEqual( TestCase.Name + TEXT( " - Total" ), Result.TotalResult, TestCase.ExpectedTotal );
        TestEqual( TestCase.Name + TEXT( " - Final degree" ), Result.DegreeOfSuccess.FinalDegree,
            TestCase.ExpectedDegree );
    }
    
    // Test 3 Неправильная категория проверки
    const auto* InvalidSkill = CreateSkillDefinition( RPGTags::Proficiency_Skill_Thievery,
        RPGTags::Check_Attribute_Dexterity, ERPGAttribute::Dexterity );

    VerifyPreparationError( TEXT( "Invalid check category" ), Check->PrepareSkillCheck(
            InvalidSkill, DifficultyClass ), EError::InvalidSkillDefinition );

    // Test 4 Пропущено proficiency
    Data.Proficiencies.Remove( Thievery->ProficiencyTag );
    if( !TestTrue( TEXT( "Apply data without Thievery" ), Stats->TryApplyStatsData( Data ) ) )
        return false;
    
    VerifyPreparationError( TEXT( "Missing proficiency" ), 
        Check->PrepareSkillCheck( Thievery, DifficultyClass ), EError::MissingOrInvalidProficiency );
    
    return true;
}// RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGSkillCheckErrorLexToStringTest,
    "RPGMechanicsSandbox.CheckComponent.ErrorLexToString",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGSkillCheckErrorLexToStringTest::RunTest(
    const FString& Parameters )
{
    struct FTestCase
    {
        FRPGSkillCheckError Error;
        FString ExpectedText;
    };

    using EPreparation = ERPGCheckPreparationError;
    using ERuntime = ERPGCheckRuntimeError;
    using ECore = PF2e::ECheckResolveError;

    const FTestCase TestCases[]
    {
        { FRPGSkillCheckError( TInPlaceType<EPreparation>{}, EPreparation::MissingOrInvalidProficiency ),
            TEXT( "Preparation: MissingOrInvalidProficiency" ) },
        { FRPGSkillCheckError(TInPlaceType<ERuntime>{}, ERuntime::MissingRandomSubsystem ),
            TEXT( "Runtime: MissingRandomSubsystem" ) },
        { FRPGSkillCheckError( TInPlaceType<ECore>{}, ECore::DiceRollFailed ),
            TEXT( "Core: DiceRollFailed" ) },
        { FRPGSkillCheckError( TInPlaceType<EPreparation>{}, static_cast<EPreparation>( 255 ) ),
            TEXT( "Preparation: UnknownCheckPreparationError" ) },
        { FRPGSkillCheckError( TInPlaceType<ERuntime>{}, static_cast<ERuntime>( 255 ) ),
            TEXT( "Runtime: UnknownCheckRuntimeError" ) },
        { FRPGSkillCheckError( TInPlaceType<ECore>{}, static_cast<ECore>( 255 ) ), 
            TEXT( "Core: UnknownCheckResolveError" ) }
    };

    for( const auto& TestCase : TestCases )
        TestEqual( TestCase.ExpectedText, LexToString( TestCase.Error ), TestCase.ExpectedText );
    
    return true;
}// RunTest

#endif
