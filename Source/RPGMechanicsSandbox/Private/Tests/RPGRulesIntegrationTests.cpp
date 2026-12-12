#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Dice/DiceRoller.h"
#include "Random/RPGRandomSource.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST( 
	FRpgRulesIntegrationTest, "RPGMechanicsSandBox.Integration.RPGRules",
	EAutomationTestFlags:: EditorContext |
	EAutomationTestFlags::ProductFilter)

bool FRpgRulesIntegrationTest::RunTest( const FString& Parameters )
{
	FRPGRandomSource Source( 12345 );
	
	const FDiceRollRequest Request( {3, 6, 2 } );
	const auto Result = FDiceRoller::TryRoll( Request, Source );
	
	if( !TestTrue( TEXT( "Result exist" ), Result.IsSet() ) )
		return false;
	
	TestEqual( TEXT( "Dice count" ), Result->Rolls.Num(), 3 );
	TestTrue( TEXT( "Dice total is within valid range" ), Result->GetDiceTotal() >= 3 && Result->GetDiceTotal() <= 18 );
	TestEqual( TEXT( "Final total" ), Result->GetTotal(), Result->GetDiceTotal() + Request.Modifier );
	
	return true;
}// FRpgRulesIntegrationTest::RunTest


#endif
