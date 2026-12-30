#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "Templates/SubclassOf.h"
#include "Templates/UnrealTemplate.h"

#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "GAS/Abilities/RPGPickLockAbility.h"

#include "Interactions/RPGLock.h"
#include "Characters/RPGCharacterBase.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Data/RPGCharacterStatsData.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "Data/Equipment/RPGThievesToolkitTypes.h"

#include "Random/IRPGRandomSource.h"

#include "Tests/Helpers/FixedCheckRandomSource.h"
#include "Tests/Helpers/RPGPickLockAccessFixture.h"

struct FRPGPickLockAbilityTestAccess
{
    static void Configure( ARPGCharacterBase& Character, URPGSkillDefinition* Skill )
    {
        Character.PickLockSkillDefinition = Skill;
    }// Configure

    static void RepeatGrant( ARPGCharacterBase& Character )
    {
        Character.GrantPickLockAbility();
    }// RepeatGrant

    static bool Attempt( URPGPickLockAbility& Instance, ARPGCharacterBase& Performer, ARPGLock& Target, 
        IRPGRandomSource& Source, bool bReject, int32& OutChecks )
    {
        TGuardValue<IRPGRandomSource*> RNG( Instance.TestRandomSource, &Source );
        TGuardValue<bool> Reject( Instance.bRejectCommitForTest, bReject );
        TGuardValue<int32> Checks( Instance.TestCommitChecks, 0 );
        const bool bAccepted = URPGPickLockAbility::TryActivateForLock( Performer, Target );
        OutChecks = Instance.TestCommitChecks;
        return bAccepted;
    }// Attempt

    // Проверка раннего отказа. Не вызываем ActivateAbility вручную
    static bool ProbeMissingASC( URPGPickLockAbility& Instance, FGameplayAbilitySpecHandle Handle, 
        ARPGCharacterBase& Performer )
    {
        FGameplayAbilityActorInfo Info;
        Info.OwnerActor = &Performer;
        Info.AvatarActor = &Performer;
        Info.AbilitySystemComponent.Reset();
        return Instance.RunAttempt( Handle, Info, FGameplayAbilityActivationInfo(), nullptr );
    }// ProbeMissingASC
};

namespace
{
    enum class ECommitProbe : uint8
    {
        Normal, 
        Reject, 
        Cancel, 
        Unlock, 
        ChangeOwner, 
        Reenter,
        RemoveToolkit
    };

    struct FPickLockExpected
    {
        int32 Checks;
        int32 Commits;
        int32 Rolls;
        bool bCancelled;
        int32 Progress;
    };

    struct FRPGPickLockAbilityFixture
    {
        FRPGPickLockAccessFixture Scene;
        UAbilitySystemComponent* ASC = nullptr;
        URPGPickLockAbility* Instance = nullptr;
        FGameplayAbilitySpecHandle Handle;
        FDelegateHandle CommitListener;
        FDelegateHandle EndListener;
        ECommitProbe Probe = ECommitProbe::Normal;
        int32 Commits = 0;
        int32 Ends = 0;
        bool bLastCancelled = false;
        bool bNestedAccepted = true;

        FRPGPickLockAbilityFixture() = default;
        FRPGPickLockAbilityFixture( const FRPGPickLockAbilityFixture& ) = delete;
        FRPGPickLockAbilityFixture& operator=( const FRPGPickLockAbilityFixture& ) = delete;

        ~FRPGPickLockAbilityFixture()
        {
            if( IsValid( ASC ) )
            {
                if( CommitListener.IsValid() )
                    ASC->AbilityCommittedCallbacks.Remove( CommitListener );
                if( EndListener.IsValid() )
                    ASC->OnAbilityEnded.Remove( EndListener );
            }
        }

