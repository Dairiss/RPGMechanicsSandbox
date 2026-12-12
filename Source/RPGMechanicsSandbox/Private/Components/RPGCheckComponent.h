#pragma once

#include "Components/ActorComponent.h"
#include "Templates/ValueOrError.h"

#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"

#include "RPGCheckComponent.generated.h"

class URPGSkillDefinition;

enum class ERPGCheckPreparationError : uint8
{
    MissingSkillDefinition,
    InvalidSkillDefinition,
    MissingCharacterStats,
    InvalidAttribute,
    MissingOrInvalidProficiency,
    InvalidProficiencyMapping
};

using FRPGPrepareCheckResult = TValueOrError<PF2e::FCheckRequest, ERPGCheckPreparationError>;

UCLASS( ClassGroup=(RPG) )
class RPGMECHANICSSANDBOX_API URPGCheckComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    URPGCheckComponent();
    
    FRPGPrepareCheckResult PrepareSkillCheck( const URPGSkillDefinition* SkillDefinition, int32 DifficultyClass ) const;

};
