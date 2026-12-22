#include "Interactions/RPGLock.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

DEFINE_LOG_CATEGORY_STATIC( LogRPGLock, Log, All );

ARPGLock::ARPGLock()
{
    PrimaryActorTick.bCanEverTick = false;
    
    SceneRoot = CreateDefaultSubobject<USceneComponent>( TEXT( "SceneRoot" ) );
    SetRootComponent( SceneRoot );
    
    LockMesh = CreateDefaultSubobject<UStaticMeshComponent>( TEXT( "LockMesh" ) );
    LockMesh->SetupAttachment( SceneRoot );
    
    InteractionPoint = CreateDefaultSubobject<USceneComponent>( TEXT( "InteractionPoint" ) );
    InteractionPoint->SetupAttachment( SceneRoot );
}// ARPGLock

void ARPGLock::BeginPlay()
{
    LockState = FRPGLockState::TryCreate( RequiredSuccesses );
    
    if( !LockState.IsSet() )
        UE_LOG( LogRPGLock, Error, TEXT( "%s: Invalid required successes %d" ), *GetName(), RequiredSuccesses );
    
    Super::BeginPlay();
    
    NotifyLockStateChanged();    
}// BeginPlay

const FRPGLockState* ARPGLock::GetLockState() const
{
    return LockState.IsSet() ? &LockState.GetValue() : nullptr;
}// GetLockState

int32 ARPGLock::GetDifficultyClass() const
{
    return DifficultyClass;
}// GetDifficultyClass

bool ARPGLock::CanBePicked() const
{
    return bCanBePicked;
}// CanBePicked

bool ARPGLock::TryAddSuccesses( const int32 Successes )
{
   return  TryAddSuccessesAndGetState( Successes ).IsSet();
}// TryAddSuccesses

TOptional<FRPGLockState> ARPGLock::TryAddSuccessesAndGetState( int32 Successes )
{
    if( !LockState.IsSet() || !bCanBePicked )
        return {};
    
    if( !LockState->TryAddSuccesses( Successes ) )
        return {};
    
    // Blueprint может изменить состояние замка, поэтому сохраняем текущее состояние
    const FRPGLockState StateAfterChange = LockState.GetValue();
    
    NotifyLockStateChanged();
    
    return TOptional<FRPGLockState> ( StateAfterChange );
}// TryAddSuccessesAndGetState

bool ARPGLock::Unlock()
{
    if( !LockState.IsSet() || !LockState->Unlock() )
        return false;
    
    NotifyLockStateChanged();
    return true;
}// Unlock

bool ARPGLock::TryGetInteractionLocation( FVector& OutLocation ) const
{
    if( !IsValid( InteractionPoint.Get() ) || !InteractionPoint->IsRegistered() )
        return false;
    
    OutLocation = InteractionPoint->GetComponentLocation();    
    return true;
}// TryGetInteractionLocation

void ARPGLock::NotifyLockStateChanged()
{
    if( !LockState.IsSet() || IsActorBeingDestroyed() )
        return;
    
    OnLockStateChanged( LockState->GetCurrentSuccesses(), LockState->GetRequiredSuccesses(), 
        LockState->IsUnlocked() );
}// NotifyLockStateChanged

