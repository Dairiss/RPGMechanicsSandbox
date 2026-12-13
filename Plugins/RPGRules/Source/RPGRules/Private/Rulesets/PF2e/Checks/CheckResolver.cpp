#include "Rulesets/PF2e/Checks/CheckResolver.h"

#include "Templates/UnrealTemplate.h"

#include "Dice/DiceTypes.h"
#include "Dice/DiceRoller.h"

#include "Rulesets/PF2e/PF2eConstants.h"
#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"
#include "Rulesets/PF2e/Checks/DegreeOfSuccessResolver.h"
#include "Rulesets/PF2e/Proficiency/ProficiencyCalculator.h"

namespace PF2e
{
    FCheckResolveResult FCheckResolver::Resolve( const FCheckRequest& Request, IRPGRandomSource& RandomSource )
    {
        using EError = ECheckResolveError;
        
        // Некорректные уровень, ранг и модификаторы отклоняются до броска
        const auto ProficiencyResult = FProficiencyCalculator::TryCalculateBonus( Request.CharacterLevel,
                Request.ProficiencyRank );

        if( !ProficiencyResult.IsSet() )
            return MakeError( EError::InvalidProficiencyInput );

        auto ModifierResult =
            FModifierResolver::TryResolve( Request.Modifiers );

        if( !ModifierResult.IsSet() )
            return MakeError( EError::ModifierResolutionFailed );

        constexpr FDiceRollRequest DiceRequest{ 1, Constants::CheckDiceSides, 0 };

        const auto RollResult = FDiceRoller::TryRoll( DiceRequest, RandomSource );

        if( !RollResult.IsSet() )
            return MakeError( EError::DiceRollFailed );

        const int32 NaturalRoll = RollResult->GetDiceTotal();
        
        //Переполнение итогового результата обнаруживается после броска
        const int64 TotalResult = static_cast<int64>( Request.AttributeModifier ) + NaturalRoll +
            ProficiencyResult.GetValue() + ModifierResult->TotalModifier;

        if( TotalResult < MIN_int32 || TotalResult > MAX_int32 )
            return MakeError( EError::TotalOutOfRange );
        
        const auto SuccessResult =
            FDegreeOfSuccessResolver::TryResolve( NaturalRoll, static_cast<int32>( TotalResult ), Request.DifficultyClass );

        if( !SuccessResult.IsSet() )
            return MakeError( EError::DegreeResolutionFailed );

        FCheckResult CheckResult
        {
            .NaturalRoll = NaturalRoll,
            .AttributeModifier = Request.AttributeModifier,
            .ProficiencyBonus = ProficiencyResult.GetValue(),
            .DifficultyClass = Request.DifficultyClass,
            .TotalResult = static_cast<int32>( TotalResult ),
            .ModifierResolution = MoveTemp( ModifierResult.GetValue() ),
            .DegreeOfSuccess = SuccessResult.GetValue()
        };

        return MakeValue( MoveTemp( CheckResult ) );
    }// Resolver

    TOptional<FCheckResult> FCheckResolver::TryResolve( const FCheckRequest& Request,
                                                        IRPGRandomSource& RandomSource )
    {
        auto Result = Resolve( Request, RandomSource );
        
        if( !Result.HasValue() )
            return {};
        
        return TOptional<FCheckResult> ( Result.StealValue() );        
    }// FCheckResolver::TryResolve
}