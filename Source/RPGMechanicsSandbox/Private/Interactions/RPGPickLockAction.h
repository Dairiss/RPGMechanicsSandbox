#pragma once

#include "CoreTypes.h"
#include "Misc/TVariant.h"
#include "Templates/ValueOrError.h"
#include "Interactions/RPGPickLockTypes.h"

class ARPGLock;
class IRPGRandomSource;
class ARPGCharacterBase;
class URPGSkillDefinition;

using FRPGPickLockPrepareResult = TValueOrError<PF2e::FCheckRequest, FRPGPickLockError>;

class FRPGPickLockAction
{
public:
    static constexpr double MaxInteractionDistance = 150.0;
    
    static ERPGPickLockAccessResult CheckAccess( const ARPGCharacterBase* Performer, const ARPGLock* Target );
    
    static FRPGPickLockPrepareResult Prepare( const ARPGCharacterBase* Performer, const ARPGLock* Target,
        const URPGSkillDefinition* Thievery );
    
    // Request должен быть предварительно подготовлен для переданных Performer и Target
    // Повторный вызов может привести к новому броску и применению результата
    static FRPGPickLockResult ResolveAndApply( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const PF2e::FCheckRequest& Request, IRPGRandomSource* RandomSource = nullptr );
    
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery );
    
#if WITH_DEV_AUTOMATION_TESTS
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery, IRPGRandomSource& RandomSource );
    
#endif
    
};
