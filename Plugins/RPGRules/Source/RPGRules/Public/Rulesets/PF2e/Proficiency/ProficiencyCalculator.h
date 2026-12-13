#pragma once

#include "Misc/Optional.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"

namespace PF2e
{
	class RPGRULES_API FProficiencyCalculator
	{
	public:
		static TOptional<int32> TryCalculateBonus( int32 CharacterLevel, EProficiencyRank Rank );
	};	
}

