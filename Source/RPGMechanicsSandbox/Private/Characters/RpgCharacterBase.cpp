#include "Characters/RpgCharacterBase.h"
#include "AbilitySystemComponent.h"

ARpgCharacterBase::ARpgCharacterBase()
{
    AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent")  );
}// ARpgCharacterBase

UAbilitySystemComponent* ARpgCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent.Get();
}// GetAbilitySystemComponent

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

