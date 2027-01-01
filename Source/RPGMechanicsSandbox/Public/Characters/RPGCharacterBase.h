#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Internationalization/Text.h"

#include "Data/Equipment/RPGThievesToolkitTypes.h"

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
	
	ERPGThievesToolkitState GetThievesToolkitState() const;
	
	// true - если состояние изменилось
	bool TryBreakThievesToolkit();
	bool TryReplaceThievesToolkit();
	bool TryRemoveThievesToolkit();
	
	const FText& GetCharacterDisplayName() const
	{
		return CharacterDisplayName;
	}
	
protected:
	virtual void BeginPlay() override;
	virtual void NotifyControllerChanged() override;
	
private:
	
	void GrantPickLockAbility();
	
	UPROPERTY( EditAnywhere, Category = "RPG | Character" )
	FText CharacterDisplayName;
	
	UPROPERTY( EditDefaultsOnly, BlueprintReadOnly, Category = "RPG | Equipment", meta = ( AllowPrivateAccess = "true" ) )
	ERPGThievesToolkitState ThievesToolkitState = ERPGThievesToolkitState::Ready;
	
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
