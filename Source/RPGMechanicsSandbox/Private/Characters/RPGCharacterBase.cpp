#include "Characters/RPGCharacterBase.h"

#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"

#include "Templates/SubclassOf.h"
#include "UObject/UObjectGlobals.h"

#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Data/Skills/RPGSkillDefinition.h"
#include "GAS/Abilities/RPGPickLockAbility.h"

#include "RPGMechanicsSandbox.h"



ARPGCharacterBase::ARPGCharacterBase()
{
    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>( TEXT( "AbilitySystemComponent")  );
    CharacterStatsComponent = CreateDefaultSubobject<URPGCharacterStatsComponent>( TEXT( "CharacterStatsComponent" ) );
    CheckComponent = CreateDefaultSubobject<URPGCheckComponent>( TEXT( "CheckComponent" ) );
}// ARpgCharacterBase

UAbilitySystemComponent* ARPGCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent.Get();
}// GetAbilitySystemComponent

URPGCharacterStatsComponent* ARPGCharacterBase::GetCharacterStatsComponent() const
{
    return CharacterStatsComponent.Get();
}// GetCharacterStatsComponent

URPGCheckComponent* ARPGCharacterBase::GetCheckComponent() const
{
    return CheckComponent.Get();
}// GetCheckComponent

ERPGThievesToolkitState ARPGCharacterBase::GetThievesToolkitState() const
{
    return ThievesToolkitState;
}// GetThievesToolkitState

bool ARPGCharacterBase::TryBreakThievesToolkit()
{
    using EState = ERPGThievesToolkitState;
    if( !HasAuthority() || IsActorBeingDestroyed() || ThievesToolkitState != EState::Ready )
        return false;
    
    ThievesToolkitState = EState::Broken;
    return true;
}// TryBreakThievesToolkitState

bool ARPGCharacterBase::TryReplaceThievesToolkit()
{
    using EState = ERPGThievesToolkitState;
    if( !HasAuthority() || IsActorBeingDestroyed() )
        return false;
        
    if( ThievesToolkitState != EState::Missing && ThievesToolkitState != EState::Broken )
        return false;
    
    ThievesToolkitState = EState::Ready;
    return true;
}// TryRepalceThievesToolkitState

bool ARPGCharacterBase::TryRemoveThievesToolkit()
{
    using EState = ERPGThievesToolkitState;
    if( !HasAuthority() || IsActorBeingDestroyed() )
            return false;
    
    if( ThievesToolkitState != EState::Ready && ThievesToolkitState != EState::Broken )
        return false;
    
    ThievesToolkitState = EState::Missing;
    return true;
}// TryRemoveThievesToolkitState

void ARPGCharacterBase::BeginPlay()
{
    if( IsValid( AbilitySystemComponent.Get() ) )
    {
        AbilitySystemComponent->InitAbilityActorInfo( this, this );
        GrantPickLockAbility();
    }
    else
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "Missing AbilitySystemComponent on %s" ), 
            *GetNameSafe( this ) );
    }
    
    Super::BeginPlay();    
}// BeginPlay

void ARPGCharacterBase::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();
    
    if( AbilitySystemComponent && 
        AbilitySystemComponent->GetAvatarActor() == this )
        AbilitySystemComponent->RefreshAbilityActorInfo();
}// NotifyControllerChanged

void ARPGCharacterBase::GrantPickLockAbility()
{
    if( !HasAuthority() || !PickLockSkillDefinition )
        return;
    
    UAbilitySystemComponent* ASC = AbilitySystemComponent.Get();
    URPGSkillDefinition* Skill = PickLockSkillDefinition.Get();
    
    if( !IsValid( Skill ) || 
        ASC->GetOwnerActor() != this || ASC->GetAvatarActor() != this )
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock: invalid skill or ASC actor info on %s" ),
            *GetNameSafe( this ) );
        return;
    }
    
    const TSubclassOf<UGameplayAbility> AbilityClass = URPGPickLockAbility::StaticClass();    
    if( const FGameplayAbilitySpec* Existing = ASC-> FindAbilitySpecFromClass( AbilityClass ) )
    {
        if( Existing->SourceObject.Get() != Skill )
        {
            UE_LOG( LogRPGMechanicsSandbox, Error, 
                TEXT( "PickLock: conflicting source on %s ( existing=%s, requested=%s )" ),
                *GetNameSafe( this ), *GetNameSafe( Existing->SourceObject.Get() ), *GetNameSafe( Skill ) );
        }
        
        return;
    }
    
    const FGameplayAbilitySpec Spec( AbilityClass, 1, INDEX_NONE, Skill );
    const FGameplayAbilitySpecHandle Granted = ASC->GiveAbility( Spec );
    
    if( !Granted.IsValid() )
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock: GiveAbility failed on %s" ), *GetNameSafe( this ) );
    }
}// GrantPickLockAbility
