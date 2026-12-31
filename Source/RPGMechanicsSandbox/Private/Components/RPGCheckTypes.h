#pragma once

#include "CoreTypes.h"
#include "Misc/TVariant.h"
#include "Templates/ValueOrError.h"

#include "Containers/Array.h"
#include "Containers/UnrealString.h"

#include "Checks/RPGCheckModifierTypes.h"

#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"


enum class ERPGCheckPreparationError : uint8
{
    MissingSkillDefinition,
    InvalidSkillDefinition,
    MissingCharacterStats,
    InvalidAttribute,
    MissingOrInvalidProficiency,
    InvalidProficiencyMapping,
    MissingAbilitySystemComponent,
    ModifierCollectionFailed
};

enum class ERPGCheckRuntimeError : uint8
{
    MissingWorld,
    MissingGameInstance,
    MissingRandomSubsystem,
    MissingRandomSource
};

struct FRPGPreparedSkillCheck
{
    PF2e::FCheckRequest Request;
    
    // ModifierSources[i] соответствует Request.Modifiers[i]
    // Порядок и количество элементов должны совпадать
    TArray<FRPGModifierSourceSnapshot> ModifierSources;
};

using FRPGPrepareCheckResult = TValueOrError<FRPGPreparedSkillCheck, ERPGCheckPreparationError>;
using FRPGSkillCheckError = TVariant<ERPGCheckPreparationError, ERPGCheckRuntimeError, PF2e::ECheckResolveError>;
using FRPGSkillCheckResult = TValueOrError<PF2e::FCheckResult, FRPGSkillCheckError>;

const TCHAR* LexToString( ERPGCheckPreparationError Error);
const TCHAR* LexToString( ERPGCheckRuntimeError Error);
FString LexToString( const FRPGSkillCheckError& Error);