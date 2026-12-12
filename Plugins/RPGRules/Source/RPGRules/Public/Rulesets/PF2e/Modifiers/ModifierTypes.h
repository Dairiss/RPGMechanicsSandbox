#pragma once

#include "CoreTypes.h"
#include "Containers/Array.h"
#include "Containers/UnrealString.h"

namespace PF2e
{
    enum class EModifierType : uint8
    {
        Circumstance,
        Status,
        Item,
        Untyped
    };

    struct RPGRULES_API FModifier
    {
        EModifierType Type = EModifierType::Untyped;
        int32 Value = 0;
        FString Source;
    };
    
    struct RPGRULES_API FModifierResolutionEntry
    {
        FModifier Modifier;
        bool bApplied = false;
    };
    
    struct RPGRULES_API FModifierResolutionResult
    {
        int32 TotalModifier = 0;
        TArray<FModifierResolutionEntry> Entries;
    };
}
