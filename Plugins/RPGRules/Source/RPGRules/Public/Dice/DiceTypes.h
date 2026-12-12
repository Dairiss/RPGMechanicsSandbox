#pragma once

#include "CoreTypes.h"
#include "Containers/Array.h"

struct RPGRULES_API FDiceRollRequest
{
	int32 Count = 1;
	int32 Sides = 20;
	int32 Modifier = 0;
};

// Безопасность вычисления суммы гарантируется для результатов, полученных через FDiceRoller::TryRoll,
// при сохранении их исходных инвариантов.
struct RPGRULES_API FDiceRollResult
{
	FDiceRollRequest Request;
	
	TArray<int32> Rolls;
	
	int32 GetDiceTotal() const;
	
	int32 GetTotal() const;
};
