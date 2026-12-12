#pragma once

#include "Misc/Optional.h"
#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"

class IRPGRandomSource;

namespace PF2e
{
    class RPGRULES_API FCheckResolver
    {
    public:
        
        static FCheckResolveResult Resolve( const FCheckRequest& Request, IRPGRandomSource& RandomSource );
        
        static TOptional<FCheckResult> TryResolve( const FCheckRequest& Request, IRPGRandomSource& RandomSource );
    };
}

