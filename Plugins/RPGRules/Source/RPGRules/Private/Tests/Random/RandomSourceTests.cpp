#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Random/RpgRandomSource.h"

// Test 1 неправильные границы
IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FRandomSourceInvalidRangeTest, "RPGRules.Random.InvalidRange",
	EAutomationTestFlags::EditorContext | 
	EAutomationTestFlags::ProductFilter )

bool FRandomSourceInvalidRangeTest::RunTest( const FString& Parameters )
{
	FRpgRandomSource Source;
	const auto Result = Source.GenerateInt( 10,5 );
	TestFalse( TEXT( "Wrong range" ), Result.IsSet() );
	return true;
}// FRandomSourceInvalidRangeTest::RunTest

// Test 2 Переполнение границ
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FRandomSourceRangeOverflowTest, "RPGRules.Random.RangeOverflow",
	EAutomationTestFlags::EditorContext |
	EAutomationTestFlags::ProductFilter )

bool FRandomSourceRangeOverflowTest::RunTest( const FString& Parameters )
{
	FRpgRandomSource Source;
	const auto Result = Source.GenerateInt( MIN_int32,MAX_int32 );
	TestFalse( TEXT( "Wrong range" ), Result.IsSet() );
	return true;
}// FRandomSourceRangeOverflowTest::RunTest

#endif
