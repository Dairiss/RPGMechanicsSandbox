#include "Characters/RpgCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "Components/RpgCharacterStatsComponent.h"


ARpgCharacterBase::ARpgCharacterBase()
{
    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>( TEXT( "AbilitySystemComponent")  );
    
    CharacterStatsComponent = CreateDefaultSubobject<URPGCharacterStatsComponent>( TEXT( "CharacterStatsComponent" ) );
}// ARpgCharacterBase

UAbilitySystemComponent* ARpgCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent.Get();
}// GetAbilitySystemComponent

URPGCharacterStatsComponent* ARpgCharacterBase::GetCharacterStatsComponent() const
{
    return CharacterStatsComponent.Get();
}// GetCharacterStatsComponent

void ARpgCharacterBase::BeginPlay()
{
    AbilitySystemComponent->InitAbilityActorInfo( this, this );
    
    Super::BeginPlay();
}// BeginPlay

void ARpgCharacterBase::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();
    
    if( AbilitySystemComponent && 
        AbilitySystemComponent->GetAvatarActor() == this )
        AbilitySystemComponent->RefreshAbilityActorInfo();
}// NotifyControllerChanged

