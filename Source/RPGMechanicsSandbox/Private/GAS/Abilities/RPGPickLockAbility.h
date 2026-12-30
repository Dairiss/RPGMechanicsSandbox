#pragma once

#include "Abilities/GameplayAbility.h"
#include "Data/Equipment/RPGThievesToolkitTypes.h"
#include "RPGPickLockAbility.generated.h"

class ARPGLock;
class ARPGCharacterBase;

#if WITH_DEV_AUTOMATION_TESTS
class IRPGRandomSource;
#endif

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

    
#if WITH_DEV_AUTOMATION_TESTS
    friend struct FRPGPickLockAbilityTestAccess;

    IRPGRandomSource* TestRandomSource = nullptr;

    bool bRejectCommitForTest = false;

    int32 TestCommitChecks = 0;

    virtual bool CommitCheck(
        FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        FGameplayAbilityActivationInfo ActivationInfo,
        FGameplayTagContainer* OptionalRelevantTags ) override;
#endif
};