#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "RPGCharacterBase.generated.h"

class URPGCheckComponent;
class URPGSkillDefinition;
class UAbilitySystemComponent;
class URPGCharacterStatsComponent;

UCLASS( Abstract )
class RPGMECHANICSSANDBOX_API ARPGCharacterBase : public ACharacter,
                                                  public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ARPGCharacterBase();
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	URPGCharacterStatsComponent* GetCharacterStatsComponent() const;
	
	URPGCheckComponent* GetCheckComponent() const;
	
protected:
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	
private:
	
	void GrantPickLockAbility();
	
	UPROPERTY( EditDefaultsOnly, Category = "RPG|Abilities")
	TObjectPtr<URPGSkillDefinition> PickLockSkillDefinition  = nullptr;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG | Ability System", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG | Character", meta = (AllowPrivateAccess = "true") )
	TObjectPtr<URPGCharacterStatsComponent> CharacterStatsComponent;
	
	UPROPERTY(VisibleAnywhere, Category = "RPG | Character" )
	TObjectPtr<URPGCheckComponent> CheckComponent;
	
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FRPGPickLockAbilityTestAccess;
#endif
};
