#pragma once

#include "Abilities/GameplayAbility.h"
#include "RPGPickLockAbility.generated.h"

class ARPGLock;
class ARPGCharacterBase;

UCLASS( NotBlueprintable )
class URPGPickLockAbility final : public UGameplayAbility
{
    GENERATED_BODY()

public:
    URPGPickLockAbility( const FObjectInitializer& ObjectInitializer );
    
    static bool TryActivateForLock( ARPGCharacterBase& Performer, ARPGLock& Target );
    
protected:
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
        const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
    
private:
    bool RunAttempt( FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo,
        FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* Event );

};