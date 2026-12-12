#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "RPGCharacterBase.generated.h"

class UAbilitySystemComponent;
class URPGCharacterStatsComponent;
class URPGCheckComponent;
class URPGSkillDefinition;

UCLASS( Abstract )
class RPGMECHANICSSANDBOX_API ARPGCharacterBase : public ACharacter,
                                                  public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ARPGCharacterBase();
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
	
	UPROPERTY(VisibleAnywhere, Category = "RPG | Character" )
	TObjectPtr<URPGCheckComponent> CheckComponent;
};
