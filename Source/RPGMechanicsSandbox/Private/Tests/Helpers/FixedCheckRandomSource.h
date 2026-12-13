#pragma once

#include <rapidjson/document.h>

#include "Misc/Optional.h"
#include "Random/IRPGRandomSource.h"
#include "Stats/StatsData.h"

class FFixedCheckRandomSource final : public IRPGRandomSource
{
public:

    explicit FFixedCheckRandomSource( TOptional<int32> InValue ) : Value( InValue ) 
    {};
    
    virtual TOptional<int32> GenerateInt(int32 Min, int32 Max) override
    {
        ++CallCount;
        const auto Result = Value;
        Value.Reset();
        return Result;
    }
    
    int32 GetCallCount() const
    {
        return CallCount;
    }
    
private:
    TOptional<int32> Value;
    int32 CallCount = 0;    
};
