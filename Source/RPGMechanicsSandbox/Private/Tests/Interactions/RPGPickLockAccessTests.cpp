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

struct FRPGLockTestAccess
{
    static void SetRequiredSuccesses( ARPGLock& Lock, int32 Value )
    {
        Lock.RequiredSuccesses = Value;
    }

    static void SetPickable( ARPGLock& Lock, bool bPickable )
    {
        Lock.bCanBePicked = bPickable;
    }

    static USceneComponent* GetInteractionPoint( ARPGLock& Lock )
    {
        return Lock.InteractionPoint.Get();
    }
};

namespace
{    
    struct FRPGPickLockAccessFixture
    {
        FTestWorldWrapper TestWorld;

        UWorld* World = nullptr;
        ARPGTestCharacter* Performer = nullptr;
        ARPGLock* Lock = nullptr;
        USceneComponent* InteractionPoint = nullptr;

        bool CreateActors( FAutomationTestBase& Test, const int32 RequiredSuccesses )
        {
            if( !Test.TestTrue( TEXT( "Create test world" ),
                TestWorld.CreateTestWorld( EWorldType::Game ) ) )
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
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessDistanceTest, "RPGMechanicsSandbox.Interactions.PickLock.Access.Distance",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )


bool FRPGPickLockAccessDistanceTest::RunTest(
    const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;

    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter* Performer = Fixture.Performer;
    ARPGLock* Lock = Fixture.Lock;
    
    using EResult = ERPGPickLockAccessResult;
    const FVector Origin = Performer->GetActorLocation();
    const auto CheckDistance = [this, Performer, Lock, Origin, Point = Fixture.InteractionPoint]
    ( const FString& Name, const FVector& Offset, const EResult Expected )
    {
        Point->SetWorldLocation( Origin + Offset );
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
    CheckDistance( TEXT( "Vertical diagonal exact boundary" ), FVector( 90.0, 0.0, 120.0 ),
       EResult::Allowed );
    CheckDistance( TEXT( "Vertical diagonal outside range" ), FVector( 90.0, 0.0, 121.0 ),
        EResult::TooFar );

    return true;
}// FRPGPickLockAccessDistanceTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessObstructionTest, "RPGMechanicsSandbox.Interactions.PickLock.Access.Obstruction",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAccessObstructionTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    UWorld* World = Fixture.World;
    ARPGTestCharacter* Performer = Fixture.Performer;
    ARPGLock* Lock = Fixture.Lock;

    const FVector StartPoint = Performer->GetActorLocation();
    const FVector EndPoint = StartPoint + FVector( 140.0, 0.0, 0.0 );
    Fixture.InteractionPoint->SetWorldLocation( EndPoint );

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessInvalidParticipantsTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Access.InvalidParticipants",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )


bool FRPGPickLockAccessInvalidParticipantsTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter* Performer = Fixture.Performer;
    ARPGLock* Lock = Fixture.Lock;

    using EResult = ERPGPickLockAccessResult;

    TestTrue( TEXT( "Valid participants" ),
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
    TestTrue( TEXT( "Missing performer" ),
        FRPGPickLockAction::CheckAccess( nullptr, Lock ) == EResult::InvalidPerformer );
    TestTrue( TEXT( "Missing target" ),
        FRPGPickLockAction::CheckAccess( Performer, nullptr ) == EResult::InvalidTarget );
    TestTrue( TEXT( "Both participants missing - performer checked first" ),
        FRPGPickLockAction::CheckAccess( nullptr, nullptr ) == EResult::InvalidPerformer );

    // Проверка объектов из разных игровых миров.
    FTestWorldWrapper OtherTestWorld;
    if( !TestTrue( TEXT( "Create second test world" ), OtherTestWorld.CreateTestWorld( EWorldType::Game ) ) )
    {
        OtherTestWorld.ForwardErrorMessages( this );
        return false;
    }

    UWorld* OtherWorld = OtherTestWorld.GetTestWorld();
    if( !TestNotNull( TEXT( "Second world" ), OtherWorld ) )
        return false;

    if( !TestTrue( TEXT( "Worlds are different" ), Fixture.World != OtherWorld ) )
        return false;

    ARPGLock* OtherLock = OtherWorld->SpawnActor<ARPGLock>(
        FVector( 100.0, 0.0, 100.0 ), FRotator::ZeroRotator );
    if( !TestNotNull( TEXT( "Lock in second world" ), OtherLock ) )
        return false;

    if( !TestTrue( TEXT( "Begin play in second world" ),
        OtherTestWorld.BeginPlayInTestWorld() ) )
    {
        OtherTestWorld.ForwardErrorMessages( this );
        return false;
    }

    if( !TestNotNull( TEXT( "Second lock state" ), OtherLock->GetLockState() ) )
        return false;

    TestTrue( TEXT( "Participants from different worlds" ),
        FRPGPickLockAction::CheckAccess( Performer, OtherLock ) == EResult::InvalidWorld );

    return true;
}// FRPGPickLockAccessInvalidParticipantsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessLockStateTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Access.LockState",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )


bool FRPGPickLockAccessLockStateTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter* Performer = Fixture.Performer;
    ARPGLock* Lock = Fixture.Lock;

    using EResult = ERPGPickLockAccessResult;

    const FVector Origin = Performer->GetActorLocation();
    const FVector NearLocation = Origin + FVector( 100.0, 0.0, 0.0 );
    const FVector FarLocation = Origin + FVector( 300.0, 0.0, 0.0 );

    const auto CheckAccess = [this, Performer]( const FString& Name,
        const ARPGLock* Target, const EResult Expected )
    {
        const EResult Actual = FRPGPickLockAction::CheckAccess( Performer, Target );

        TestTrue( Name + FString::Printf( TEXT( " - Expected=%s, Actual=%s" ),
            FRPGPickLockAction::GetAccessResultName( Expected ),
            FRPGPickLockAction::GetAccessResultName( Actual ) ), Actual == Expected );
    };

    // Test 1 Исходное состояние
    CheckAccess( TEXT( "Closed pickable lock" ), Lock, EResult::Allowed );

    // Test 2 Запрет взлома
    FRPGLockTestAccess::SetPickable( *Lock, false );
    CheckAccess( TEXT( "Picking disabled" ), Lock, EResult::NotPickable );
    TestFalse( TEXT( "Disabled lock rejects progress" ), Lock->TryAddSuccesses( 1 ) );

    // Test 3 Конфигурация замка проверяется раньше расстояния
    Fixture.InteractionPoint->SetWorldLocation( FarLocation );
    CheckAccess( TEXT( "NotPickable takes priority over TooFar" ), Lock, EResult::NotPickable );

    FRPGLockTestAccess::SetPickable( *Lock, true );
    Fixture.InteractionPoint->SetWorldLocation( NearLocation );
    CheckAccess( TEXT( "Picking enabled again" ), Lock, EResult::Allowed );

    // Test 4 Частичный прогресс не запрещает новую попытку
    if( !TestTrue( TEXT( "Apply first success" ), Lock->TryAddSuccesses( 1 ) ) )
        return false;

    CheckAccess( TEXT( "Partially picked lock" ), Lock, EResult::Allowed );

    // Test 5 Открытие накоплением успехов
    if( !TestTrue( TEXT( "Apply second success" ), Lock->TryAddSuccesses( 1 ) ) )
        return false;

    CheckAccess( TEXT( "Unlocked by successes" ), Lock, EResult::AlreadyUnlocked );

    // Test 6 Открытие имеет приоритет над другими игровыми отказами
    FRPGLockTestAccess::SetPickable( *Lock, false );
    Fixture.InteractionPoint->SetWorldLocation( FarLocation );
    CheckAccess( TEXT( "AlreadyUnlocked takes priority over NotPickable and TooFar" ), Lock, 
        EResult::AlreadyUnlocked );

    // Test 7 Открытие напрямую
    ARPGLock* SecondLock = Fixture.World->SpawnActor<ARPGLock>( NearLocation, FRotator::ZeroRotator );

    if( !TestNotNull( TEXT( "Second lock" ), SecondLock ) )
        return false;

    if( !TestTrue( TEXT( "Direct unlock" ), SecondLock->Unlock() ) )
        return false;

    CheckAccess( TEXT( "Directly unlocked lock" ), SecondLock, EResult::AlreadyUnlocked );

    // Test 8 Проверяем отсутствие зарегистрированной точки взаимодействия
    ARPGLock* ThirdLock = Fixture.World->SpawnActor<ARPGLock>( NearLocation, FRotator::ZeroRotator );
    if( !TestNotNull( TEXT( "Third lock" ), ThirdLock ) )
        return false;
    USceneComponent* ThirdPoint = FRPGLockTestAccess::GetInteractionPoint( *ThirdLock );
    if( !TestNotNull( TEXT( "Third lock interaction point" ), ThirdPoint) )
        return false;

    CheckAccess( TEXT( "Valid interaction point" ), ThirdLock, EResult::Allowed );

    ThirdPoint->UnregisterComponent();
    CheckAccess( TEXT( "Unregistered interaction point" ), ThirdLock, EResult::InvalidInteractionPoint );

    return true;
}// FRPGPickLockAccessLockStateTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessNoSideEffectsTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Access.NoSideEffects",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )


bool FRPGPickLockAccessNoSideEffectsTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter* Performer = Fixture.Performer;
    ARPGLock* Lock = Fixture.Lock;

