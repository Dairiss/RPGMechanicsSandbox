#pragma once

#include "CoreTypes.h"
#include "Misc/TVariant.h"
#include "Templates/ValueOrError.h"
#include "Components/RPGCheckTypes.h"
#include "Interactions/RPGLockState.h"
#include "Random/IRPGRandomSource.h"
#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"

class ARPGLock;
class IPRGRandomSource;
class ARPGCharacterBase;
class URPGSkillDefinition;

enum class ERPGPickLockAccessResult : uint8
{
    Allowed,
    
    InvalidPerformer,
    InvalidTarget,
    InvalidWorld,
    InvalidLockState,
    InvalidInteractionPoint,
    InvalidPerformerLocation,
    InvalidInteractionLocation,
    
    AlreadyUnlocked,
    NotPickable,
    TooFar,
    Obstructed
};

enum class ERPGPickLockActionError : uint8
{
    WrongSkillDefinition,
    InsufficientProficiency,
    MissingCheckComponent,
    InvalidDegree,
    ProgressApplicationFailed
};

struct FRPGPickLockOutcome
{
    PF2e::FCheckResult CheckResult;
    int32 PreviousSuccesses;
    int32 SuccessesToAdd;
    
    FRPGLockState StateAfter; // копия до изменения в Blueprints
    
    int32 GetAppliedSuccesses() const
    {
        return StateAfter.GetCurrentSuccesses() - PreviousSuccesses;
    }
};

using FRPGPickLockError = TVariant<ERPGPickLockAccessResult, ERPGPickLockActionError, FRPGSkillCheckError>;
using FRPGPickLockResult = TValueOrError<FRPGPickLockOutcome, FRPGPickLockError>;

const TCHAR* LexToString( ERPGPickLockActionError Error );

class FRPGPickLockAction
{
public:
    static constexpr double MaxInteractionDistance = 150.0;
    
    static ERPGPickLockAccessResult CheckAccess( const ARPGCharacterBase* Performer, const ARPGLock* Target );
    
    static const TCHAR* GetAccessResultName( ERPGPickLockAccessResult Result);
    
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery );
    
    static FRPGPickLockResult Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery, IRPGRandomSource& RandomSource );
    
private:
    static FRPGPickLockResult ExecuteInternal( const ARPGCharacterBase* Performer, ARPGLock* Target,
        const URPGSkillDefinition* Thievery, IRPGRandomSource* RandomSource );
};
