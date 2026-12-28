#if WITH_DEV_AUTOMATION_TESTS

#include "Math/Vector.h"
#include "Math/Rotator.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

#include "Tests/Helpers/RPGTestCharacter.h"
#include "Data/Equipment/RPGThievesToolkitTypes.h"

namespace
{
    struct FRPGThievesToolkitFixture
    {
        FTestWorldWrapper TestWorld;
        ARPGTestCharacter* First = nullptr;
        ARPGTestCharacter* Second = nullptr;

        bool Initialize( FAutomationTestBase& Test )
        {
            if( !Test.TestTrue( TEXT( "Create test world" ), TestWorld.CreateTestWorld( EWorldType::Game ) ) )
            {
                TestWorld.ForwardErrorMessages( &Test );
                return false;
            }

            UWorld* World = TestWorld.GetTestWorld();
            if( !Test.TestNotNull( TEXT( "World" ), World ) )
                return false;

            First = World->SpawnActor<ARPGTestCharacter>(
                FVector( 0.0, 0.0, 100.0 ), FRotator::ZeroRotator );
            Second = World->SpawnActor<ARPGTestCharacter>(
                FVector( 500.0, 0.0, 100.0 ), FRotator::ZeroRotator );

            if( !Test.TestNotNull( TEXT( "First character" ), First ) ||
                !Test.TestNotNull( TEXT( "Second character" ), Second ) )
                return false;

            if( !Test.TestTrue( TEXT( "Begin play" ), TestWorld.BeginPlayInTestWorld() ) )
            {
                TestWorld.ForwardErrorMessages( &Test );
                return false;
            }

            return Test.TestTrue( TEXT( "First has authority" ), First->HasAuthority() ) &&
                Test.TestTrue( TEXT( "Second has authority" ), Second->HasAuthority() );
        }// Initialize
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGThievesToolkitTransitionsTest, "RPGMechanicsSandbox.Interactions.PickLock.Toolkit.Transitions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGThievesToolkitTransitionsTest::RunTest( const FString& Parameters )
{
    using EState = ERPGThievesToolkitState;
    FRPGThievesToolkitFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter& Character = *Fixture.First;
    return TestTrue( TEXT( "Starts ready" ), Character.GetThievesToolkitState() == EState::Ready ) &&
        TestFalse( TEXT( "No replacement while ready" ), Character.TryReplaceThievesToolkit() ) &&
        TestTrue( TEXT( "Break ready" ), Character.TryBreakThievesToolkit() ) &&
        TestFalse( TEXT( "No second break" ), Character.TryBreakThievesToolkit() ) &&
        TestTrue( TEXT( "Still broken" ), Character.GetThievesToolkitState() == EState::Broken ) &&
        TestTrue( TEXT( "Replace broken" ), Character.TryReplaceThievesToolkit() ) &&
        TestTrue( TEXT( "Replacement ready" ), Character.GetThievesToolkitState() == EState::Ready ) &&
        TestTrue( TEXT( "Remove ready" ), Character.TryRemoveThievesToolkit() ) &&
        TestFalse( TEXT( "No second removal" ), Character.TryRemoveThievesToolkit() ) &&
        TestFalse( TEXT( "Cannot break missing" ), Character.TryBreakThievesToolkit() ) &&
        TestTrue( TEXT( "Still missing" ), Character.GetThievesToolkitState() == EState::Missing ) &&
        TestTrue( TEXT( "Supply missing" ), Character.TryReplaceThievesToolkit() ) &&
        TestTrue( TEXT( "New toolkit ready" ), Character.GetThievesToolkitState() == EState::Ready ) &&
        TestTrue( TEXT( "Break new toolkit" ), Character.TryBreakThievesToolkit() ) &&
        TestTrue( TEXT( "Remove broken" ), Character.TryRemoveThievesToolkit() ) &&
        TestTrue( TEXT( "Missing after removal" ), Character.GetThievesToolkitState() == EState::Missing );
}// FRPGThievesToolkitTransitionsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGThievesToolkitIndependenceTest, "RPGMechanicsSandbox.Interactions.PickLock.Toolkit.Independence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGThievesToolkitIndependenceTest::RunTest( const FString& Parameters )
{
    using EState = ERPGThievesToolkitState;
    FRPGThievesToolkitFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGTestCharacter& A = *Fixture.First;
    ARPGTestCharacter& B = *Fixture.Second;
    return TestTrue( TEXT( "Break A" ), A.TryBreakThievesToolkit() ) &&
        TestTrue( TEXT( "B stays ready" ), B.GetThievesToolkitState() == EState::Ready ) &&
        TestTrue( TEXT( "Remove B" ), B.TryRemoveThievesToolkit() ) &&
        TestTrue( TEXT( "A stays broken" ), A.GetThievesToolkitState() == EState::Broken ) &&
        TestTrue( TEXT( "Replace A" ), A.TryReplaceThievesToolkit() ) &&
        TestTrue( TEXT( "A ready" ), A.GetThievesToolkitState() == EState::Ready ) &&
        TestTrue( TEXT( "B stays missing" ), B.GetThievesToolkitState() == EState::Missing );
}// FRPGThievesToolkitIndependenceTest::RunTest

#endif // WITH_DEV_AUTOMATION_TESTS
