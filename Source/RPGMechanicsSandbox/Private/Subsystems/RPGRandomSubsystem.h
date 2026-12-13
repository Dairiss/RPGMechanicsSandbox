#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"
#include "Random/IRPGRandomSource.h"
#include "RPGRandomSubsystem.generated.h"


UCLASS()
class RPGMECHANICSSANDBOX_API URPGRandomSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
    
    public:
    virtual void Initialize( FSubsystemCollectionBase& Collection ) override;
    
    virtual void Deinitialize( ) override;
    
    IRPGRandomSource* GetRandomSource() const;
    
private:
    TUniquePtr<IRPGRandomSource> RandomSource;
};
