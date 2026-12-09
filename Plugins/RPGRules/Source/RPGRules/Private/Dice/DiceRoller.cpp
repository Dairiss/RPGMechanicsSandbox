//#include "E:\work\UE\RPG Mechanics Sandbox\RPGMechanicsSandbox\Intermediate\Build\Win64\x64\RPGMechanicsSandboxEditor\Development\UnrealEd\SharedPCH.UnrealEd.Project.ValApi.ValExpApi.Cpp20.h"

#include "Dice/DiceRoller.h"
#include "Random/IRpgRandomSource.h"

bool FDiceRoller::IsValidRequest( const FDiceRollRequest& Request )
{
	return Request.Count > 0 && Request.Count <= MaxDiceCount && 
		   Request.Sides > 0 && Request.Sides <= MaxDiceSides &&
		   Request.Modifier >= -MaxModifier && Request.Modifier <= MaxModifier;
}// IsValidRequest

TOptional<FDiceRollResult> FDiceRoller::TryRoll( const FDiceRollRequest& Request, IRpgRandomSource& RandomSource )
{
	if( !IsValidRequest( Request ) )
		return {};
	
	FDiceRollResult Result;
	Result.Request = Request;
	Result.Rolls.Reserve( Request.Count );

	for( int32 Ind = 0; Ind < Request.Count; ++Ind )
	{
		const TOptional<int32> Roll = RandomSource.GenerateInt(1, Request.Sides );
		
		if( !Roll.IsSet() )
			return {};
		
		const int32 Value = Roll.GetValue();
		
		if( Value < 1 || Value > Request.Sides )
			return {};
		
		Result.Rolls.Add( Value );
	}
	
	return TOptional<FDiceRollResult>( MoveTemp( Result ) );
}// TryRoll
