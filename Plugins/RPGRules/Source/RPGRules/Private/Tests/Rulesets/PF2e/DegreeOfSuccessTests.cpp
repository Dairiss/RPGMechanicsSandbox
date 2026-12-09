#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Rulesets/PF2e/Checks/DegreeOfSuccessResolver.h"

using PF2e::EDegreeOfSuccess;
using PF2e::FDegreeOfSuccessResolver;


// Test 1 базовая проверка определения результата
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FDegreeOfSuccessBaseTest, "RPGRules.PF2e.Checks.BaseDegree",
	EAutomationTestFlags::EditorContext | 
	EAutomationTestFlags::ProductFilter )

bool FDegreeOfSuccessBaseTest::RunTest( const FString& Parameters )
{
	struct FTestCase
	{
		int32 TotalResult;
		int32 DifficultyClass;
		EDegreeOfSuccess ExpectedDegree;
	};
	
	const FTestCase TestCases[]
	{
		{ 9, 20, EDegreeOfSuccess::CriticalFailure },
		{ 10, 20, EDegreeOfSuccess::CriticalFailure },
		{ 11, 20, EDegreeOfSuccess::Failure },
		{ 19, 20, EDegreeOfSuccess::Failure },
		{ 20, 20, EDegreeOfSuccess::Success },
		{ 21, 20, EDegreeOfSuccess::Success },
		{ 29, 20, EDegreeOfSuccess::Success },
		{ 30, 20, EDegreeOfSuccess::CriticalSuccess },
		{ 31, 20, EDegreeOfSuccess::CriticalSuccess },
		{ MAX_int32, MIN_int32, EDegreeOfSuccess::CriticalSuccess },
		{ MIN_int32, MAX_int32, EDegreeOfSuccess::CriticalFailure },
		{ MAX_int32, MAX_int32, EDegreeOfSuccess::Success },
		{ MIN_int32, MIN_int32, EDegreeOfSuccess::Success },
		{ MAX_int32, MAX_int32 - 10, EDegreeOfSuccess::CriticalSuccess },
		{ MIN_int32, MIN_int32 + 10, EDegreeOfSuccess::CriticalFailure }
	};
	
	for( const FTestCase& TestCase : TestCases )
	{
		const EDegreeOfSuccess Result = FDegreeOfSuccessResolver::CalculateBaseDegree( TestCase.TotalResult, TestCase.DifficultyClass );
		TestEqual( FString::Printf( TEXT( "Total: %d, DC: %d" ), 
			TestCase.TotalResult, TestCase.DifficultyClass ), 
			static_cast<int32>( Result ), static_cast<int32>( TestCase.ExpectedDegree ) );
	}
	
	return true;
}// FDegreeOfSuccessBaseTest::RunTest


// Test 2 проверка натуральной 20
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDegreeOsSuccessNaturalTwentyTest, "RPGRules.PF2e.Checks.NaturalTwenty",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDegreeOsSuccessNaturalTwentyTest::RunTest( const FString& Parameters )
{
	struct FTestCase
	{
		int32 NaturalRoll;
		int32 TotalResult;
		int32 DifficultyClass;

		EDegreeOfSuccess ExpectedBaseDegree;
		EDegreeOfSuccess ExpectedFinalDegree;
	};
	
	const FTestCase TestCases[]
	{
		{20, 10, 20, 
			EDegreeOfSuccess::CriticalFailure, EDegreeOfSuccess::Failure },
		{20, 19, 20, 
			EDegreeOfSuccess::Failure, EDegreeOfSuccess::Success },
		{20, 20, 20, 
			EDegreeOfSuccess::Success, EDegreeOfSuccess::CriticalSuccess },
		{20, 30, 20, 
			EDegreeOfSuccess::CriticalSuccess, EDegreeOfSuccess::CriticalSuccess }
	};

	for( const FTestCase& TestCase : TestCases )
	{
		const FString TestCaseName = FString::Printf(TEXT( "Natural: %d, Total: %d, DC: %d" ),
									TestCase.NaturalRoll, TestCase.TotalResult,	TestCase.DifficultyClass );
		
		const auto Result = FDegreeOfSuccessResolver::TryResolve( 
													TestCase.NaturalRoll, TestCase.TotalResult, TestCase.DifficultyClass );
		
		if( !TestTrue( TestCaseName + TEXT( "Result exists" ), Result.IsSet() ) )
			continue;
		
		
		
		TestEqual( TestCaseName + TEXT( " - Base degree" ), Result->BaseDegree, TestCase.ExpectedBaseDegree );
		TestEqual( TestCaseName + TEXT( " - Final degree" ), Result->FinalDegree, TestCase.ExpectedFinalDegree );
	}
	
	return true;
}// FDegreeOsSuccessNaturalTwentyTest::RunTest


