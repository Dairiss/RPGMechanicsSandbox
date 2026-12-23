#pragma once

#include "CoreTypes.h"
#include "Misc/TVariant.h"
#include "Templates/ValueOrError.h"
#include "Interactions/RPGPickLockTypes.h"

class ARPGLock;
class IRPGRandomSource;
class ARPGCharacterBase;
class URPGSkillDefinition;


class FRPGPickLockAction
{
public:
    static constexpr double MaxInteractionDistance = 150.0;
    
    static ERPGPickLockAccessResult CheckAccess( const ARPGCharacterBase* Performer, const ARPGLock* Target );
    
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery );
    
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery, IRPGRandomSource& RandomSource );
    
private:
    static FRPGPickLockResult ExecuteInternal( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery, IRPGRandomSource* RandomSource );
};
