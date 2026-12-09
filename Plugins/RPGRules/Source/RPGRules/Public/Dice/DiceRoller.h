#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "Dice/DiceTypes.h"

class IRpgRandomSource;

class RPGRULES_API FDiceRoller
{
public:
	static bool IsValidRequest( const FDiceRollRequest& Request );
	static TOptional<FDiceRollResult> TryRoll( const FDiceRollRequest& Request, IRpgRandomSource& RandomSource );
	
private:
	static constexpr int32 MaxDiceCount = 1000;
	static constexpr int32 MaxDiceSides = 1000;
	static constexpr int32 MaxModifier = 1000;
};
