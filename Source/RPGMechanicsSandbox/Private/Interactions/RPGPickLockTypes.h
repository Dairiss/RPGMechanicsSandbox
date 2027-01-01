#pragma once

#include "Misc/Optional.h"
#include "Containers/Array.h"

#include "Components/RPGCheckTypes.h"
#include "Interactions/RPGLockState.h"
#include "Checks/RPGCheckModifierTypes.h"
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

// Причины штатного отказа, которые можно сообщить игроку
enum class ERPGPickLockRejection : uint8
{
    AlreadyUnlocked,
    NotPickable,
    TooFar,
    Obstructed,
    InsufficientProficiency,
    ToolkitMissing,
    ToolkitBroken
};

// Участники на момент запуска команды
struct FRPGPickLockNames
{
    FText PerformerName;
    FText TargetName;
};

FRPGPickLockNames MakePickLockNames( const FText& PerformerName, const FText& TargetName );

struct FRPGPickLockOutcome
{
    PF2e::FCheckResult CheckResult;
    
    // ModifierSources[i] соответствует CheckResult.ModifierResolution.Entries[i],
    // включая модификаторы, которые не были применены при расчёте
    TArray<FRPGModifierSourceSnapshot> ModifierSources;
    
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

TOptional<ERPGPickLockRejection> GetPickLockRejection( const FRPGPickLockError& Error );

const TCHAR* LexToString( ERPGPickLockActionError Error );
const TCHAR* LexToString( ERPGPickLockAccessResult Result );