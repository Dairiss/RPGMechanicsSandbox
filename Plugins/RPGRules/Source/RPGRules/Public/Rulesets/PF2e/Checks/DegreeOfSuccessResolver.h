#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "Rulesets/PF2e/Checks/CheckTypes.h"

namespace PF2e
{	
	class RPGRULES_API FDegreeOfSuccessResolver
	{
	public:
		static EDegreeOfSuccess CalculateBaseDegree( int32 TotalResult, int32 DifficultyClass );
		
		static TOptional<FDegreeOfSuccessResult> TryResolve( int32 NaturalRoll, int32 TotalResult, int32 DifficultyClass );
		
	private:
		static EDegreeOfSuccess ApplyNaturalRoll( EDegreeOfSuccess BaseDegree, int32 NaturalRoll );
	};
}

