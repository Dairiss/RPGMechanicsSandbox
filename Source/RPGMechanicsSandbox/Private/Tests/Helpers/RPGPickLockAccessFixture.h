#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"

#include "Math/Vector.h"
#include "Math/Rotator.h"

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/Helpers/RPGTestCharacter.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"
#include "Components/SceneComponent.h"

struct FRPGLockTestAccess
{
    static void SetRequiredSuccesses( ARPGLock& Lock, int32 Value )
    {
        Lock.RequiredSuccesses = Value;
    }// SetRequiredSuccesses

    static void SetPickable( ARPGLock& Lock, bool bPickable )
    {
        Lock.bCanBePicked = bPickable;
    }// SetPickable

    static USceneComponent* GetInteractionPoint( ARPGLock& Lock )
    {
        return Lock.InteractionPoint.Get();
    }// GetInteractionPoint
};

struct FRPGPickLockAccessFixture
{
    FTestWorldWrapper TestWorld;

    UWorld* World = nullptr;
    ARPGTestCharacter* Performer = nullptr;
    ARPGLock* Lock = nullptr;
    USceneComponent* InteractionPoint = nullptr;

    bool CreateActors( FAutomationTestBase& Test, const int32 RequiredSuccesses )
    {
        if( !Test.TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
        {
            TestWorld.ForwardErrorMessages( &Test );
            return false;
        }

        World = TestWorld.GetTestWorld();
        if( !Test.TestNotNull( TEXT( "World" ), World ) )
            return false;

        if( !Test.TestNotNull( TEXT( "Physics scene" ), World->GetPhysicsScene() ) )
            return false;

        Performer = World->SpawnActor<ARPGTestCharacter>(
            FVector( 0.0, 0.0, 100.0 ), FRotator::ZeroRotator );
        Lock = World->SpawnActor<ARPGLock>(
            FVector( 100.0, 0.0, 100.0 ), FRotator::ZeroRotator );
        if( !Test.TestNotNull( TEXT( "Performer" ), Performer ) ||
            !Test.TestNotNull( TEXT( "Lock" ), Lock ) )
            return false;

        FRPGLockTestAccess::SetRequiredSuccesses( *Lock, RequiredSuccesses );

        return true;
    }// CreateActors

    bool BeginPlay( FAutomationTestBase& Test )
    {
        if( !Test.TestTrue( TEXT( "Begin play" ), TestWorld.BeginPlayInTestWorld() ) )
        {
            TestWorld.ForwardErrorMessages( &Test );
            return false;
        }

        return true;
    }// BeginPlay

    bool Initialize( FAutomationTestBase& Test,
        const int32 RequiredSuccesses = 2 )
    {
        if( !CreateActors( Test, RequiredSuccesses ) || !BeginPlay( Test ) )
            return false;

        const FRPGLockState* State = Lock->GetLockState();
        if( !Test.TestNotNull( TEXT( "Lock state" ), State ) )
            return false;

        InteractionPoint = FRPGLockTestAccess::GetInteractionPoint( *Lock );

        return Test.TestNotNull(TEXT( "Interaction point" ), InteractionPoint ) &&
            Test.TestEqual( TEXT( "Configured threshold" ),
                State->GetRequiredSuccesses(), RequiredSuccesses );
    }// Initialize
};

#endif // WITH_DEV_AUTOMATION_TESTS