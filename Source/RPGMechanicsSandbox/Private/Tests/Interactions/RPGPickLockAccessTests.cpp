#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Math/Vector.h"
#include "Math/Rotator.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

#include "Tests/Helpers/RPGTestCharacter.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"
#include "Interactions/RPGPickLockAction.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessDistanceTest, "RPGMechanicsSandbox.Interactions.PickLock.Access.Distance",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGPickLockAccessDistanceTest::RunTest(
    const FString& Parameters )
{
    FTestWorldWrapper TestWorld;

    if( !TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* World = TestWorld.GetTestWorld();
    if( !TestNotNull( TEXT( "World" ), World ) )
        return false;
    if( !TestNotNull( TEXT( "Physics scene" ), World->GetPhysicsScene() ) )
        return false;

    auto* Performer = World->SpawnActor<ARPGTestCharacter>( 
        FVector( 0.0, 0.0, 100.0 ), FRotator::ZeroRotator );

    auto* Lock = World->SpawnActor<ARPGLock>( FVector( 100.0, 0.0, 100.0 ), 
        FRotator::ZeroRotator );
    if( !TestNotNull( TEXT( "Performer" ), Performer ) || !TestNotNull( TEXT( "Lock" ), Lock ) )
        return false;

    if( !TestTrue( TEXT( "Begin play" ), TestWorld.BeginPlayInTestWorld() ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    using EResult = ERPGPickLockAccessResult;
    const FVector Origin = Performer->GetActorLocation();
    const auto CheckDistance = [this, Performer, Lock, Origin]( const FString& Name, const FVector& Offset,
            const EResult Expected )
    {
        Lock->InteractionPoint->SetWorldLocation( Origin + Offset );
        const EResult Actual = FRPGPickLockAction::CheckAccess( Performer, Lock );
        TestTrue( Name + FString::Printf( TEXT( " - Expected=%s, Actual=%s" ),
                FRPGPickLockAction::GetAccessResultName( Expected ), FRPGPickLockAction::GetAccessResultName( Actual ) ),
            Actual == Expected );
    };

    CheckDistance( TEXT( "Within range" ), FVector( 100.0, 0.0, 0.0 ),
        EResult::Allowed );
    CheckDistance( TEXT( "Exactly maximum range" ), FVector( 150.0, 0.0, 0.0 ),
        EResult::Allowed );
    CheckDistance( TEXT( "Outside maximum range" ), FVector( 151.0, 0.0, 0.0 ),
        EResult::TooFar );
    CheckDistance(TEXT( "Vertical distance" ), FVector( 0.0, 0.0, 151.0 ),
        EResult::TooFar );
    CheckDistance( TEXT( "Diagonal exact boundary" ), FVector( 90.0, 120.0, 0.0 ),
        EResult::Allowed );
    CheckDistance( TEXT( "Diagonal outside range" ),FVector( 90.0, 121.0, 0.0 ),
        EResult::TooFar );

    return true;
}// FRPGPickLockAccessDistanceTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessObstructionTest, "RPGMechanicsSandbox.Interactions.PickLock.Obstruction",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAccessObstructionTest::RunTest( const FString& Parameters )
{
    FTestWorldWrapper TestWorld;

    if( !TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* World = TestWorld.GetTestWorld();
    if( !TestNotNull( TEXT( "World" ), World ) )
        return false;
    if( !TestNotNull( TEXT( "Physics scene" ), World->GetPhysicsScene() ) )
        return false;

    auto* Performer = World->SpawnActor<ARPGTestCharacter>( 
        FVector( 0.0, 0.0, 100.0 ), FRotator::ZeroRotator );

    auto* Lock = World->SpawnActor<ARPGLock>( FVector( 100.0, 0.0, 100.0 ), 
        FRotator::ZeroRotator );
    if( !TestNotNull( TEXT( "Performer" ), Performer ) || !TestNotNull( TEXT( "Lock" ), Lock ) )
        return false;

    if( !TestTrue( TEXT( "Begin play" ), TestWorld.BeginPlayInTestWorld() ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }
    
    const FVector StartPoint = Performer->GetActorLocation();
    const FVector EndPoint = StartPoint + FVector( 140.0, 0.0, 0.0 );
    Lock->InteractionPoint->SetWorldLocation( EndPoint );

    using EResult = ERPGPickLockAccessResult;

    TestTrue( TEXT( "Clear path before wall creation" ), 
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
    
    AActor* Wall = World->SpawnActor<AActor>();
    if( !TestNotNull( TEXT( "Wall actor" ), Wall ) )
        return false;

    UBoxComponent* WallCollision = NewObject<UBoxComponent>( Wall, TEXT( "WallCollision" ) );
    if( !TestNotNull( TEXT( "Wall collision" ), WallCollision ) )
        return false;

    Wall->AddInstanceComponent( WallCollision );
    if( !TestTrue( TEXT( "Set wall root component" ), Wall->SetRootComponent( WallCollision ) ) )
        return false;

    WallCollision->InitBoxExtent( FVector( 5.0, 100.0, 100.0 ) );
    WallCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly );
    WallCollision->SetCollisionResponseToAllChannels(ECR_Ignore );
    WallCollision->SetCollisionResponseToChannel( ECC_Visibility, ECR_Block );

    WallCollision->SetWorldLocation( StartPoint + FVector( 70.0, 0.0, 0.0 ) );
    WallCollision->RegisterComponent();

    if( !TestTrue( TEXT( "Wall collision registered" ), WallCollision->IsRegistered() ) )
        return false;
    
    TestTrue( TEXT( "Wall blocks interaction" ),
    FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Obstructed );
    
    WallCollision->SetCollisionResponseToChannel( ECC_Visibility, ECR_Ignore );
    TestTrue( TEXT( "Ignored wall does not block interaction" ),
    FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
    
    WallCollision->SetCollisionResponseToChannel( ECC_Visibility, ECR_Block );
    WallCollision->SetWorldLocation( StartPoint + FVector( 250.0, 0.0, 0.0 ) );
    TestTrue( TEXT( "Wall behind target does not block interaction" ),
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
    
    return true;
}// FRPGPickLockAccessObstructionTest::RunTest

#endif