    using EResult = ERPGPickLockAccessResult;

    if( !TestTrue( TEXT( "Apply initial success" ), Lock->TryAddSuccesses( 1 ) ) )
        return false;

    const FRPGLockState* InitialState = Lock->GetLockState();

    if( !TestNotNull( TEXT( "Initial state" ), InitialState ) )
        return false;

    const int32 InitialRequired = InitialState->GetRequiredSuccesses();
    const int32 InitialCurrent = InitialState->GetCurrentSuccesses();
    const bool bInitiallyUnlocked = InitialState->IsUnlocked();

    TestEqual( TEXT( "Initial required successes" ), InitialRequired, 2 );
    TestEqual( TEXT( "Initial current successes" ), InitialCurrent, 1 );
    TestFalse( TEXT( "Initially locked" ), bInitiallyUnlocked );

    const auto VerifyState = [this, Lock, InitialRequired, InitialCurrent,
        bInitiallyUnlocked]( const FString& Name )
    {
        const FRPGLockState* State = Lock->GetLockState();
        if( !TestNotNull( Name + TEXT( " - State exists" ), State ) )
            return;

        TestEqual( Name + TEXT( " - Required successes unchanged" ),
            State->GetRequiredSuccesses(), InitialRequired );
        TestEqual( Name + TEXT( " - Current successes unchanged" ),
            State->GetCurrentSuccesses(), InitialCurrent );
        TestEqual( Name + TEXT( " - Unlocked state unchanged" ),
            State->IsUnlocked(), bInitiallyUnlocked );
    };

