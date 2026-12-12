#include "Dice/DiceRoller.h"
#include "Random/IRPGRandomSource.h"

#include "Templates/UnrealTemplate.h"

bool FDiceRoller::IsValidRequest( const FDiceRollRequest& Request )
{
	return Request.Count > 0 && Request.Count <= MaxDiceCount && 
		   Request.Sides > 0 && Request.Sides <= MaxDiceSides &&
		   Request.Modifier >= -MaxModifier && Request.Modifier <= MaxModifier;
}// IsValidRequest

TOptional<FDiceRollResult> FDiceRoller::TryRoll( const FDiceRollRequest& Request, IRPGRandomSource& RandomSource )
{
	if( !IsValidRequest( Request ) )
		return {};
	
	FDiceRollResult Result;
	Result.Request = Request;
	Result.Rolls.Reserve( Request.Count );

	// При ошибке посередине броска уже извлечённые значения RNG не восстанавливаются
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
