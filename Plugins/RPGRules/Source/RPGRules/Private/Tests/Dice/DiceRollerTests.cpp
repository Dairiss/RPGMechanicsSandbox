//#include "E:\work\UE\RPG Mechanics Sandbox\RPGMechanicsSandbox\Intermediate\Build\Win64\x64\RPGMechanicsSandboxEditor\Development\UnrealEd\SharedPCH.UnrealEd.Project.ValApi.ValExpApi.Cpp20.h"
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

#include "Dice/DiceRoller.h"
#include "Random/IRpgRandomSource.h"
#include "Random/RpgRandomSource.h"

namespace 
{
	class 
	FScriptedRandomSource final : public IRpgRandomSource
	{		
	public:
		explicit FScriptedRandomSource( TArray<int32> InValues ) : Values( MoveTemp( InValues ) )
		{}
		
		TOptional<int32> GenerateInt( int32 /*Min*/, int32 /*Max*/ ) override
		{
			if(!Values.IsValidIndex( NextIndex ) )
				return {};
			
			return TOptional<int32>( Values[NextIndex++] );
		}
		
		int32 GetConsumedCount() const
		{
			return NextIndex;
		}
		
	private:
		TArray<int32> Values;
		int32 NextIndex = 0;
	};
}

// Test 1 проверка броска
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FDiceRollerBasicTest, "RPGRules.Dice.Basic",
	EAutomationTestFlags::EditorContext | 
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerBasicTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source({ 4, 2, 6 } );
	const FDiceRollRequest Request { 3, 6 ,2 };
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
		return false;
	
	const FDiceRollResult& RollResult = Result.GetValue();
	const TArray<int32> ExpectedRolls { 4, 2, 6 };
	
	TestTrue( TEXT( "Individual rolls match " ), RollResult.Rolls == ExpectedRolls );
	TestEqual( TEXT( "Dice total" ), RollResult.GetDiceTotal(), 12 );
	TestEqual( TEXT( "Final total" ), RollResult.GetTotal(), 14 );
	TestEqual( TEXT( "Consumed rolls" ), Source.GetConsumedCount(), 3 );
	
	return true;
}// FDiceRollerBasicTest::RunTest

// Test 2 ложные запросы
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FDiceRollerInvalidRequestTest, "RPGRules.Dice.InvalidRequest",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerInvalidRequestTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source( { 10 } );
	
	const FDiceRollRequest InvalidRequest[] 
	{   
		{ 0,    20,    0 },
		{ -1,   20,    0 },
		{ 1,    0,     0 },
		{ 1,   -20,    0 },
		{ 1001, 20,    0 },
		{ 1,    1001,  0 },
		{ 1,    20,    1001 },
		{ 1,    20,   -1001 } 
	};
	
	for( const FDiceRollRequest& Request : InvalidRequest )
	{
		const auto Result = FDiceRoller::TryRoll( Request, Source);
		TestFalse( FString::Printf( TEXT( "Invalid Request: %dd%d%+d" ),
			Request.Count, Request.Sides, Request.Modifier ), Result.IsSet() );
	}
	
	TestEqual( TEXT( "Source remains untouched" ), Source.GetConsumedCount(), 0 );
	return true;
}// FDiceRollerInvalidRequestTest::RunTest


// Test 3 неправильный источник рандома
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerInvalidSourceTest, "RPGRules.Dice.InvalidSource",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerInvalidSourceTest::RunTest( const FString& Parameters )
{
	const FDiceRollRequest Request{ 1, 6, 0};
	
	FScriptedRandomSource TooHigh( { 7 } );
	FScriptedRandomSource TooLow( { 0 } );
	
	TestFalse( TEXT( "Roll above maximum rejected" ), FDiceRoller::TryRoll( Request, TooHigh ).IsSet() );
	TestEqual( TEXT( "TooHigh source was called" ), TooHigh.GetConsumedCount(), 1 );
	TestFalse( TEXT( "Roll below minimum rejected" ), FDiceRoller::TryRoll( Request, TooLow ).IsSet() );
	TestEqual( TEXT( "TooLow source was called" ), TooLow.GetConsumedCount(), 1 );
	return true;
}// FDiceRollerInvalidSourceTest::RunTest

// Test 4 Исчерпание последовательности
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerExhaustedSourceTest, "RPGRules.Dice.ExhaustedSource",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerExhaustedSourceTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source({ 4, 5 } );
	const FDiceRollRequest Request{ 3, 6, 0 };
	
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	TestFalse( TEXT( "Incomplete roll rejected" ), Result.IsSet() );
	TestEqual( TEXT( "Only available values consumed" ), Source.GetConsumedCount(), 2 );
	return true;
}// FDiceRollerExhaustedSourceTest::RunTest

// Test 5 Проверка детерминированности потока
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FDiceRollerDeterminismTest, "RPGRules.Dice.Determinism",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerDeterminismTest::RunTest( const FString& Parameters )
{
	FRpgRandomSource FirstSource(12345 );
	FRpgRandomSource SecondSource( 12345 );
	
	const FDiceRollRequest Request{ 5, 20, 0 };
	for( int32 Ind = 0; Ind < 10; ++Ind )
	{
		const auto First = FDiceRoller::TryRoll( Request, FirstSource );
		const auto Second = FDiceRoller::TryRoll( Request, SecondSource );
		
		if( !First.IsSet() || !Second.IsSet() )
		{
			AddError( TEXT( "Dice roll failed" ) );
			return false;
		}
		
		TestEqual( TEXT( "Number of dice" ), First->Rolls.Num(), Request.Count );
		TestTrue( TEXT( "Identical seeds produce identical rolls" ), First->Rolls == Second->Rolls );
		for( const int32 Roll : First->Rolls )
			TestTrue( TEXT( "Roll is within valid range" ), Roll >= 1 && Roll <= Request.Sides );
	}
	
	return true;
}// FDiceRollerDeterminismTest::RunTest

