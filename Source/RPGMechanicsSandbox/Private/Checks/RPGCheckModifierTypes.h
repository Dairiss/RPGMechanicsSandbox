#pragma once

#include "CoreTypes.h"
#include "Misc/Optional.h"
#include "UObject/NameTypes.h"
#include "UObject/ObjectMacros.h"
#include "GameplayTagContainer.h"

#include "RPGCheckModifierTypes.generated.h"

UENUM()
enum class ERPGModifierType : uint8 
{
    Circumstance,
    Item,
    Status,
    Untyped
};

USTRUCT()
struct FRPGCheckModifierRule
{
    GENERATED_BODY()
    
    UPROPERTY(EditDefaultsOnly, Category = "Modifier")
    FName RuleId;
    
    UPROPERTY( EditDefaultsOnly, Category = "Modifier" )
    ERPGModifierType Type = ERPGModifierType::Status;
    
    UPROPERTY( EditDefaultsOnly, Category = "Modifier" )
    int32 Value = 0;
    
    UPROPERTY( EditDefaultsOnly, Category = "Applicability" )
    FGameplayTagQuery ApplicabilityQuery;    
};

enum class ERPGCheckModifierRuleError : uint8
{
    MissingRuleId,
    InvalidModifierType,
    PositiveUntypedModifier,
    EmptyApplicabilityQuery
};

namespace RPGChecks
{
    TOptional<ERPGCheckModifierRuleError> ValidateModifierRule( const FRPGCheckModifierRule& Rule );    
}
