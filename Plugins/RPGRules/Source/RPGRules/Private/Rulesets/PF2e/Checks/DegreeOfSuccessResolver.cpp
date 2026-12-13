#include "Rulesets/PF2e/Checks/DegreeOfSuccessResolver.h"
#include "Math/UnrealMathUtility.h"
#include "Rulesets/PF2e/PF2eConstants.h"

namespace PF2e
{
	EDegreeOfSuccess FDegreeOfSuccessResolver::CalculateBaseDegree( int32 TotalResult, int32 DifficultyClass )
	{
		const int64 ValueDifference = static_cast<int64>( TotalResult ) - DifficultyClass;
		
		if( ValueDifference <= -Constants::CriticalDegreeThreshold )
			return EDegreeOfSuccess::CriticalFailure;
		else if( ValueDifference < 0 )
			return EDegreeOfSuccess::Failure;
		else if( ValueDifference >= Constants::CriticalDegreeThreshold )
			return EDegreeOfSuccess::CriticalSuccess;
		else 
			return EDegreeOfSuccess::Success;
	}// FDegreeOfSuccessResolver::CalculateBaseDegree
	
	TOptional<FDegreeOfSuccessResult> FDegreeOfSuccessResolver::TryResolve( int32 NaturalRoll, int32 TotalResult,
		int32 DifficultyClass )
	{
		if( !IsValidNaturalRoll( NaturalRoll )  )
			return {};
		
		FDegreeOfSuccessResult Result;
		Result.BaseDegree = CalculateBaseDegree( TotalResult, DifficultyClass );		
		Result.FinalDegree = ApplyNaturalRoll( Result.BaseDegree, NaturalRoll );
		
		return Result;
	}// FDegreeOfSuccessResolver::TryResolve
	
	EDegreeOfSuccess FDegreeOfSuccessResolver::ApplyNaturalRoll( EDegreeOfSuccess BaseDegree, int32 NaturalRoll )
	{
		int32 DegreeValue = static_cast<int32> ( BaseDegree );
		
		if( NaturalRoll == Constants::NaturalOne )
			--DegreeValue;
		else if( NaturalRoll == Constants::NaturalTwenty )
			++DegreeValue;

		return static_cast<EDegreeOfSuccess>(
			FMath::Clamp(DegreeValue,
				static_cast<int32>( EDegreeOfSuccess::CriticalFailure ),
				static_cast<int32>( EDegreeOfSuccess::CriticalSuccess ) ) );
	}// FDegreeOfSuccessResolver::ApplyNaturalRoll
}

