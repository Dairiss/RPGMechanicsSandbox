// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Misc/Optional.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyTypes.h"

namespace PF2e
{
	class RPGRULES_API FProficiencyCalculator
	{
	public:
		static TOptional<int32> TryCalculateBonus( int32 CharacterLevel, EProficiencyRank Rank );
		
	private:
		static constexpr int32 MinCharacterLevel = 1;
		static constexpr int32 MaxCharacterLevel = 20;
		
		static bool IsValidLevel( int32 CharacterLevel );
	};	
}

