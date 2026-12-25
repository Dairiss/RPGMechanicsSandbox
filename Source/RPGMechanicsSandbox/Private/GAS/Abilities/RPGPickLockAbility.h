#pragma once

#include "Abilities/GameplayAbility.h"
#include "RPGPickLockAbility.generated.h"

UCLASS( NotBlueprintable )
class URPGPickLockAbility final : public UGameplayAbility
{
    GENERATED_BODY()

public:
    URPGPickLockAbility( const FObjectInitializer& ObjectInitializer );
};