#include "Checks/RPGCheckModifierValidation.h"
#include "Checks/RPGCheckModifierTypes.h"
#include "RulesBridge/RPGRulesConversion.h"

#include "Containers/Set.h"

namespace RPGChecks
{
    TOptional<ERPGCheckModifierValidationError> ValidateModifierRule( const FRPGCheckModifierRule& Rule )
    {
        using EError = ERPGCheckModifierValidationError;
        
        if( Rule.RuleId.IsNone() )
            return EError::MissingRuleId;
        
        if( !RPGRulesConversion::TryToCore( Rule.Type ).IsSet() )
            return EError::InvalidModifierType;
        
        if( Rule.Type == ERPGModifierType::Untyped && 
            Rule.Value > 0)
            return EError::PositiveUntypedModifier;
        
        if( Rule.ApplicabilityQuery.IsEmpty() )
            return EError::EmptyApplicabilityQuery;
        
        return {};
    }// ValidateModifierRule
    
    
    TOptional<FRPGCheckModifierValidationFailure> ValidateModifierRules( const TArray<FRPGCheckModifierRule>& Rules )
    {
        using EError = ERPGCheckModifierValidationError;
        using FFailure = FRPGCheckModifierValidationFailure;
        
        if( Rules.IsEmpty() )
            return FFailure { .Error = EError::EmptyRules };
        
        TSet<FName> UsedRuleIds;
        UsedRuleIds.Reserve( Rules.Num() );
        
        for( int32 Index = 0; Index < Rules.Num(); ++Index )
        {
            const auto& Rule = Rules[Index];
            
            if( const auto Error = ValidateModifierRule( Rule ); 
                Error.IsSet() )
                return FFailure 
                {
                    .Error = Error.GetValue(),
                    .RuleIndex = Index
                };
            
            if( UsedRuleIds.Contains( Rule.RuleId ) )
                return FFailure
                {
                    .Error = EError::DuplicateRuleId,
                    .RuleIndex = Index
                };
            
            UsedRuleIds.Add( Rule.RuleId );
        }
        
        return {};
    }// ValidateModifierRules

    const TCHAR* LexToString( ERPGCheckModifierValidationError Error )
    {
        using enum ERPGCheckModifierValidationError;

        switch( Error )
        {
            case MissingRuleId:
                return TEXT( "MissingRuleId" );
            case InvalidModifierType:
                return TEXT( "InvalidModifierType" );
            case PositiveUntypedModifier:
                return TEXT( "PositiveUntypedModifier" );
            case EmptyApplicabilityQuery:
                return TEXT( "EmptyApplicabilityQuery" );
            case EmptyRules:
                return TEXT( "EmptyRules" );
            case DuplicateRuleId:
                return TEXT( "DuplicateRuleId" );
        }
        
        return TEXT( "UnknownModifierValidationError" );
    }// LexToString
}
