#include "Rulesets/PF2e/Modifiers/ModifierResolver.h"

#include "Templates/UnrealTemplate.h"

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
            const FModifier& Modifier = Modifiers[CurInd];
            if( !IsValidModifier( Modifier ) )
                return {};
            
            if( Modifier.Type == EModifierType::Untyped ||
                Modifier.Value == 0 )
                continue;
            
            
            TMap<EModifierType, int32>& BestIndices = Modifier.Value > 0 ? 
                                                      BestModifiers.BestBonusIndices : 
                                                      BestModifiers.BestPenaltyIndices;
                
            if( int32* BestIndex = BestIndices.Find( Modifier.Type ); BestIndex == nullptr )
            {
                BestIndices.Add( Modifier.Type, CurInd );
            }
            else
            {
                // При равных значениях применяется первый модификатор
                const bool bIsBetter = Modifier.Value > 0
                    ? Modifier.Value > Modifiers[*BestIndex].Value
                    : Modifier.Value < Modifiers[*BestIndex].Value;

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
            const FModifier& Modifier = Modifiers[CurInd];
            FModifierResolutionEntry CurEntry;
            CurEntry.Modifier = Modifier;

            if( Modifier.Value == 0 )
            {
                CurEntry.bApplied = false;
            }
            else if( Modifier.Type == EModifierType::Untyped )
            {
                CurEntry.bApplied = true;
            }
            else
            {
                const auto& BestIndices = Modifier.Value > 0
                        ? BestModifiers.BestBonusIndices
                        : BestModifiers.BestPenaltyIndices;
                
                const int32* BestIndex = BestIndices.Find( Modifier.Type );

                CurEntry.bApplied = BestIndex != nullptr && *BestIndex == CurInd;
            }
            
            if( CurEntry.bApplied )
                TotalSum += Modifier.Value;
            
            Result.Entries.Add( MoveTemp( CurEntry ) );
        }
        
        if( TotalSum < MIN_int32 || TotalSum > MAX_int32 )
            return {};
        
        Result.TotalModifier = static_cast<int32>( TotalSum );
        return TOptional<FModifierResolutionResult>( MoveTemp( Result ) );
    }// CalculateResult
}