        void OnCommit( UGameplayAbility* Ability )
        {
            if( Ability != Instance )
                return;
            ++Commits;
            const ECommitProbe Requested = Probe;
            Probe = ECommitProbe::Normal;
            switch( Requested )
            {
                case ECommitProbe::Cancel:
                    ASC->CancelAbilityHandle( Handle );
                    break;
                case ECommitProbe::Unlock:
                    Scene.Lock->Unlock();
                    break;
                case ECommitProbe::ChangeOwner:
                    // Контролируемая порча ActorInfo только в тестовом мире. Attempt восстановит поле
                    ASC->AbilityActorInfo->OwnerActor = Scene.Lock;
                    break;
                case ECommitProbe::Reenter:
                    bNestedAccepted = URPGPickLockAbility::TryActivateForLock( *Scene.Performer, *Scene.Lock );
                    break;
                case ECommitProbe::RemoveToolkit:
                    Scene.Performer->TryRemoveThievesToolkit();
                    break;
                default:
                    break;
            }
        }// OnCommit

        bool Initialize( FAutomationTestBase& Test )
        {
            if( !Scene.CreateActors( Test, 2 ) )
                return false;

            auto* Skill = NewObject<URPGSkillDefinition>( Scene.Performer );
            if( !Test.TestNotNull( TEXT( "Skill" ), Skill ) )
                return false;

            Skill->ProficiencyTag = RPGTags::Proficiency_Skill_Thievery;
            Skill->CheckTag = RPGTags::Check_Skill_Thievery;
            Skill->DefaultAttribute = ERPGAttribute::Dexterity;
            FRPGPickLockAbilityTestAccess::Configure( *Scene.Performer, Skill );
            if( !Scene.BeginPlay( Test ) )
                return false;

            ASC = Scene.Performer->GetAbilitySystemComponent();
            if( !Test.TestNotNull( TEXT( "ASC" ), ASC ) ||
                !Test.TestTrue( TEXT( "Owner" ), ASC->GetOwnerActor() == Scene.Performer ) ||
                !Test.TestTrue( TEXT( "Avatar" ), ASC->GetAvatarActor() == Scene.Performer ) ||
                !Test.TestNotNull( TEXT( "Lock state" ), Scene.Lock->GetLockState() ) )
                return false;

            const auto* Spec = ASC->FindAbilitySpecFromClass( URPGPickLockAbility::StaticClass() );
            if( !Test.TestNotNull( TEXT( "Granted by BeginPlay" ), Spec ) ||
                !Test.TestTrue( TEXT( "Skill source" ), Spec->SourceObject.Get() == Skill ) )
                return false;
                
            Handle = Spec->Handle;
            Instance = Cast<URPGPickLockAbility>( Spec->GetPrimaryInstance() );
            if( !Test.TestTrue( TEXT( "Valid handle" ), Handle.IsValid() ) ||
                !Test.TestNotNull( TEXT( "Per actor instance" ), Instance ) ||
                !Test.TestTrue( TEXT( "Spec has CDO" ), Spec->Ability &&
                    Spec->Ability->HasAnyFlags( RF_ClassDefaultObject ) ) ||
                !Test.TestTrue( TEXT( "Separate instance" ), Spec->Ability.Get() != Instance ) ||
                !Test.TestEqual( TEXT( "Ability level" ), Spec->Level, 1 ) ||
                !Test.TestEqual( TEXT( "Input ID" ), Spec->InputID, int32( INDEX_NONE ) ) ||
                !Test.TestFalse( TEXT( "Inactive at grant" ), Spec->IsActive() ) ||
                !Test.TestTrue( TEXT( "ActorInfo available" ), ASC->AbilityActorInfo.IsValid() ) ||
                !Test.TestEqual( TEXT( "Fixture DC" ), Scene.Lock->GetDifficultyClass(), 20 ) ||
                !Test.TestEqual( TEXT( "Threshold" ), Scene.Lock->GetLockState()->GetRequiredSuccesses(), 2 ) )
                return false;

            FRPGCharacterStatsData Data;
            Data.CharacterLevel = 1;
            Data.AttributeModifiers.Dexterity = 4;
            Data.Proficiencies.Add( Skill->ProficiencyTag, ERPGProficiencyRank::Trained );
            auto* Stats = Scene.Performer->GetCharacterStatsComponent();
            if( !Test.TestNotNull( TEXT( "Stats" ), Stats ) ||
                !Test.TestTrue( TEXT( "Apply stats" ), Stats->TryApplyStatsData( Data ) ) )
                return false;

            CommitListener = ASC->AbilityCommittedCallbacks.AddLambda(
                [this]( UGameplayAbility* Ability ) { OnCommit( Ability ); } );
            EndListener = ASC->OnAbilityEnded.AddLambda(
                [this]( const FAbilityEndedData& End )
                {
                    if( End.AbilitySpecHandle == Handle )
                    {
                        ++Ends;
                        bLastCancelled = End.bWasCancelled;
                    }
                } );
            return true;
        }// Initialize

