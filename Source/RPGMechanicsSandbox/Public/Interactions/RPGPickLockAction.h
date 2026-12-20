#pragma once

#include "CoreTypes.h"

class ARPGCharacterBase;
class ARPGLock;

enum class ERPGPickLockAccessResult : uint8
{
    Allowed,
    
    InvalidPerformer,
    InvalidTarget,
    InvalidWorld,
    InvalidLockState,
    InvalidInteractionPoint,
    InvalidLocation,
    
    AlreadyUnlocked,
    NotPickable,
    TooFar,
    Obstructed
};

class RPGMECHANICSSANDBOX_API FRPGPickLockAction
{
public:
    static constexpr double MaxInteractionDistance = 150.0;
    
    static ERPGPickLockAccessResult CheckAccess( const ARPGCharacterBase* Performer, const ARPGLock* Target );
    
    static const TCHAR* GetAccessResultName( ERPGPickLockAccessResult Result);
    
};
