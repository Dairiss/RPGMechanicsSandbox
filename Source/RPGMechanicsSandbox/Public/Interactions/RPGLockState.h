#pragma once

#include "CoreTypes.h"
#include "Misc/Optional.h"

class RPGMECHANICSSANDBOX_API FRPGLockState
{
public:
    static TOptional<FRPGLockState> TryCreate( int32 InRequiredSuccess );
    
    int32 GetRequiredSuccesses() const;
    int32 GetCurrentSuccesses() const;
    
    bool IsUnlocked() const;
    
    // true только при изменении прогресса
    bool TryAddSuccesses( int32 Success );
    
    // Открытие замка не взломом, например ключ\рычаг
    bool Unlock();
    
private:
    explicit FRPGLockState( int32 InRequiredSuccess );
    
    int32 RequiredSuccesses;
    int32 CurrentSuccesses = 0;   
    bool bUnlocked = false;
};
