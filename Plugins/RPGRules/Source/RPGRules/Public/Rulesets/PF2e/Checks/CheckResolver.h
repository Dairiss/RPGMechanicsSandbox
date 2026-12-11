// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Misc/Optional.h"
#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"

class IRpgRandomSource;

namespace PF2e
{
    class RPGRULES_API FCheckResolver
    {
    public:
        static TOptional<FCheckResult> TryResolve( const FCheckRequest& Request, IRpgRandomSource& RandomSource );
    };
}

