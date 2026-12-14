#pragma once

#include "GameplayEffectComponent.h"
#include "Checks/RPGCheckModifierTypes.h"
#include "RPGCheckModifiersGEComponent.generated.h"


UCLASS( DisplayName = "RPG Check Modifiers")
class RPGMECHANICSSANDBOX_API URPGCheckModifiersGEComponent : public UGameplayEffectComponent
{
    GENERATED_BODY()
    
public:
    const TArray<FRPGCheckModifierRule>& GetRules() const { return Rules; }
    
#if WITH_EDITOR
    virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
    
private:
    
    // Для тестирования
    friend class FRPGGASModifierCollectorTest;
    friend class FRPGCheckComponentGASIntegrationTest;
    
    UPROPERTY( EditDefaultsOnly, Category = "RPG|Check Modifiers", meta = (TitleProperty = "RuleId") )
    TArray<FRPGCheckModifierRule> Rules;
};