// Test 2 проверка натуральной 1
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDegreeOsSuccessNaturalOneTest, "RPGRules.PF2e.Checks.NaturalOne",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDegreeOsSuccessNaturalOneTest::RunTest( const FString& Parameters )
{
	struct FTestCase
	{
		int32 NaturalRoll;
		int32 TotalResult;
		int32 DifficultyClass;

		EDegreeOfSuccess ExpectedBaseDegree;
		EDegreeOfSuccess ExpectedFinalDegree;
	};
	
	const FTestCase TestCases[]
	{
		{1, 10, 20, EDegreeOfSuccess::CriticalFailure, EDegreeOfSuccess::CriticalFailure },
		{1, 19, 20, EDegreeOfSuccess::Failure, EDegreeOfSuccess::CriticalFailure },
		{1, 20, 20, EDegreeOfSuccess::Success, EDegreeOfSuccess::Failure },
		{1, 30, 20, EDegreeOfSuccess::CriticalSuccess, EDegreeOfSuccess::Success }
	};

	for( const FTestCase& TestCase : TestCases )
	{
		const FString TestCaseName = FString::Printf(TEXT( "Natural: %d, Total: %d, DC: %d" ),
									TestCase.NaturalRoll, TestCase.TotalResult,	TestCase.DifficultyClass );
		
		const auto Result = FDegreeOfSuccessResolver::TryResolve( TestCase.NaturalRoll, TestCase.TotalResult, TestCase.DifficultyClass );
		if( !TestTrue( TestCaseName + TEXT( "Result exists" ), Result.IsSet() ) )
			continue;
		
		TestEqual( TestCaseName + TEXT( " - Base degree" ), Result->BaseDegree, TestCase.ExpectedBaseDegree );
		TestEqual( TestCaseName + TEXT( " - Final degree" ), Result->FinalDegree, TestCase.ExpectedFinalDegree );
	}
	
	return true;
}// FDegreeOsSuccessNaturalOneTest::RunTest

//Test 3 проврерка обычных значений
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDegreeOfSuccessNormalRollTest, "RPGRules.PF2e.Checks.NormalRoll",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDegreeOfSuccessNormalRollTest::RunTest( const FString& Parameters )
{
	struct FTestCase
	{
		int32 TotalResult;
		int32 DifficultyClass;
		EDegreeOfSuccess ExpectedDegree;
	};
	
	const FTestCase TestCases[]
	{
		{ 10, 20, EDegreeOfSuccess::CriticalFailure },
		{ 19, 20, EDegreeOfSuccess::Failure },
		{ 20, 20, EDegreeOfSuccess::Success },
		{ 30, 20, EDegreeOfSuccess::CriticalSuccess }
	};
	
	for( const FTestCase& TestCase : TestCases )
	{
		for( int32 NaturalRoll = 2; NaturalRoll < 20; ++NaturalRoll )
		{			
			const auto Result = FDegreeOfSuccessResolver::TryResolve( NaturalRoll, TestCase.TotalResult, TestCase.DifficultyClass );
			if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
				return false;
			TestEqual( TEXT( "Expected BaseDegree" ), Result->BaseDegree, TestCase.ExpectedDegree );
			TestEqual( TEXT( "Expected final degree" ), Result->FinalDegree, TestCase.ExpectedDegree );
		}		
	}
	
	return true;
}// FDegreeOfSuccessNormalRollTest::RunTest


//Test 4 недействительые значения данных
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FDegreeOfSuccessInvalidNaturalRollTest, "RPGRules.PF2e.Checks.InvalidNaturalRoll",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDegreeOfSuccessInvalidNaturalRollTest::RunTest( const FString& Parameters )
{
	struct FTestCase
	{
		int32 NaturalRoll;
		bool ExpectedResult;
	};
	
	const FTestCase TestCases[]
	{
		{ -1, false },
		{ 0, false },
		{ 1,true },
		{ 2,true },
		{ 19,true },
		{ 20,true },
		{ 21,false },
		{ MIN_int32, false },
		{ MAX_int32, false }
	};
	
	int32 TotalResult = 20, DifficultyClass = 20;
	
	for( const FTestCase& TestCase : TestCases )
	{
		const auto Result = FDegreeOfSuccessResolver::TryResolve( TestCase.NaturalRoll, TotalResult, DifficultyClass );
		TestEqual( TEXT( "Result expected" ), Result.IsSet(), TestCase.ExpectedResult );
	}
	
	return true;
}// FDegreeOfSuccessInvalidNaturalRoll::RunTest


#endif