    // Test 1 Повторная успешная проверка доступности
    for( int32 Index = 0; Index < 5; ++Index )
    {
        const FString Name = FString::Printf( TEXT( "Allowed attempt %d" ), Index + 1 );
        TestTrue( Name, FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
        VerifyState( Name );
    }

    // Test 2 Отказ по дистанции
    const FVector Origin = Performer->GetActorLocation();
    Fixture.InteractionPoint->SetWorldLocation( Origin + FVector( 300.0, 0.0, 0.0 ) );

    TestTrue( TEXT( "Too far" ),
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::TooFar );
    VerifyState( TEXT( "After TooFar" ) );

    // Test 3 Отказ из-за запрета взлома
    Fixture.InteractionPoint->SetWorldLocation( Origin + FVector( 100.0, 0.0, 0.0 ) );
    FRPGLockTestAccess::SetPickable( *Lock, false );

    TestTrue( TEXT( "Picking disabled" ),
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::NotPickable );
    VerifyState( TEXT( "After NotPickable" ) );

    // Test 4 Некорректный исполнитель
    FRPGLockTestAccess::SetPickable( *Lock, true );
    TestTrue( TEXT( "Invalid performer" ),
        FRPGPickLockAction::CheckAccess( nullptr, Lock ) == EResult::InvalidPerformer );
    VerifyState( TEXT( "After InvalidPerformer" ) );

    // Test 5 После отказов доступность по-прежнему может быть успешной
    TestTrue( TEXT( "Allowed after previous failures" ),
        FRPGPickLockAction::CheckAccess( Performer, Lock ) == EResult::Allowed );
    VerifyState( TEXT( "Final state" ) );

    return true;
}// FRPGPickLockAccessNoSideEffectsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAccessInvalidThresholdTest, "RPGMechanicsSandbox.Interactions.PickLock.Access.InvalidThreshold",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAccessInvalidThresholdTest::RunTest(
    const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;
    if( !Fixture.CreateActors( *this, 0 ) )
        return false;