// Test 6 проверка корректности условий
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRequestValidationTest, "RPGRules.Dice.RequestValidation",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRequestValidationTest::RunTest( const FString& Parameters )
{
	TestTrue( TEXT( "Minimum valid request" ), 
		FDiceRoller::IsValidRequest( { 1, 1, 0 } ) );
	
	TestTrue( TEXT( "Maximum dice count" ), 
		FDiceRoller::IsValidRequest( { 1000, 20, 0 } ) );
	
	TestTrue( TEXT( "Maximum dice sides" ), 
		FDiceRoller::IsValidRequest( { 1, 1000, 0 } ) );
	
	TestTrue( TEXT( "Maximum positive modifier" ),	
		FDiceRoller::IsValidRequest( { 1, 20, 1000 } ) );
	
	TestTrue( TEXT( "Maximum negative modifier" ),	
		FDiceRoller::IsValidRequest( { 1, 20, -1000 } ) );

	TestFalse( TEXT( "Count above maximum" ),
		FDiceRoller::IsValidRequest( { 1001, 20, 0 } ) );

	TestFalse( TEXT( "Sides above maximum" ),
		FDiceRoller::IsValidRequest( { 1, 1001, 0 } ) );

	TestFalse( TEXT( "Modifier above maximum" ),
		FDiceRoller::IsValidRequest( { 1, 20, 1001 } ) );

	TestFalse( TEXT( "Modifier below minimum" ),
		FDiceRoller::IsValidRequest( { 1, 20, -1001 } ) );

	return true;
}// FDiceRequestValidationTest::RunTest

//Test 7 Отрицательный модификатор
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerNegativeModifierTest, "RPGRules.Dice.NegativeModifier",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerNegativeModifierTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source ( { 2, 4 } );
	const FDiceRollRequest Request { 2, 6, -3 };
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
		return false;	
	
	const FDiceRollResult& RollResult = Result.GetValue();
	TestEqual( TEXT( "Final Total" ), RollResult.GetTotal(), 3 );
	return true;
}// FDiceRollerNegativeModifierTest::RunTest

//Test 8 Результат 0
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerZeroTotalTest, "RPGRules.Dice.ZeroTotal",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerZeroTotalTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source ( { 4 } );
	const FDiceRollRequest Request { 1, 6, -4 };
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
		return false;
	
	const FDiceRollResult& RollResult = Result.GetValue();
	TestEqual( TEXT( "Final Total" ), RollResult.GetTotal(), 0 );
	return true;
}// FDiceRollerZeroTotalTest::RunTest

//Test 9 отрицательный результат
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerNegativeTotalTest, "RPGRules.Dice.NegativeTotal",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerNegativeTotalTest::RunTest( const FString& Parameters )
{
	FScriptedRandomSource Source ( { 4 } );
	const FDiceRollRequest Request { 1, 6, -10 };
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
		return false;
	
	const FDiceRollResult& RollResult = Result.GetValue();
	TestEqual( TEXT( "Final Total" ), RollResult.GetTotal(), -6 );
	return true;
}// FDiceRollerNegativeTotalTest::RunTest

// Test 10 максимальный запрос
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerMaximumRequestTest, "RPGRules.Dice.MaximumRequest",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerMaximumRequestTest::RunTest( const FString& Parameters )
{
	TArray<int32> Values;
	Values.Init( 1000, 1000 );
	
	FScriptedRandomSource Source ( MoveTemp( Values ) );
	const FDiceRollRequest Request { 1000, 1000, 1000 };
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exists" ), Result.IsSet() ) )
		return false;
	
	const FDiceRollResult& RollResult = Result.GetValue();
	
	TestEqual( TEXT( "Dice count" ), RollResult.Rolls.Num(), 1000 );

	TestEqual(	TEXT( "Dice total" ),	RollResult.GetDiceTotal(), 1000000 );

	TestEqual(	TEXT( "Final total" ),	RollResult.GetTotal(), 1001000 );
	
	TestEqual(	TEXT( "Consumed rolls" ),	Source.GetConsumedCount(), 1000 );
	return true;
}// FDiceRollerMaximumRequestTest::RunTest

// Test 11 seed 0
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDiceRollerZeroSeedTest, "RPGRules.Dice.ZeroSeed",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FDiceRollerZeroSeedTest::RunTest( const FString& Parameters )
{
	FRpgRandomSource FirstSource(0 );
	FRpgRandomSource SecondSource( 0 );
	
	const FDiceRollRequest Request{ 5, 20, 0 };
	for( int32 Ind = 0; Ind < 10; ++Ind )
	{
		const auto First = FDiceRoller::TryRoll( Request, FirstSource );
		const auto Second = FDiceRoller::TryRoll( Request, SecondSource );
		
		if( !First.IsSet() || !Second.IsSet() )
		{
			AddError( TEXT( "Dice roll failed" ) );
			return false;
		}
		
		TestEqual( TEXT( "Number of dice" ), First->Rolls.Num(), Request.Count );
		TestTrue( TEXT( "Identical seeds produce identical rolls" ), First->Rolls == Second->Rolls );
		for( const int32 Roll : First->Rolls )
			TestTrue( TEXT( "Roll is within valid range" ), Roll >= 1 && Roll <= Request.Sides );
	}
	
	return true;
}// FDiceRollerZeroSeedTest::RunTest

#endif
