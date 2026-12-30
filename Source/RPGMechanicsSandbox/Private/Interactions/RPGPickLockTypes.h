#pragma once

#include "Components/RPGCheckTypes.h"
#include "Interactions/RPGLockState.h"
#include "Data/Equipment/RPGThievesToolkitTypes.h"
#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"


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
    ProgressApplicationFailed,
    DifficultyClassChanged,
    ToolkitMissing,
    ToolkitBroken,
    InvalidToolkitState,
    ToolkitApplicationFailed
};

struct FRPGPickLockOutcome
{
    PF2e::FCheckResult CheckResult;
    int32 PreviousSuccesses;
    int32 SuccessesToAdd;
    
    FRPGLockState StateAfter; // копия до изменения в Blueprints
    ERPGThievesToolkitState ToolkitBefore;
    ERPGThievesToolkitState ToolkitAfter;
    
    int32 GetAppliedSuccesses() const
    {
        return StateAfter.GetCurrentSuccesses() - PreviousSuccesses;
    }
};

using FRPGPickLockError = TVariant<ERPGPickLockAccessResult, ERPGPickLockActionError, FRPGSkillCheckError>;
using FRPGPickLockResult = TValueOrError<FRPGPickLockOutcome, FRPGPickLockError>;

const TCHAR* LexToString( ERPGPickLockActionError Error );
const TCHAR* LexToString( ERPGPickLockAccessResult Result );