        bool Attempt( FAutomationTestBase& Test, int32 Roll, FPickLockExpected Expected,
            ECommitProbe Mode = ECommitProbe::Normal )
        {
            const auto* Before = ASC->FindAbilitySpecFromHandle( Handle );
            if( !Test.TestTrue( TEXT( "Same instance before" ),
                    Before && Before->GetPrimaryInstance() == Instance && IsValid( Instance ) ) )
                return false;

            const int32 PreviousEnds = Ends;
            const int32 PreviousCommits = Commits;
            FFixedCheckRandomSource Source( Roll );
            int32 Checks = 0;
            int32 CancelSignals = 0;
            // EndAbility может очистить делегаты экземпляра. Подписываемся на одну попытку.
            const auto CancelListener = Instance->OnGameplayAbilityCancelled.AddLambda(
                [&CancelSignals]() { ++CancelSignals; } );

            Probe = Mode;
            bool bAccepted = false;
            {
                auto& Owner = ASC->AbilityActorInfo->OwnerActor;
                TGuardValue<TWeakObjectPtr<AActor>> RestoreOwner( Owner, Owner );
                bAccepted = FRPGPickLockAbilityTestAccess::Attempt( *Instance, *Scene.Performer, *Scene.Lock, 
                    Source, Mode == ECommitProbe::Reject, Checks );
            }
            
            Instance->OnGameplayAbilityCancelled.Remove( CancelListener );
            Probe = ECommitProbe::Normal;

            // До активации и после неё Spec ищем отдельно
            const auto* After = ASC->FindAbilitySpecFromHandle( Handle );
            const auto* State = Scene.Lock->GetLockState();
            return Test.TestTrue( TEXT( "Accepted by GAS" ), bAccepted ) &&
                Test.TestNotNull( TEXT( "Spec retained" ), After ) &&
                Test.TestTrue( TEXT( "Same instance after" ), After->GetPrimaryInstance() == Instance ) &&
                Test.TestFalse( TEXT( "Inactive spec" ), After->IsActive() ) &&
                Test.TestFalse( TEXT( "Inactive instance" ), Instance->IsActive() ) &&
                Test.TestEqual( TEXT( "CommitCheck calls" ), Checks, Expected.Checks ) &&
                Test.TestEqual( TEXT( "Commits" ), Commits - PreviousCommits, Expected.Commits ) &&
                Test.TestEqual( TEXT( "RNG calls" ), Source.GetCallCount(), Expected.Rolls ) &&
                Test.TestEqual( TEXT( "One end" ), Ends - PreviousEnds, 1 ) &&
                Test.TestEqual( TEXT( "End cancelled" ), bLastCancelled, Expected.bCancelled ) &&
                Test.TestEqual( TEXT( "Cancel signals" ), CancelSignals, Mode == ECommitProbe::Cancel ? 1 : 0 ) &&
                Test.TestNotNull( TEXT( "Lock state after" ), State ) &&
                Test.TestEqual( TEXT( "Progress" ), State->GetCurrentSuccesses(), Expected.Progress );
        }// Attempt
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityGrantTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.Grant",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityGrantTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    FRPGPickLockAbilityTestAccess::RepeatGrant( *Fixture.Scene.Performer );
    int32 Count = 0;
    for( const FGameplayAbilitySpec& Spec : Fixture.ASC->GetActivatableAbilities() )
    {
        if( Spec.Ability && Spec.Ability->IsA<URPGPickLockAbility>() )
        {
            ++Count;
            TestTrue( TEXT( "Handle retained" ), Spec.Handle == Fixture.Handle );
            TestTrue( TEXT( "Instance retained" ), Spec.GetPrimaryInstance() == Fixture.Instance );
        }
    }
    
    TestEqual( TEXT( "No duplicate" ), Count, 1 );
    
