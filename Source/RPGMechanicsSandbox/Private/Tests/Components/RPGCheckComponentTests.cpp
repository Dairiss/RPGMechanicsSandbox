#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

#include "Components/RPGCheckTypes.h"
#include "Components/RPGCheckComponent.h"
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

#endif
