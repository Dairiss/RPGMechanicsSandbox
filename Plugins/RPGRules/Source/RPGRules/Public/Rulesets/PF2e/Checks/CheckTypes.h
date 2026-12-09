#pragma once

namespace PF2e
{
	enum class EDegreeOfSuccess : uint8 
	{
		CriticalFailure =0,
		Failure,
		Success,
		CriticalSuccess
	};

	struct RPGRULES_API FDegreeOfSuccessResult
	{
		EDegreeOfSuccess BaseDegree = EDegreeOfSuccess::Failure;
		EDegreeOfSuccess FinalDegree = EDegreeOfSuccess::Failure;
	};
}