    Fixture.ASC->ClearAbility( Fixture.Handle );
    TestTrue( TEXT( "Grant removed" ), Fixture.ASC->FindAbilitySpecFromHandle( Fixture.Handle ) == nullptr );
    TestFalse( TEXT( "Command rejected without grant" ),
        URPGPickLockAbility::TryActivateForLock( *Fixture.Scene.Performer, *Fixture.Scene.Lock ) );
    TestEqual( TEXT( "No end" ), Fixture.Ends, 0 );
    TestEqual( TEXT( "No commit" ), Fixture.Commits, 0 );
    
    return TestEqual( TEXT( "No progress" ), Fixture.Scene.Lock->GetLockState()->GetCurrentSuccesses(), 0 );
}// FRPGPickLockAbilityGrantTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityLifecycleTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.Lifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityLifecycleTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    // Ожидания по порядку: CommitCheck, успешные Commit, вызовы RNG, bWasCancelled, прогресс
    FRPGLockTestAccess::SetPickable( *Fixture.Scene.Lock, false );
    if( !Fixture.Attempt( *this, 13, { 0, 0, 0, true, 0 } ) )
        return false;
    
    FRPGLockTestAccess::SetPickable( *Fixture.Scene.Lock, true );
    
    using EState = ERPGThievesToolkitState;
    auto* Performer = Fixture.Scene.Performer;
    return Fixture.Attempt( *this, 1, { 1, 1, 1, false, 0 } ) &&
        TestTrue( TEXT( "Broken after critical failure" ), Performer->GetThievesToolkitState() == EState::Broken ) &&
        Fixture.Attempt( *this, 13, { 0, 0, 0, true, 0 } ) &&
        TestTrue( TEXT( "Replace after rejection" ), Performer->TryReplaceThievesToolkit() ) &&
        Fixture.Attempt( *this, 12, { 1, 1, 1, false, 0 } ) &&
        TestTrue( TEXT( "Failure keeps toolkit ready" ),
            Performer->GetThievesToolkitState() == EState::Ready ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 2 } ) &&
        Fixture.Attempt( *this, 13, { 0, 0, 0, true, 2 } ) &&
        TestTrue( TEXT( "Unlocked" ), Fixture.Scene.Lock->GetLockState()->IsUnlocked() );
}// FRPGPickLockAbilityLifecycleTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityCommitAndCancelTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.CommitAndCancel",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityCommitAndCancelTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    return Fixture.Attempt( *this, 13, { 1, 0, 0, true, 0 }, 
        ECommitProbe::Reject ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 0, true, 0 }, 
            ECommitProbe::Cancel ) &&
        Fixture.Attempt( *this, 20, { 1, 1, 1, false, 2 } );
}// FRPGPickLockAbilityCommitAndCancelTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityReentryTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.Reentry",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityReentryTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    return Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 }, 
        ECommitProbe::Reenter ) &&
        TestFalse( TEXT( "Nested command rejected" ), Fixture.bNestedAccepted ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 2 } );
}// FRPGPickLockAbilityReentryTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityActorInfoTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.ActorInfo",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityActorInfoTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    AddExpectedErrorPlain( TEXT( "PickLock activation: inconsistent ActorInfo" ),
        EAutomationExpectedErrorFlags::Contains, 1 );
    TestFalse( TEXT( "Missing ASC rejected before reading event" ),
        FRPGPickLockAbilityTestAccess::ProbeMissingASC( *Fixture.Instance, Fixture.Handle, 
            *Fixture.Scene.Performer ) );

    AddExpectedErrorPlain( TEXT( "PickLock ActorInfo changed after Commit" ),
        EAutomationExpectedErrorFlags::Contains, 1 );
    return Fixture.Attempt( *this, 13, { 1, 1, 0, true, 0 },
        ECommitProbe::ChangeOwner ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } );
}// FRPGPickLockAbilityActorInfoTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityTargetChangedTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.TargetChanged",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityTargetChangedTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    // Замок открыт извне после Prepare. Прогресс взлома остаётся прежним — 0/2.
    const bool bAttemptOK = Fixture.Attempt( *this, 13, 
{ 1, 1, 0, true, 0 }, ECommitProbe::Unlock );
    const auto* State = Fixture.Scene.Lock->GetLockState();
    const bool bOpened = TestTrue( TEXT( "External unlock" ), State && State->IsUnlocked() );

    return bAttemptOK && bOpened;
}// FRPGPickLockAbilityTargetChangedTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityResolveErrorTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.ResolveError",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityResolveErrorTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    AddExpectedErrorPlain( TEXT( "PickLock ResolveAndApply error: Core: DiceRollFailed" ),
        EAutomationExpectedErrorFlags::Contains, 1 );
    return Fixture.Attempt( *this, 21, { 1, 1, 1, true, 0 } ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } );
}// FRPGPickLockAbilityResolveErrorTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityTargetsTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.Targets",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityTargetsTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ARPGLock* First = Fixture.Scene.Lock;
    ARPGLock* Second = Fixture.Scene.World->SpawnActor<ARPGLock>(
        FVector( 0.0, 100.0, 100.0 ), FRotator::ZeroRotator );
    if( !TestNotNull( TEXT( "Second lock" ), Second ) ||
        !TestNotNull( TEXT( "Second lock state" ), Second->GetLockState() ) ||
        !Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } ) )
        return false;

    TestEqual( TEXT( "Untouched second" ), Second->GetLockState()->GetCurrentSuccesses(), 0 );
    Fixture.Scene.Lock = Second;
    if( !Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } ) )
        return false;
    
    TestEqual( TEXT( "First unchanged" ), First->GetLockState()->GetCurrentSuccesses(), 1 );
    Fixture.Scene.Lock = First;
    return Fixture.Attempt( *this, 13, { 1, 1, 1, false, 2 } );
}// FRPGPickLockAbilityTargetsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityMissingEventTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.MissingEvent",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityMissingEventTest::RunTest( const FString& Parameters )
{
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    // Штатный вход через ASC без payload. Проверяем раннее завершение и следующий запуск
    AddExpectedMessagePlain( TEXT( "PickLock activation: missing or wrong event" ),
        ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1 );
    if( !TestTrue( TEXT( "GAS started without event" ), Fixture.ASC->TryActivateAbility( Fixture.Handle, false ) ) )
        return false;

    TestEqual( TEXT( "One early end" ), Fixture.Ends, 1 );
    TestTrue( TEXT( "Cancelled end" ), Fixture.bLastCancelled );
    TestEqual( TEXT( "No commit" ), Fixture.Commits, 0 );
    TestFalse( TEXT( "Instance released" ), Fixture.Instance->IsActive() );
    return Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } );
}// FRPGPickLockAbilityMissingEventTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockAbilityToolkitTest, "RPGMechanicsSandbox.Interactions.PickLock.Ability.Toolkit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockAbilityToolkitTest::RunTest( const FString& Parameters )
{
    using EState = ERPGThievesToolkitState;
    FRPGPickLockAbilityFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    auto* Performer = Fixture.Scene.Performer;
    if( !TestTrue( TEXT( "Break before activation" ), Performer->TryBreakThievesToolkit() ) ||
        !Fixture.Attempt( *this, 13, { 0, 0, 0, true, 0 } ) ||
        !TestTrue( TEXT( "Still broken" ), Performer->GetThievesToolkitState() == EState::Broken ) ||
        !TestTrue( TEXT( "Replace broken" ), Performer->TryReplaceThievesToolkit() ) )
        return false;

    // Commit состоялся, но перед броском набор пропал.
    if( !Fixture.Attempt( *this, 13, { 1, 1, 0, true, 0 }, ECommitProbe::RemoveToolkit ) ||
        !TestTrue( TEXT( "Removed at commit" ), Performer->GetThievesToolkitState() == EState::Missing ) )
        return false;

    // Новая команда без набора должна остановиться раньше, уже в Prepare.
    return Fixture.Attempt( *this, 13, { 0, 0, 0, true, 0 } ) &&
        TestTrue( TEXT( "Supply replacement" ), Performer->TryReplaceThievesToolkit() ) &&
        Fixture.Attempt( *this, 13, { 1, 1, 1, false, 1 } );
}// FRPGPickLockAbilityToolkitTest::RunTest

#endif // WITH_DEV_AUTOMATION_TESTS
