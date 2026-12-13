#pragma once

#include "CoreTypes.h"
#include "Misc/Optional.h"
#include "UObject/ObjectMacros.h"
#include "RPGCharacterStatsTypes.generated.h"

UENUM( BlueprintType )
enum class ERPGAttribute : uint8 
{
    Strength,
    Dexterity,
    Constitution,
    Intelligence,
    Wisdom,
    Charisma
};

USTRUCT( BlueprintType )
struct FRPGAttributeModifiers
{
    GENERATED_BODY()
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes" )
    int32 Strength = 0;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    int32 Dexterity = 0;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    int32 Constitution = 0;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    int32 Intelligence = 0;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    int32 Wisdom = 0;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "Attributes")
    int32 Charisma = 0;
    
    TOptional<int32> TryGetModifier( ERPGAttribute Attribute ) const;
};