    ARPGLock* Lock = Fixture.Lock;
    TestNull( TEXT( "No state before BeginPlay" ), Lock->GetLockState() );

    const FString ExpectedError = FString::Printf( TEXT( "%s: Invalid required successes 0" ), 
        *Lock->GetName() );
    AddExpectedErrorPlain( ExpectedError, EAutomationExpectedErrorFlags::Contains, 1 );

    if( !Fixture.BeginPlay( *this ) )
        return false;

    TestNull( TEXT( "Invalid threshold leaves no state" ), Lock->GetLockState() );
    TestTrue( TEXT( "Missing lock state" ),
        FRPGPickLockAction::CheckAccess( Fixture.Performer, Lock ) == ERPGPickLockAccessResult::InvalidLockState );
    TestFalse( TEXT( "Cannot apply progress without state" ), Lock->TryAddSuccesses( 1 ) );
    TestFalse( TEXT( "Cannot obtain snapshot without state" ), 
        Lock->TryAddSuccessesAndGetState( 1 ).IsSet() );
    TestFalse( TEXT( "Cannot unlock without state" ),Lock->Unlock() );
    TestNull( TEXT( "Rejected operations do not create state" ), Lock->GetLockState() );

    return true;
}// FRPGPickLockAccessInvalidThresholdTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateSnapshotTest, "RPGMechanicsSandbox.Interactions.LockActor.StateSnapshot",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateSnapshotTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAccessFixture Fixture;

    if( !Fixture.Initialize( *this, 2 ) )
        return false;

    ARPGLock* Lock = Fixture.Lock;

    // Test 1 Некорректный прирост
    TestFalse( TEXT( "Zero successes rejected" ), Lock->TryAddSuccessesAndGetState( 0 ).IsSet() );
    TestFalse( TEXT( "Negative successes rejected" ), Lock->TryAddSuccessesAndGetState( -1 ).IsSet() );

    // Test 2 Запрет взлома
    FRPGLockTestAccess::SetPickable( *Lock, false );
    TestFalse( TEXT( "Non-pickable lock rejects progress" ), 
        Lock->TryAddSuccessesAndGetState( 1 ).IsSet() );
    FRPGLockTestAccess::SetPickable( *Lock, true );

    // Test 3 Первый успешный результат
    const auto FirstSnapshot = Lock->TryAddSuccessesAndGetState( 1 );
    if( !TestTrue( TEXT( "First snapshot exists" ), FirstSnapshot.IsSet() ) )
        return false;

    TestEqual( TEXT( "First snapshot required successes" ),
        FirstSnapshot->GetRequiredSuccesses(), 2 );
    TestEqual( TEXT( "First snapshot current successes" ),
        FirstSnapshot->GetCurrentSuccesses(), 1 );
    TestFalse( TEXT( "First snapshot locked" ), FirstSnapshot->IsUnlocked() );

    // Test 4 Прирост ограничивается оставшимся прогрессом
    const auto SecondSnapshot = Lock->TryAddSuccessesAndGetState( 2 );
    if( !TestTrue( TEXT( "Second snapshot exists" ),SecondSnapshot.IsSet() ) )
        return false;

    TestEqual( TEXT( "Second snapshot current successes" ), 
        SecondSnapshot->GetCurrentSuccesses(), 2 );
    TestTrue( TEXT( "Second snapshot unlocked" ), SecondSnapshot->IsUnlocked() );

    // Test 5 Первый снимок сохранил первоначальные значения
    TestEqual( TEXT( "First snapshot remains unchanged" ), 
        FirstSnapshot->GetCurrentSuccesses(), 1 );
    TestFalse( TEXT( "First snapshot remains locked" ), FirstSnapshot->IsUnlocked() );

    // Test 6 Повторное начисление после открытия
    TestFalse( TEXT( "Unlocked lock rejects progress" ), Lock->TryAddSuccessesAndGetState( 1 ).IsSet() );

    // Test 7 Актуальное состояние Actor
    const FRPGLockState* CurrentState = Lock->GetLockState();
    if( !TestNotNull( TEXT( "Current lock state" ), CurrentState ) )
        return false;

    TestEqual( TEXT( "Final current successes" ), CurrentState->GetCurrentSuccesses(), 2 );
    TestTrue( TEXT( "Final lock state unlocked" ), CurrentState->IsUnlocked() );

    return true;
}// FRPGLockStateSnapshotTest::RunTest

#endif