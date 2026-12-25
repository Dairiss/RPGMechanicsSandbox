#include "GAS/Abilities/RPGPickLockAbility.h"

#include "Abilities/GameplayAbilityTypes.h"

URPGPickLockAbility::URPGPickLockAbility( const FObjectInitializer& ObjectInitializer ) : Super( ObjectInitializer )
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    bRetriggerInstancedAbility = false;
}// URPGPickLockAbility
