#include "Characters/RPGCharacterBase.h"
#include "AbilitySystemComponent.h"

#include "Components/RPGCheckComponent.h"
#include "Components/RpgCharacterStatsComponent.h"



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

void ARPGCharacterBase::BeginPlay()
{
    AbilitySystemComponent->InitAbilityActorInfo( this, this );
    
    Super::BeginPlay();
    
    TestSkillCheck();
    
}// BeginPlay

void ARPGCharacterBase::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();
    
    if( AbilitySystemComponent && 
        AbilitySystemComponent->GetAvatarActor() == this )
        AbilitySystemComponent->RefreshAbilityActorInfo();
}// NotifyControllerChanged
