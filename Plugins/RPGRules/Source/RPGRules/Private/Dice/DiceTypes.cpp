#include "Dice/DiceTypes.h"



int32 FDiceRollResult::GetDiceTotal() const
{
	int32 Total = 0;
	for( const int32 Roll : Rolls )
		Total += Roll;
	return Total;
}// GetDiceTotal

int32 FDiceRollResult::GetTotal() const
{
	return GetDiceTotal() + Request.Modifier;
}// GetTotal
