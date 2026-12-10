#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"

namespace PF2e
{
    TOptional<FModifierResolutionResult> FModifierResolver::TryResolve( const TArray<FModifier>& Modifiers )
    {
        if( Modifiers.IsEmpty() )
            return FModifierResolutionResult{};
        
        const auto BestModifiers = AnalyzeModifiers( Modifiers );
        if( !BestModifiers.IsSet() )
            return {};
        
        return CalculateResult( Modifiers, BestModifiers.GetValue() );
    }// TryResolve

    bool FModifierResolver::IsValidModifier( const FModifier& Modifier )
    {
        switch( Modifier.Type )
        {
            case EModifierType::Circumstance:
            case EModifierType::Item:
            case EModifierType::Status:                
                    return true;                
            case EModifierType::Untyped:                
                    return Modifier.Value <= 0;                
            default:
                return false;
        }        
    }//IsValidModifier

    TOptional<FModifierResolver::FAnalyzedModifiers> FModifierResolver::AnalyzeModifiers(
        const TArray<FModifier>& Modifiers )
    {
        FAnalyzedModifiers BestModifiers;
        
        for( int32 CurInd = 0; CurInd < Modifiers.Num(); CurInd++ )
        {
            if( !IsValidModifier( Modifiers[CurInd] ) )
                return {};
            
            if( Modifiers[CurInd].Type == EModifierType::Untyped ||
                Modifiers[CurInd].Value == 0 )
                continue;
            
            
            TMap<EModifierType, int32>& BestIndices = Modifiers[CurInd].Value > 0 ? 
                                                      BestModifiers.BestBonusIndices : 
                                                      BestModifiers.BestPenaltyIndices;
                
            if( int32* BestIndex = BestIndices.Find( Modifiers[CurInd].Type ); BestIndex == nullptr )
            {
                BestIndices.Add( Modifiers[CurInd].Type, CurInd );
            }
            else
            {
                const bool bIsBetter = Modifiers[CurInd].Value > 0
                    ? Modifiers[CurInd].Value > Modifiers[*BestIndex].Value
                    : Modifiers[CurInd].Value < Modifiers[*BestIndex].Value;

                if( bIsBetter )
                    *BestIndex = CurInd;
            }
            
        }
        return TOptional<FAnalyzedModifiers> { MoveTemp( BestModifiers ) };
    }//AnalyzeModifiers

    TOptional<FModifierResolutionResult> FModifierResolver::CalculateResult( const TArray<FModifier>& Modifiers,
        const FAnalyzedModifiers& BestModifiers )
    {
        FModifierResolutionResult Result;
        int64 TotalSum {};
        Result.Entries.Reserve( Modifiers.Num() );
        
        for( int32 CurInd = 0; CurInd < Modifiers.Num(); CurInd++ )
        {
            FModifierResolutionEntry CurEntry;
            CurEntry.Modifier = Modifiers[CurInd];

            if( Modifiers[CurInd].Value == 0 )
            {
                CurEntry.bApplied = false;
            }
            else if( Modifiers[CurInd].Type == EModifierType::Untyped )
            {
                CurEntry.bApplied = true;
            }
            else
            {
                const auto& BestIndices = Modifiers[CurInd].Value > 0
                        ? BestModifiers.BestBonusIndices
                        : BestModifiers.BestPenaltyIndices;
                
                const int32* BestIndex = BestIndices.Find( Modifiers[CurInd].Type );

                CurEntry.bApplied = BestIndex != nullptr && *BestIndex == CurInd;
            }
            
            if( CurEntry.bApplied )
                TotalSum += Modifiers[CurInd].Value;
            
            Result.Entries.Add( MoveTemp( CurEntry ) );
        }
        
        if( TotalSum < MIN_int32 || TotalSum > MAX_int32 )
            return {};
        
        Result.TotalModifier = static_cast<int32>( TotalSum );
        return TOptional<FModifierResolutionResult>( MoveTemp( Result ) );
    }// CalculateResult
}

