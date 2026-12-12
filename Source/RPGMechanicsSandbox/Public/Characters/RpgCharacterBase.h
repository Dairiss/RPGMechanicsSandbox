#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "RpgCharacterBase.generated.h"

class UAbilitySystemComponent;
class URPGCharacterStatsComponent;

UCLASS( Abstract )
class RPGMECHANICSSANDBOX_API ARpgCharacterBase : public ACharacter,
                                                  public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ARpgCharacterBase();
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	URPGCharacterStatsComponent* GetCharacterStatsComponent() const;
	
protected:
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	
private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG | Ability System", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG | Character", meta = (AllowPrivateAccess = "true") )
	TObjectPtr<URPGCharacterStatsComponent> CharacterStatsComponent;
};
