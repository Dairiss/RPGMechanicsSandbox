#pragma once

#include "Containers/Array.h"
#include "Misc/Optional.h"
#include "Templates/UnrealTemplate.h"
#include "Random/IRpgRandomSource.h"

class 
FScriptedRandomSource final : public IRpgRandomSource
{		
public:
    explicit FScriptedRandomSource( TArray<int32> InValues ) : Values( MoveTemp( InValues ) )
    {}
		
    TOptional<int32> GenerateInt( int32 /*Min*/, int32 /*Max*/ ) override
    {
        if(!Values.IsValidIndex( NextIndex ) )
            return {};
			
        return TOptional<int32>( Values[NextIndex++] );
    }
		
    int32 GetConsumedCount() const
    {
        return NextIndex;
    }
		
private:
    TArray<int32> Values;
    int32 NextIndex = 0;
};
