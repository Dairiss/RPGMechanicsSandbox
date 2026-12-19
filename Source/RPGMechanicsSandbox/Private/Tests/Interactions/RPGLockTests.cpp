#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Math/Vector.h"
#include "Math/Rotator.h"
#include "Engine/World.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateLifecycleTest, "RPGMechanicsSandbox.Interactions.LockActor.StateLifecycle",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateLifecycleTest::RunTest( const FString& Parameters )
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

    auto* FirstLock = World->SpawnActor<ARPGLock>();
    auto* SecondLock = World->SpawnActor<ARPGLock>(
        FVector( 500.0, 0.0, 0.0 ), FRotator::ZeroRotator );

    if( !TestNotNull( TEXT( "First lock" ), FirstLock ) ||
        !TestNotNull( TEXT( "Second lock" ), SecondLock ) )
        return false;

    if( !TestTrue( TEXT( "Begin play" ), TestWorld.BeginPlayInTestWorld() ) )
    {
        TestWorld.ForwardErrorMessages( this );
        return false;
    }

    const auto VerifyState = [this]( const FString& Name, const ARPGLock& Lock,
        const int32 ExpectedSuccesses, const bool bExpectedUnlocked )
    {
        const auto* State = Lock.GetLockState();

        if( !TestNotNull( Name + TEXT( " - State exists" ), State ) )
            return;

        TestEqual( Name + TEXT( " - Required successes" ), State->GetRequiredSuccesses(), 1 );
        TestEqual( Name + TEXT( " - Current successes" ), State->GetCurrentSuccesses(), ExpectedSuccesses );
        TestEqual( Name + TEXT( " - Unlocked" ), State->IsUnlocked(), bExpectedUnlocked );
    };

    // Test 1 Начальная конфигурация и состояние
    TestEqual( TEXT( "Default DC" ), FirstLock->GetDifficultyClass(), 20 );
    TestTrue( TEXT( "Pickable by default" ), FirstLock->CanBePicked() );

    VerifyState( TEXT( "First lock initially" ), *FirstLock, 0, false );
    VerifyState( TEXT( "Second lock initially" ), *SecondLock, 0, false );

    // Test 2 Открываем первый замок накоплением успехов
    TestTrue( TEXT( "First lock success applied" ), FirstLock->TryAddSuccesses( 1 ) );

    VerifyState( TEXT( "First lock after success" ), *FirstLock, 1, true );
    VerifyState( TEXT( "Second lock unaffected" ), *SecondLock, 0, false );

    // Test 3 Открываем второй замок без накопления успехов
    TestTrue( TEXT( "Second lock directly unlocked" ), SecondLock->Unlock() );
    VerifyState( TEXT( "Second lock after direct unlock" ), *SecondLock, 0, true );

    // Test 4 Проверяем повторные операции
    TestFalse( TEXT( "Further progress rejected" ), FirstLock->TryAddSuccesses( 1 ) );
    TestFalse( TEXT( "Repeated unlock rejected" ), SecondLock->Unlock() );
    TestFalse( TEXT( "Progress after direct unlock rejected" ), SecondLock->TryAddSuccesses( 1 ) );

    VerifyState( TEXT( "First lock final" ), *FirstLock, 1, true );
    VerifyState( TEXT( "Second lock final" ), *SecondLock, 0, true );

    return true;
}// FRPGLockStateLifecycleTest::RunTest

#endif // WITH_DEV_AUTOMATION_TESTS