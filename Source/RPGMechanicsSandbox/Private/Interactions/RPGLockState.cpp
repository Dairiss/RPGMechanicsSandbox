#include "Interactions/RPGLockState.h"

#include "Math/UnrealMathUtility.h"

FRPGLockState::FRPGLockState( int32 InRequiredSuccess ) : RequiredSuccesses{ InRequiredSuccess }
{}

TOptional<FRPGLockState> FRPGLockState::TryCreate( int32 InRequiredSuccess )
{
    if( InRequiredSuccess <= 0 )
        return {};
    
    return TOptional<FRPGLockState>{ FRPGLockState{ InRequiredSuccess } };
}// TryCreate

int32 FRPGLockState::GetRequiredSuccesses() const
{
    return RequiredSuccesses;
}// GetRequiredSuccess

int32 FRPGLockState::GetCurrentSuccesses() const
{
    return CurrentSuccesses;
}// GetCurrentSuccess

bool FRPGLockState::IsUnlocked() const
{
    return bUnlocked;
}// IsUnlocked

bool FRPGLockState::TryAddSuccesses( int32 Success )
{
    if( Success <= 0 || IsUnlocked() )
        return false;
    
    // Во избежании переполнения при сложении
    const int32 RemainingSuccesses = RequiredSuccesses - CurrentSuccesses;
    const int32 AppliedSuccess = FMath::Min( Success, RemainingSuccesses );    
    CurrentSuccesses += AppliedSuccess;
    
    if( CurrentSuccesses == RequiredSuccesses )
        Unlock();
        
    return true;
}// TryAndSuccesses

bool FRPGLockState::Unlock()
{
    if( IsUnlocked() )
        return false;
    
    bUnlocked = true;
    
    return true;
}// Unlock

