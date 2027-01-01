#pragma once

#include "CoreTypes.h"
#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "UObject/ObjectPtr.h"
#include "GameFramework/Actor.h"
#include "Internationalization/Text.h"

#include "Interactions/RPGLockState.h"

#include "RPGLock.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class RPGMECHANICSSANDBOX_API ARPGLock : public AActor
{
    GENERATED_BODY()

public:
    ARPGLock();
    
    // До успешной инициализации возвращает nullptr
    const FRPGLockState* GetLockState() const;
    
    int32 GetDifficultyClass() const;
    bool CanBePicked() const;
    
    bool TryAddSuccesses( const int32 Successes );
    
    // Возвращает состояние после изменения прогресса, зафиксированное до вызова Blueprint-события
    TOptional<FRPGLockState> TryAddSuccessesAndGetState( int32 Successes );
    
    UFUNCTION(BlueprintCallable, Category = "RPG|Lock" )
    bool Unlock();
    
    bool TryGetInteractionLocation( FVector& OutLocation ) const;

    const FText& GetLockDisplayName() const
    {
        return LockDisplayName;
    }
    
protected:
    virtual void BeginPlay() override;
    
    UFUNCTION( BlueprintImplementableEvent, Category = "RPG|Lock" )
    void OnLockStateChanged( int32 InCurrentSuccesses, int32 InRequiredSuccesses, bool bIsUnlocked );

private:
    
#if WITH_DEV_AUTOMATION_TESTS
    friend struct FRPGLockTestAccess;
#endif
    
    void NotifyLockStateChanged();
    
    UPROPERTY( VisibleAnywhere, Category = "Components" )
    TObjectPtr<USceneComponent> SceneRoot;
    
    UPROPERTY( VisibleAnywhere, Category = "Components" )
    TObjectPtr<UStaticMeshComponent> LockMesh;
    
    UPROPERTY( VisibleAnywhere, Category = "Components" )
    TObjectPtr<USceneComponent> InteractionPoint;
    
    UPROPERTY( EditAnywhere, Category = "RPG|Lock" )
    FText LockDisplayName;
    
    UPROPERTY( EditAnywhere, Category = "RPG|Lock", meta = ( ClampMin = "1" ) )
    int32 RequiredSuccesses  = 1;
    
    UPROPERTY( EditAnywhere, Category = "RPG|Lock" )
    int32 DifficultyClass = 20;
    
    UPROPERTY( EditAnywhere, Category = "RPG|Lock" )
    bool bCanBePicked = true;
    
    TOptional<FRPGLockState> LockState;
};
