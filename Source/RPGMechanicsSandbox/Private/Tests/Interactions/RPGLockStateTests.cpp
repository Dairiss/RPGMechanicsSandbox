#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Interactions/RPGLockState.h"


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateCreationTest, "RPGMechanicsSandbox.Interactions.LockState.Creation",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateCreationTest::RunTest( const FString& Parameters )
{
    constexpr int32 ValidThresholds[] = { 1, 2, 5, MAX_int32 };
    for( const int32 Threshold : ValidThresholds )
    {
        const auto State = FRPGLockState::TryCreate( Threshold );
        const FString Name = FString::Printf( TEXT( "Threshold %d" ), Threshold );
        if( !TestTrue( Name + TEXT( " - State exists" ),State.IsSet() ) )
            continue;

        TestEqual( Name + TEXT( " - Required successes" ), State->GetRequiredSuccesses(),
            Threshold );
        TestEqual( Name + TEXT( " - Initial progress" ), State->GetCurrentSuccesses(),
            0 );
        TestFalse( Name + TEXT( " - Initially unlocked" ), State->IsUnlocked() );
    }

    TestFalse( TEXT( "Zero threshold rejected" ), FRPGLockState::TryCreate( 0 ).IsSet() );
    TestFalse( TEXT( "Negative threshold rejected" ), 
        FRPGLockState::TryCreate( -1 ).IsSet() );
    TestFalse( TEXT( "Minimum int32 threshold rejected" ),FRPGLockState::TryCreate( MIN_int32 ).IsSet() );

    return true;
}// FRPGLockStateCreationTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateProgressTest, "RPGMechanicsSandbox.Interactions.LockState.Progress",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateProgressTest::RunTest( const FString& Parameters )
{
    auto State = FRPGLockState::TryCreate( 2 );
    if( !TestTrue( TEXT( "State exists" ), State.IsSet() ) )
        return false;

    TestTrue( TEXT( "First success applied" ), State->TryAddSuccesses( 1 ) );
    TestEqual( TEXT( "Progress after first success" ), State->GetCurrentSuccesses(), 1 );
    TestFalse( TEXT( "Still locked after first success" ), State->IsUnlocked() );
    TestTrue(TEXT( "Second success applied" ), State->TryAddSuccesses( 1 ) );
    TestEqual( TEXT( "Progress after second success" ), State->GetCurrentSuccesses(),2 );
    TestTrue( TEXT( "Unlocked after second success" ),State->IsUnlocked() );
    TestEqual(TEXT( "Required successes unchanged" ), State->GetRequiredSuccesses(),2 );

    return true;
}// FRPGLockStateProgressTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateInvalidProgressTest, "RPGMechanicsSandbox.Interactions.LockState.InvalidProgress",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateInvalidProgressTest::RunTest( const FString& Parameters )
{
    auto State = FRPGLockState::TryCreate( 2 );
    if( !TestTrue( TEXT( "State exists" ),State.IsSet() ) )
        return false;
    if( !TestTrue( TEXT( "Initial success applied" ), State->TryAddSuccesses( 1 ) ) )
        return false;

    constexpr int32 InvalidValues[] = { 0, -1, MIN_int32 };
    for( const int32 Value : InvalidValues )
    {
        const FString Name = FString::Printf( TEXT( "Invalid addition %d" ), Value );

        TestFalse( Name + TEXT( " - Rejected" ), State->TryAddSuccesses( Value ) );
        TestEqual( Name + TEXT( " - Progress unchanged" ), State->GetCurrentSuccesses(), 1 );
        TestFalse( Name + TEXT( " - Still locked" ), State->IsUnlocked() );
    }

    return true;
}// FRPGLockStateProgressTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateSaturationTest, "RPGMechanicsSandbox.Interactions.LockState.Saturation",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateSaturationTest::RunTest( const FString& Parameters )
{
    struct FTestCase
    {
        int32 RequiredSuccesses;
        int32 InitialProgress;
        int32 AddedSuccesses;
    };

    constexpr FTestCase TestCases[] =
    {
        { 1, 0, 1 },
        { 1, 0, 2 },
        { 2, 0, 2 },
        { 2, 1, 2 },
        { 5, 0, MAX_int32 },
        { MAX_int32, MAX_int32 - 1, 2 },
        { MAX_int32, MAX_int32 - 1, MAX_int32 }
    };

    for( const FTestCase& TestCase : TestCases )
    {
        const FString Name = FString::Printf( TEXT( "Required: %d, Initial: %d, Add: %d" ),
            TestCase.RequiredSuccesses, TestCase.InitialProgress, TestCase.AddedSuccesses );

        auto State = FRPGLockState::TryCreate( TestCase.RequiredSuccesses );
        if( !TestTrue( Name + TEXT( " - State exists" ), State.IsSet() ) )
            continue;

        if( TestCase.InitialProgress > 0 )
        {
            if( !TestTrue( Name + TEXT( " - Initial progress applied" ), 
                State->TryAddSuccesses( TestCase.InitialProgress ) ) )
                continue;
        }

        TestTrue( Name + TEXT( " - Final progress applied" ),
            State->TryAddSuccesses( TestCase.AddedSuccesses ) );
        TestEqual(Name + TEXT( " - Progress limited by threshold" ),
            State->GetCurrentSuccesses(), TestCase.RequiredSuccesses );
        TestTrue( Name + TEXT( " - Unlocked" ), State->IsUnlocked() );
        TestFalse( Name + TEXT( " - Further progress rejected" ), State->TryAddSuccesses( 1 ) );
        TestEqual( Name + TEXT( " - Unlocked progress unchanged" ),
            State->GetCurrentSuccesses(), TestCase.RequiredSuccesses );
        TestTrue( Name + TEXT( " - Remains unlocked" ), State->IsUnlocked() );
    }

    return true;
}// FRPGLockStateSaturationTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGLockStateUnlockTest, "RPGMechanicsSandbox.Interactions.LockState.Unlock",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter )

