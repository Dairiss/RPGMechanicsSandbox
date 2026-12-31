#pragma once

#include "CoreTypes.h"
#include "UObject/NameTypes.h"
#include "GameplayTagContainer.h"
#include "UObject/ObjectMacros.h"
#include "Containers/UnrealString.h"
#include "Internationalization/Text.h"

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
    
    UPROPERTY(EditDefaultsOnly, Category = "Modifier" )
    FText SourceDisplayName = FText::GetEmpty();
};

struct FRPGModifierSourceSnapshot
{
    FString Source;
    FText DisplayName;
};
