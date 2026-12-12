#pragma once

#include "CoreTypes.h"

namespace PF2e
{
	enum class EDegreeOfSuccess : uint8 
	{
		CriticalFailure = 0,
		Failure = 1,
		Success = 2,
		CriticalSuccess = 3
	};

	struct RPGRULES_API FDegreeOfSuccessResult
	{
		EDegreeOfSuccess BaseDegree = EDegreeOfSuccess::Failure;
		EDegreeOfSuccess FinalDegree = EDegreeOfSuccess::Failure;
	};
}


