#pragma once

#include "Misc/Optional.h"
#include "Containers/Map.h"
#include "Rulesets/PF2e/Modifiers/ModifierTypes.h"

namespace PF2e
{
	class RPGRULES_API FModifierResolver
	{
	public:
		static TOptional<FModifierResolutionResult> TryResolve( const TArray<FModifier>& Modifiers );
		
	private:
		struct FAnalyzedModifiers
		{
			TMap<EModifierType, int32> BestBonusIndices;
			TMap<EModifierType, int32> BestPenaltyIndices;
		};
		
		static bool IsValidModifier( const FModifier& Modifier );
		
		static TOptional<FAnalyzedModifiers> AnalyzeModifiers( const TArray<FModifier>& Modifiers );
		
		static TOptional<FModifierResolutionResult> CalculateResult( const TArray<FModifier>& Modifiers, const FAnalyzedModifiers& BestModifiers );
	};
	
}

