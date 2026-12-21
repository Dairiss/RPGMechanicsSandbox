#include "Characters/RPGCharacterBase.h"
#include "AbilitySystemComponent.h"

#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"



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

void ARPGCharacterBase::BeginPlay()
{
    AbilitySystemComponent->InitAbilityActorInfo( this, this );
    
    Super::BeginPlay();    
}// BeginPlay

void ARPGCharacterBase::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();
    
    if( AbilitySystemComponent && 
        AbilitySystemComponent->GetAvatarActor() == this )
        AbilitySystemComponent->RefreshAbilityActorInfo();
}// NotifyControllerChanged
