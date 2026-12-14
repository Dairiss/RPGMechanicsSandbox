#pragma once

#include "CoreTypes.h"
#include "Containers/Array.h"
#include "Misc/Optional.h"

struct FRPGCheckModifierRule;

enum class ERPGCheckModifierValidationError : uint8
{
    MissingRuleId,
    InvalidModifierType,
    PositiveUntypedModifier,
    EmptyApplicabilityQuery,
    EmptyRules,
    DuplicateRuleId
};

struct FRPGCheckModifierValidationFailure
{
    ERPGCheckModifierValidationError Error;
    int32 RuleIndex = INDEX_NONE;
};

namespace RPGChecks
{
    TOptional<ERPGCheckModifierValidationError> ValidateModifierRule( const FRPGCheckModifierRule& Rule );  
    
    TOptional<FRPGCheckModifierValidationFailure> ValidateModifierRules( const TArray<FRPGCheckModifierRule>& Rules );
    
    const TCHAR* LexToString( ERPGCheckModifierValidationError Error );
}