bool FRPGLockStateUnlockTest::RunTest( const FString& Parameters )
{
    constexpr int32 RequiredSuccesses = 3;
    constexpr int32 InitialProgressValues[] = { 0, 1, 2 };

    for( const int32 InitialProgress : InitialProgressValues )
    {
        const FString Name = FString::Printf( TEXT( "Initial progress %d" ), InitialProgress );
        auto State = FRPGLockState::TryCreate( RequiredSuccesses );
        if( !TestTrue( Name + TEXT( " - State exists" ), State.IsSet() ) )
            continue;

        if( InitialProgress > 0 )
        {
            if( !TestTrue( Name + TEXT( " - Initial progress applied" ),
                State->TryAddSuccesses( InitialProgress ) ) )
                continue;
        }

        TestTrue( Name + TEXT( " - Unlock succeeded" ), State->Unlock() );
        TestTrue( Name + TEXT( " - Unlocked" ), State->IsUnlocked() );
        TestEqual( Name + TEXT( " - Progress unchanged" ), State->GetCurrentSuccesses(),
            InitialProgress );
        TestEqual( Name + TEXT( " - Threshold unchanged" ), State->GetRequiredSuccesses(),
            RequiredSuccesses );
        TestFalse( Name + TEXT( " - Repeated unlock rejected" ), State->Unlock() );
        TestFalse( Name + TEXT( " - Further progress rejected" ), State->TryAddSuccesses( 1 ) );
        TestEqual( Name + TEXT( " - Final progress unchanged" ), State->GetCurrentSuccesses(),
            InitialProgress );
        TestTrue( Name + TEXT( " - Remains unlocked" ), State->IsUnlocked() );
    }

    return true;
}// FRPGLockStateUnlockTest::RunTest

#endif // WITH_DEV_AUTOMATION_TESTS