#include "Checks/RPGCheckModifierTypes.h"
#include "RulesBridge/RPGRulesConversion.h"

namespace RPGChecks
{
    TOptional<ERPGCheckModifierRuleError> ValidateModifierRule( const FRPGCheckModifierRule& Rule )
    {
        using EError = ERPGCheckModifierRuleError;
        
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
}
