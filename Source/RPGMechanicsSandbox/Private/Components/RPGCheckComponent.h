#pragma once

#include "Components/ActorComponent.h"
#include "Components/RPGCheckTypes.h"

#include "RPGCheckComponent.generated.h"

class URPGSkillDefinition;
class IRPGRandomSource;

UCLASS( ClassGroup=(RPG) )
class RPGMECHANICSSANDBOX_API URPGCheckComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    URPGCheckComponent();
    
    FRPGPrepareCheckResult PrepareSkillCheck( const URPGSkillDefinition* SkillDefinition, int32 DifficultyClass ) const;
    
    FRPGSkillCheckResult ResolvePreparedCheck( const PF2e::FCheckRequest& Request ) const;
    FRPGSkillCheckResult ResolvePreparedCheck( const PF2e::FCheckRequest& Request, IRPGRandomSource& RandomSource ) const;
    
    FRPGSkillCheckResult ResolveSkillCheck( const URPGSkillDefinition* SkillDefinition, int32 DifficultyClass ) const;
};
