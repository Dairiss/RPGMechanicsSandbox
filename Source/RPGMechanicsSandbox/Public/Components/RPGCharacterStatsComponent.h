#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"

#include "Data/RPGProficiencyTypes.h"
#include "Data/RPGCharacterStatsTypes.h"
#include "RPGCharacterStatsComponent.generated.h"

struct FRPGCharacterStatsData;

UCLASS( ClassGroup=( RPG ) )
class RPGMECHANICSSANDBOX_API URPGCharacterStatsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    URPGCharacterStatsComponent();
    
    int32 GetCharacterLevel() const;
    
    TOptional<int32> TryGetAttributeModifier( ERPGAttribute Attribute ) const;
    
    TOptional<ERPGProficiencyRank> TryGetProficiencyRank( FGameplayTag ProficiencyTag ) const;
    
    bool TryApplyStatsData( const FRPGCharacterStatsData& Data );

private:
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "RPG | Attributes", 
        meta = ( AllowPrivateAccess = "true", ClampMin = "1", ClampMax = "20" )  )
    int32 CharacterLevel = 1;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "RPG | Attributes", meta = ( AllowPrivateAccess = "true" )  )
    FRPGAttributeModifiers AttributeModifiers;
    
    UPROPERTY( EditAnywhere, BlueprintReadOnly, Category = "RPG | Proficiencies", 
        meta = ( AllowPrivateAccess = "true", Categories = "Proficiency" ) )
    TMap<FGameplayTag, ERPGProficiencyRank> Proficiencies;    
    
};
