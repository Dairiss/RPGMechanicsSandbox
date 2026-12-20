#include "Interactions/RPGPickLockAction.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"
#include "Characters/RPGCharacterBase.h"

#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Engine/EngineTypes.h"

#include "Math/Vector.h"
#include "Math/UnrealMathUtility.h"

#include "CollisionQueryParams.h"
#include "UObject/UObjectGlobals.h"

ERPGPickLockAccessResult FRPGPickLockAction::CheckAccess( const ARPGCharacterBase* Performer, const ARPGLock* Target )
{
    if( !IsValid( Performer ) || Performer->IsActorBeingDestroyed() )
        return ERPGPickLockAccessResult::InvalidPerformer;
    
    if( !IsValid( Target ) || Target->IsActorBeingDestroyed() )
        return ERPGPickLockAccessResult::InvalidTarget;
    
    UWorld* World = Performer->GetWorld();
    if( !IsValid( World ) || World != Target->GetWorld() || !World->GetPhysicsScene() )
        return ERPGPickLockAccessResult::InvalidWorld;
    
    const FRPGLockState* LockState = Target->GetLockState();
    if( !LockState )
        return ERPGPickLockAccessResult::InvalidLockState;
    
    if( LockState->IsUnlocked() )
        return ERPGPickLockAccessResult::AlreadyUnlocked;
    
    if( !Target->CanBePicked() )
        return ERPGPickLockAccessResult::NotPickable;
    
    FVector EndPoint;
    if( !Target->TryGetInteractionLocation( EndPoint ) )
        return ERPGPickLockAccessResult::InvalidInteractionPoint;
    
    if( EndPoint.ContainsNaN() )
        return ERPGPickLockAccessResult::InvalidInteractionLocation;
    
    const FVector StartPoint = Performer->GetActorLocation();
    if( StartPoint.ContainsNaN() )
        return ERPGPickLockAccessResult::InvalidPerformerLocation;
    
    
    const double DistanceSquared = FVector::DistSquared( StartPoint, EndPoint );
    if( DistanceSquared > FMath::Square( MaxInteractionDistance ) )
        return ERPGPickLockAccessResult::TooFar;
    
    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;
    QueryParams.AddIgnoredActor( Performer );
    QueryParams.AddIgnoredActor( Target );
    
    FHitResult Hit;
    
    const bool bBlocked = World->LineTraceSingleByChannel( Hit, StartPoint, EndPoint, ECC_Visibility, 
        QueryParams );

    if( bBlocked )
        return ERPGPickLockAccessResult::Obstructed;
    
    return ERPGPickLockAccessResult::Allowed;
}// CheckAccess

const TCHAR* FRPGPickLockAction::GetAccessResultName( ERPGPickLockAccessResult Result )
{
    switch( Result )
    {
        case ERPGPickLockAccessResult::Allowed:
            return TEXT( "Allowed" );
        case ERPGPickLockAccessResult::InvalidPerformer:
            return TEXT( "InvalidPerformer" );
        case ERPGPickLockAccessResult::InvalidTarget:
            return TEXT( "InvalidTarget" );
        case ERPGPickLockAccessResult::InvalidWorld:
            return TEXT( "InvalidWorld" );
        case ERPGPickLockAccessResult::InvalidLockState:
            return TEXT( "InvalidLockState" );
        case ERPGPickLockAccessResult::InvalidInteractionPoint:
            return TEXT( "InvalidInteractionPoint" );
        case ERPGPickLockAccessResult::InvalidPerformerLocation:
            return TEXT( "InvalidPerformerLocation" );
        case ERPGPickLockAccessResult::InvalidInteractionLocation:
            return TEXT( "InvalidInteractionLocation" );
        case ERPGPickLockAccessResult::AlreadyUnlocked:
            return TEXT( "AlreadyUnlocked" );
        case ERPGPickLockAccessResult::NotPickable:
            return TEXT( "NotPickable" );
        case ERPGPickLockAccessResult::TooFar:
            return TEXT( "TooFar" );
        case ERPGPickLockAccessResult::Obstructed:
            return TEXT( "Obstructed" );
    }

    return TEXT( "Unknown" );
}// GetAccessResultName
