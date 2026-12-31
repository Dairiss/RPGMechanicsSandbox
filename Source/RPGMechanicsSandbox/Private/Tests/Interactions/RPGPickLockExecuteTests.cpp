#if WITH_DEV_AUTOMATION_TESTS

#include "Math/Vector.h"
#include "Misc/Optional.h"
#include "GameplayEffect.h"
#include "Misc/AutomationTest.h"
#include "GameplayTagContainer.h"
#include "AbilitySystemComponent.h"
#include "UObject/UObjectGlobals.h"
#include "Internationalization/Text.h"

#include "Random/IRPGRandomSource.h"
#include "Checks/RPGCheckModifierTypes.h"
#include "GameplayTags/RPGGameplayTags.h"

#include "Components/RPGCheckTypes.h"
#include "Components/SceneComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Data/RPGCharacterStatsData.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "Data/Equipment/RPGThievesToolkitTypes.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGPickLockAction.h"

#include "Tests/Helpers/RPGTestCharacter.h"
#include "Tests/Helpers/FixedCheckRandomSource.h"
#include "Tests/Helpers/RPGPickLockAccessFixture.h"
#include "Tests/Helpers/RPGTestGameplayEffectFactory.h"


namespace
{
    struct FRPGPickLockExecuteFixture
    {
        FRPGCharacterStatsData Data;
        FRPGPickLockAccessFixture Scene;
        URPGSkillDefinition* Skill = nullptr;

        bool ApplyStats( FAutomationTestBase& Test ) const
        {
            auto* Stats = Scene.Performer->GetCharacterStatsComponent();
            return Test.TestNotNull( TEXT( "Stats" ), Stats ) &&
                Test.TestTrue( TEXT( "Apply stats" ), Stats->TryApplyStatsData( Data ) );
        }// ApplyStats

        bool Initialize( FAutomationTestBase& Test, int32 Required = 2 )
        {
            if( !Scene.Initialize( Test, Required ) )
                return false;

            Skill = NewObject<URPGSkillDefinition>( Scene.Performer );
            if( !Test.TestNotNull( TEXT( "Skill" ), Skill ) )
                return false;

            Skill->ProficiencyTag = RPGTags::Proficiency_Skill_Thievery;
            Skill->CheckTag = RPGTags::Check_Skill_Thievery;
            Skill->DefaultAttribute = ERPGAttribute::Dexterity;
            Data.CharacterLevel = 1;
            Data.AttributeModifiers.Dexterity = 4;
            Data.Proficiencies.Add( Skill->ProficiencyTag, ERPGProficiencyRank::Trained );
            return ApplyStats( Test );
        }// Initialize

        FRPGPickLockResult Attempt( FAutomationTestBase& Test, int32 Roll, int32 ExpectedCalls ) const
        {
            FFixedCheckRandomSource Random( Roll );
            auto Result = FRPGPickLockAction::Execute( Scene.Performer, Scene.Lock, Skill, Random );
            Test.TestEqual( TEXT( "RNG calls" ), Random.GetCallCount(), ExpectedCalls );
            return Result;
        }// Attempt

        void VerifyState( FAutomationTestBase& Test, int32 Current, bool bOpen ) const
        {
            const auto* State = Scene.Lock->GetLockState();
            if( !Test.TestNotNull( TEXT( "Actor state" ), State ) )
                return;
            Test.TestEqual( TEXT( "Actor progress" ), State->GetCurrentSuccesses(), Current );
            Test.TestEqual( TEXT( "Actor open" ), State->IsUnlocked(), bOpen );
        }// VerifyState
    };

    template<typename T>
    void ExpectPickLockError( FAutomationTestBase& Test, const FString& Name, const FRPGPickLockResult& Result, 
                            T Expected )
    {
        if( !Test.TestTrue( Name + TEXT( " - error" ), Result.HasError() ) )
            return;
        const T* Error = Result.GetError().TryGet<T>();
        if( Test.TestNotNull( Name + TEXT( " - category" ), Error ) )
            Test.TestTrue( Name + TEXT( " - reason" ), *Error == Expected );
    }// ExpectPickLockError

    template<typename T>
    void ExpectPickLockCheckError( FAutomationTestBase& Test, const FString& Name, const FRPGPickLockResult& Result, 
                                T Expected )
    {
        if( !Test.TestTrue( Name + TEXT( " - error" ), Result.HasError() ) )
            return;
        const auto* SkillError = Result.GetError().TryGet<FRPGSkillCheckError>();
        if( !Test.TestNotNull( Name + TEXT( " - check" ), SkillError ) )
            return;
        const T* Error = SkillError->TryGet<T>();
        if( Test.TestNotNull( Name + TEXT( " - category" ), Error ) )
            Test.TestTrue( Name + TEXT( " - reason" ), *Error == Expected );
    }// ExpectPickLockCheckError
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockDegreesTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.Degrees",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockDegreesTest::RunTest( const FString& Parameters )
{
    using EDegree = PF2e::EDegreeOfSuccess;
    using EState = ERPGThievesToolkitState;
    
    struct FCase
    {
        int32 Roll;
        int32 Required;
        EDegree Base;
        EDegree Final;
        int32 Award;
        int32 Applied;
    };
    const FCase Cases[] = {
        { 13, 2, EDegree::Success, EDegree::Success, 1, 1 },
        { 20, 2, EDegree::Success, EDegree::CriticalSuccess, 2, 2 },
        {  5, 2, EDegree::Failure, EDegree::Failure, 0, 0 },
        {  1, 2, EDegree::CriticalFailure, EDegree::CriticalFailure, 0, 0 },
        { 20, 1, EDegree::Success, EDegree::CriticalSuccess, 2, 1 }
    };

    for( const FCase& Case : Cases )
    {
        FRPGPickLockExecuteFixture Fixture;
        if( !Fixture.Initialize( *this, Case.Required ) )
            return false;

        const FString Name = FString::Printf( TEXT( "d20 = %d threshold = %d " ), Case.Roll, Case.Required );
        const auto Result = Fixture.Attempt( *this, Case.Roll, 1 );
        if( !TestTrue( Name + TEXT( "Outcome" ), Result.HasValue() ) )
            return false;

        const auto& O = Result.GetValue();
        TestEqual( Name + TEXT( "Natural" ), O.CheckResult.NaturalRoll, Case.Roll );
        TestEqual( Name + TEXT( "DC" ), O.CheckResult.DifficultyClass, 20 );
        TestEqual( Name + TEXT( "Total" ), O.CheckResult.TotalResult, Case.Roll + 7 );
        TestEqual( Name + TEXT( "Base" ), O.CheckResult.DegreeOfSuccess.BaseDegree, Case.Base );
        TestEqual( Name + TEXT( "Final" ), O.CheckResult.DegreeOfSuccess.FinalDegree, Case.Final );
        TestEqual( Name + TEXT( "Previous" ), O.PreviousSuccesses, 0 );
        TestEqual( Name + TEXT( "Award" ), O.SuccessesToAdd, Case.Award );
        TestEqual( Name + TEXT( "Delta" ), O.GetAppliedSuccesses(), Case.Applied );
        TestEqual( Name + TEXT( "Snapshot" ), O.StateAfter.GetCurrentSuccesses(), Case.Applied );
        TestEqual( Name + TEXT( "Open" ), O.StateAfter.IsUnlocked(), Case.Applied == Case.Required );
        Fixture.VerifyState( *this, Case.Applied, Case.Applied == Case.Required );
        
        const EState ExpectedToolkit = Case.Final == EDegree::CriticalFailure ? EState::Broken : EState::Ready;
        TestTrue( Name + TEXT( "Toolkit before" ), O.ToolkitBefore == EState::Ready );
        TestTrue( Name + TEXT( "Toolkit after" ), O.ToolkitAfter == ExpectedToolkit );
        TestTrue( Name + TEXT( "Live toolkit" ), 
            Fixture.Scene.Performer->GetThievesToolkitState() == ExpectedToolkit );
    }
    
    return true;
}// FRPGPickLockDegreesTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockRetriesTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.Retries",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockRetriesTest::RunTest( const FString& Parameters )
{
    using EState = ERPGThievesToolkitState;
    
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    const auto First = Fixture.Attempt( *this, 13, 1 );
    if( !TestTrue( TEXT( "First outcome" ), First.HasValue() ) )
        return false;
    Fixture.VerifyState( *this, 1, false );

    auto* Performer = Fixture.Scene.Performer;
    const auto Miss = Fixture.Attempt( *this, 5, 1 );
    if( !TestTrue( TEXT( "Failure is an outcome" ), Miss.HasValue() ) )
        return false;
    
    TestEqual( TEXT( "Failure delta" ), Miss.GetValue().GetAppliedSuccesses(), 0 );
    TestTrue( TEXT( "Failure keeps toolkit" ), Performer->GetThievesToolkitState() == EState::Ready );
    Fixture.VerifyState( *this, 1, false );

    const auto CriticalFail = Fixture.Attempt( *this, 1, 1 );
    if( !TestTrue( TEXT( "Critical failure is an outcome" ), CriticalFail.HasValue() ) )
        return false;
    
    const auto& Old = CriticalFail.GetValue();
    TestEqual( TEXT( "Critical failure delta" ), Old.GetAppliedSuccesses(), 0 );
    TestTrue( TEXT( "Toolkit broke" ), Performer->GetThievesToolkitState() == EState::Broken );
    Fixture.VerifyState( *this, 1, false );

    ExpectPickLockError( *this, TEXT( "Blocked with broken toolkit" ),
        Fixture.Attempt( *this, 20, 0 ), ERPGPickLockActionError::ToolkitBroken );
    Fixture.VerifyState( *this, 1, false );

    if( !TestTrue( TEXT( "Replace" ), Performer->TryReplaceThievesToolkit() ) )
        return false;
    
    TestTrue( TEXT( "Now ready" ), Performer->GetThievesToolkitState() == EState::Ready );
    TestTrue( TEXT( "Old outcome retained" ),
        Old.ToolkitBefore == EState::Ready && Old.ToolkitAfter == EState::Broken );
    TestEqual( TEXT( "Old lock progress" ), Old.StateAfter.GetCurrentSuccesses(), 1 );
    Fixture.VerifyState( *this, 1, false );

    const auto Final = Fixture.Attempt( *this, 20, 1 );
    if( !TestTrue( TEXT( "Critical success" ), Final.HasValue() ) )
        return false;
    
    TestEqual( TEXT( "Previous" ), Final.GetValue().PreviousSuccesses, 1 );
    TestEqual( TEXT( "Award" ), Final.GetValue().SuccessesToAdd, 2 );
    TestEqual( TEXT( "Clamped delta" ), Final.GetValue().GetAppliedSuccesses(), 1 );
    TestEqual( TEXT( "Old snapshot" ), First.GetValue().StateAfter.GetCurrentSuccesses(), 1 );
    TestFalse( TEXT( "Old snapshot still closed" ), First.GetValue().StateAfter.IsUnlocked() );

    ExpectPickLockError( *this, TEXT( "Open lock" ), Fixture.Attempt( *this, 20, 0 ),
        ERPGPickLockAccessResult::AlreadyUnlocked );
    Fixture.VerifyState( *this, 2, true );
    
    return true;
}// FRPGPickLockRetriesTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockRejectionsTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.Rejections",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockRejectionsTest::RunTest( const FString& Parameters )
{
    using EAccess = ERPGPickLockAccessResult;
    using EAction = ERPGPickLockActionError;
    using EPrep = ERPGCheckPreparationError;
    
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    FFixedCheckRandomSource Source( 20 );
    ExpectPickLockError( *this, TEXT( "Missing character" ),
        FRPGPickLockAction::Execute( nullptr, Fixture.Scene.Lock, Fixture.Skill, Source ), 
        EAccess::InvalidPerformer );
    ExpectPickLockError( *this, TEXT( "Missing lock" ),
        FRPGPickLockAction::Execute( Fixture.Scene.Performer, nullptr, Fixture.Skill, Source ), 
        EAccess::InvalidTarget );
    TestEqual( TEXT( "No participant RNG" ), Source.GetCallCount(), 0 );

    const FVector Origin = Fixture.Scene.Performer->GetActorLocation();
    auto* Saved = Fixture.Skill;
    
    Fixture.Skill = nullptr;
    Fixture.Scene.InteractionPoint->SetWorldLocation( Origin + FVector( 151, 0, 0 ) );
    ExpectPickLockError( *this, TEXT( "Range first" ), 
        Fixture.Attempt( *this, 20, 0 ), EAccess::TooFar );
    
    Fixture.Scene.InteractionPoint->SetWorldLocation( Origin + FVector( 100, 0, 0 ) );
    ExpectPickLockCheckError( *this, TEXT( "Missing DA" ), 
        Fixture.Attempt( *this, 20, 0 ), EPrep::MissingSkillDefinition );
    
    Fixture.Skill = Saved;
    FRPGLockTestAccess::SetPickable( *Fixture.Scene.Lock, false );
    ExpectPickLockError( *this, TEXT( "Disabled" ), 
        Fixture.Attempt( *this, 20, 0 ), EAccess::NotPickable );
    FRPGLockTestAccess::SetPickable( *Fixture.Scene.Lock, true );

    Fixture.Skill->CheckTag = RPGTags::Check_Skill_Athletics;
    ExpectPickLockError( *this, TEXT( "Wrong check" ), 
        Fixture.Attempt( *this, 20, 0 ), EAction::WrongSkillDefinition );
    
    Fixture.Skill->CheckTag = RPGTags::Check_Skill_Thievery;
    Fixture.Skill->ProficiencyTag = RPGTags::Proficiency_Skill_Athletics;
    ExpectPickLockError( *this, TEXT( "Wrong proficiency" ), Fixture.Attempt( *this, 20, 0 ),
        EAction::WrongSkillDefinition );
    
    Fixture.Skill->ProficiencyTag = RPGTags::Proficiency_Skill_Thievery;
    Fixture.Skill->DefaultAttribute = ERPGAttribute::Intelligence;
    ExpectPickLockError( *this, TEXT( "Wrong attribute" ), 
        Fixture.Attempt( *this, 20, 0 ), EAction::WrongSkillDefinition );
    Fixture.Skill->DefaultAttribute = ERPGAttribute::Dexterity;

    Fixture.Data.Proficiencies.Reset();
    if( !Fixture.ApplyStats( *this ) )
        return false;
    
    ExpectPickLockCheckError( *this, TEXT( "Missing rank" ), 
        Fixture.Attempt( *this, 20, 0 ), EPrep::MissingOrInvalidProficiency );

    Fixture.Data.Proficiencies.Add( Fixture.Skill->ProficiencyTag, ERPGProficiencyRank::Untrained );
    if( !Fixture.ApplyStats( *this ) )
        return false;
    
    ExpectPickLockError( *this, TEXT( "Untrained" ), Fixture.Attempt( *this, 20, 0 ),
        EAction::InsufficientProficiency );
    Fixture.VerifyState( *this, 0, false );
    
    return true;
}// FRPGPickLockRejectionsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockResolutionErrorsTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.ResolutionErrors",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockResolutionErrorsTest::RunTest( const FString& Parameters )
{
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    ExpectPickLockCheckError( *this, TEXT( "Invalid d20" ), 
        Fixture.Attempt( *this, 21, 1 ), PF2e::ECheckResolveError::DiceRollFailed );
    
    Fixture.Data.AttributeModifiers.Dexterity = MAX_int32;
    if( !Fixture.ApplyStats( *this ) )
        return false;
    
    ExpectPickLockCheckError( *this, TEXT( "Overflow after roll" ), 
    Fixture.Attempt( *this, 13, 1 ), PF2e::ECheckResolveError::TotalOutOfRange );
    Fixture.VerifyState( *this, 0, false );
    
    TestTrue( TEXT( "Resolve errors keep toolkit ready" ),
        Fixture.Scene.Performer->GetThievesToolkitState() == ERPGThievesToolkitState::Ready );
    
    return true;
}// FRPGPickLockResolutionErrorsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockEffectsTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.GameplayEffects",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockEffectsTest::RunTest( const FString& Parameters )
{
    using FFactory = FRPGTestGameplayEffectFactory;
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;
    
    auto* ASC = Fixture.Scene.Performer->GetAbilitySystemComponent();
    if( !TestNotNull( TEXT( "ASC" ), ASC ) )
        return false;

    // BeginPlay персонажа уже вызвал InitAbilityActorInfo.
    auto PenaltyRule = FFactory::CreateRule( FName( TEXT( "ThieveryPenalty" ) ), ERPGModifierType::Status, -1,
        Fixture.Skill->CheckTag );
    PenaltyRule.SourceDisplayName = FText::FromString( TEXT( "Shaky hands" ) );
    auto* Penalty = FFactory::CreateEffect( { PenaltyRule } );
    
    const auto Handle = FFactory::ApplyEffect( *ASC, Penalty );
    if( !TestTrue( TEXT( "Applied penalty" ), Handle.IsValid() ) )
        return false;

    const auto WithPenalty = Fixture.Attempt( *this, 13, 1 );
    if( !TestTrue( TEXT( "First outcome" ), WithPenalty.HasValue() ) )
        return false;
    
    Fixture.VerifyState( *this, 0, false );
    TestEqual( TEXT( "Failure at 19" ), WithPenalty.GetValue().CheckResult.DegreeOfSuccess.FinalDegree,
        PF2e::EDegreeOfSuccess::Failure );

    if( !TestTrue( TEXT( "Remove penalty" ), ASC->RemoveActiveGameplayEffect( Handle, -1 ) ) )
        return false;
    
    const auto WithoutPenalty = Fixture.Attempt( *this, 13, 1 );
    if( !TestTrue( TEXT( "Second outcome" ), WithoutPenalty.HasValue() ) )
        return false;
    
    TestEqual( TEXT( "Old total" ), WithPenalty.GetValue().CheckResult.TotalResult, 19 );
    TestEqual( TEXT( "Included modifier" ),
        WithPenalty.GetValue().CheckResult.ModifierResolution.TotalModifier, -1 );
    TestEqual( TEXT( "New total" ), WithoutPenalty.GetValue().CheckResult.TotalResult, 20 );
    
    const auto& OldOutcome = WithPenalty.GetValue();
    const auto& NewOutcome = WithoutPenalty.GetValue();

    const auto& Entries = OldOutcome.CheckResult.ModifierResolution.Entries;
    const auto& Sources = OldOutcome.ModifierSources;

    if( !TestEqual( TEXT( "Old modifier count" ), Entries.Num(), 1 ) ||
        !TestEqual( TEXT( "Old source count" ), Sources.Num(), 1 ) )
        return false;

    TestEqual( TEXT( "Source matches resolved modifier" ), 
        Sources[0].Source, Entries[0].Modifier.Source );
    TestEqual( TEXT( "Old display name preserved" ),
        Sources[0].DisplayName.ToString(), FString( TEXT( "Shaky hands" ) ) );
    TestTrue( TEXT( "Penalty applied" ), Entries[0].bApplied );
    TestEqual( TEXT( "Fresh source count" ),
        NewOutcome.ModifierSources.Num(), 0 );
    
    Fixture.VerifyState( *this, 1, false );

    auto* Invalid = FFactory::CreateEffect( { FFactory::CreateRule(
        FName( TEXT( "InvalidRule" ) ), ERPGModifierType::Status, -1, FGameplayTagQuery{} ) } );
    const auto InvalidHandle = FFactory::ApplyEffect( *ASC, Invalid );
    if( !TestTrue( TEXT( "Applied invalid rule" ), InvalidHandle.IsValid() ) )
        return false;

    Fixture.Data.Proficiencies.Add( Fixture.Skill->ProficiencyTag, ERPGProficiencyRank::Untrained );
    if( !Fixture.ApplyStats( *this ) )
        return false;
    
    ExpectPickLockError( *this, TEXT( "Rank before collector" ), 
        Fixture.Attempt( *this, 13, 0 ), 
        ERPGPickLockActionError::InsufficientProficiency );

    Fixture.Data.Proficiencies.Add( Fixture.Skill->ProficiencyTag, ERPGProficiencyRank::Trained );
    if( !Fixture.ApplyStats( *this ) )
        return false;
    
    AddExpectedErrorPlain( TEXT( "Modifier collection failed." ), 
        EAutomationExpectedErrorFlags::Contains, 1 );
    ExpectPickLockCheckError( *this, TEXT( "Broken rule" ), 
        Fixture.Attempt( *this, 13, 0 ), 
        ERPGCheckPreparationError::ModifierCollectionFailed );
    
    Fixture.VerifyState( *this, 1, false );
    TestTrue( TEXT( "Remove invalid rule" ), 
        ASC->RemoveActiveGameplayEffect( InvalidHandle, -1 ) );
    
    return true;
}// FRPGPickLockEffectsTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockTargetChangedTest, "RPGMechanicsSandbox.Interactions.PickLock.Execute.TargetChanged",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockTargetChangedTest::RunTest( const FString& Parameters )
{
    // Искусственный побочный эффект проверяет защиту между допуском и применением.
    struct FUnlockDuringRoll final : IRPGRandomSource
    {
        explicit FUnlockDuringRoll( ARPGLock& InTarget ) : Target( InTarget ) {}

        virtual TOptional<int32> GenerateInt( int32 Min, int32 Max ) override
        {
            ++Calls;
            bOpened = Target.Unlock();
            return 13;
        }

        ARPGLock& Target;
        int32 Calls = 0;
        bool bOpened = false;
    };

    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    FUnlockDuringRoll Random( *Fixture.Scene.Lock );
    const auto Result = FRPGPickLockAction::Execute(  Fixture.Scene.Performer, 
        Fixture.Scene.Lock, Fixture.Skill, Random );
    TestTrue( TEXT( "External unlock" ), Random.bOpened );
    TestEqual( TEXT( "No reroll" ), Random.Calls, 1 );
    ExpectPickLockError( *this, TEXT( "Changed after access" ), Result,
        ERPGPickLockActionError::ProgressApplicationFailed );
    
    Fixture.VerifyState( *this, 0, true );
    
    return true;
}// FRPGPickLockTargetChangedTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockSnapshotTest, "RPGMechanicsSandbox.Interactions.PickLock.Phases.Snapshot",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockSnapshotTest::RunTest( const FString& Parameters )
{
    using FAction = FRPGPickLockAction;
    using FFactory = FRPGTestGameplayEffectFactory;
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    auto* ASC = Fixture.Scene.Performer->GetAbilitySystemComponent();
    if( !TestNotNull( TEXT( "ASC" ), ASC ) )
        return false;

    auto FirstRule = FFactory::CreateRule( FName( TEXT( "SnapshotPenalty" ) ), ERPGModifierType::Status, -1,
        Fixture.Skill->CheckTag );
    FirstRule.SourceDisplayName = FText::FromString( TEXT( "Shaky hands" ) );

    auto SecondRule = FFactory::CreateRule( FName( TEXT( "CompetingPenalty" ) ), ERPGModifierType::Status,
        -1, Fixture.Skill->CheckTag );
    SecondRule.SourceDisplayName = FText::FromString( TEXT( "Fear" ) );

    auto* Penalty = FFactory::CreateEffect( { FirstRule, SecondRule } );
    const auto GE = FFactory::ApplyEffect( *ASC, Penalty );
    if( !TestTrue( TEXT( "Apply GE" ), GE.IsValid() ) )
        return false;

    const auto Prepared = FAction::Prepare( Fixture.Scene.Performer, 
        Fixture.Scene.Lock, Fixture.Skill );
    if( !TestTrue( TEXT( "Prepare with GE" ), Prepared.HasValue() ) ||
        !TestTrue( TEXT( "Remove GE" ), ASC->RemoveActiveGameplayEffect( GE, -1 ) ) )
        return false;

    FFixedCheckRandomSource Source( 13 );
    const auto Old = FAction::ResolveAndApply( Fixture.Scene.Performer, Fixture.Scene.Lock, 
        Prepared.GetValue(), &Source );
    if( !TestTrue( TEXT( "Resolve snapshot" ), Old.HasValue() ) )
        return false;

    TestEqual( TEXT( "One roll" ), Source.GetCallCount(), 1 );
    TestEqual( TEXT( "Old total" ), Old.GetValue().CheckResult.TotalResult, 19 );
    
    const auto& Outcome = Old.GetValue();
    const auto& Entries = Outcome.CheckResult.ModifierResolution.Entries;
    const auto& Sources = Outcome.ModifierSources;
    const auto& PreparedSources = Prepared.GetValue().ModifierSources;

    if( !TestEqual( TEXT( "Prepared sources" ), PreparedSources.Num(), 2 ) ||
        !TestEqual( TEXT( "Resolved entries" ), Entries.Num(), 2 ) ||
        !TestEqual( TEXT( "Outcome sources" ), Sources.Num(), 2 ) )
        return false;

    int32 AppliedCount = 0;

    for( int32 Index = 0; Index < Entries.Num(); ++Index )
    {
        const FString Description = FString::Printf( TEXT( "Modifier %d" ), Index );
        TestEqual( Description + TEXT( " - source" ), Sources[Index].Source, 
            Entries[Index].Modifier.Source );
        TestEqual( Description + TEXT( " - display name" ), Sources[Index].DisplayName.ToString(),
            PreparedSources[Index].DisplayName.ToString() );

        if( Entries[Index].bApplied )
            ++AppliedCount;
    }

    TestEqual( TEXT( "Only one status penalty applied" ), AppliedCount, 1 );
    
    Fixture.VerifyState( *this, 0, false );

    const auto Fresh = Fixture.Attempt( *this, 13, 1 );
    if( !TestTrue( TEXT( "Fresh attempt" ), Fresh.HasValue() ) )
        return false;

    TestEqual( TEXT( "Fresh total" ), Fresh.GetValue().CheckResult.TotalResult, 20 );
    TestEqual( TEXT( "Fresh attempt has no sources" ), Fresh.GetValue().ModifierSources.Num(), 0 );
    TestEqual( TEXT( "Old snapshot intact" ), Old.GetValue().StateAfter.GetCurrentSuccesses(), 0 );
    Fixture.VerifyState( *this, 1, false );
    
    return true;
}// FRPGPickLockSnapshotTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockRevalidateTest, "RPGMechanicsSandbox.Interactions.PickLock.Phases.Revalidate",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockRevalidateTest::RunTest( const FString& Parameters )
{
    using FAction = FRPGPickLockAction;
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    const auto Prepared = FAction::Prepare( Fixture.Scene.Performer, Fixture.Scene.Lock, 
        Fixture.Skill );
    if( !TestTrue( TEXT( "Prepare" ), Prepared.HasValue() ) )
        return false;

    FFixedCheckRandomSource Source( 13 );
    auto Mismatched = Prepared.GetValue();
    Mismatched.Request.DifficultyClass = 25;
    ExpectPickLockError( *this, TEXT( "DC mismatch" ),
        FAction::ResolveAndApply( Fixture.Scene.Performer, Fixture.Scene.Lock, Mismatched, &Source ),
        ERPGPickLockActionError::DifficultyClassChanged );

    if( !TestTrue( TEXT( "External unlock before resolve" ), Fixture.Scene.Lock->Unlock() ) )
        return false;

    ExpectPickLockError( *this, TEXT( "Opened after prepare" ),
        FAction::ResolveAndApply( Fixture.Scene.Performer, Fixture.Scene.Lock, Prepared.GetValue(), &Source ),
        ERPGPickLockAccessResult::AlreadyUnlocked );
    TestEqual( TEXT( "No rolls" ), Source.GetCallCount(), 0 );
    Fixture.VerifyState( *this, 0, true );
    
    return true;
}// FRPGPickLockRevalidateTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockToolkitAccessTest, "RPGMechanicsSandbox.Interactions.PickLock.Phases.ToolkitAccess",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockToolkitAccessTest::RunTest( const FString& Parameters )
{
    using EAction = ERPGPickLockActionError;
    using FAction = FRPGPickLockAction;
    FRPGPickLockExecuteFixture Fixture;
    if( !Fixture.Initialize( *this ) )
        return false;

    auto* Performer = Fixture.Scene.Performer;
    auto* Lock = Fixture.Scene.Lock;

    for( const EAction Expected : { EAction::ToolkitMissing, EAction::ToolkitBroken } )
    {
        const bool bMissing = Expected == EAction::ToolkitMissing;
        const FString Label = bMissing ? TEXT( "Missing" ) : TEXT( "Broken" );
        const auto Prepared = FAction::Prepare( Performer, Lock, Fixture.Skill );
        if( !TestTrue( Label + TEXT( " - prepare while ready" ), Prepared.HasValue() ) )
            return false;

        const bool bChanged = bMissing ? Performer->TryRemoveThievesToolkit() :
            Performer->TryBreakThievesToolkit();
        if( !TestTrue( Label + TEXT( " - change after prepare" ), bChanged ) )
            return false;

        FFixedCheckRandomSource Source( 13 );
        ExpectPickLockError( *this, Label + TEXT( " - resolve" ),
            FAction::ResolveAndApply( Performer, Lock, Prepared.GetValue(), &Source ), Expected );
        TestEqual( Label + TEXT( " - no roll after change" ), Source.GetCallCount(), 0 );

        // Проверяем именно Prepare. Проверка только через Execute могла бы пройти
        // за счёт повторной проверки в ResolveAndApply
        const auto Denied = FAction::Prepare( Performer, Lock, Fixture.Skill );
        if( !TestTrue( Label + TEXT( " - prepare denied" ), Denied.HasError() ) )
            return false;

        const auto* Reason = Denied.GetError().TryGet<EAction>();
        if( !TestTrue( Label + TEXT( " - exact reason" ), Reason && *Reason == Expected ) )
            return false;

        Fixture.VerifyState( *this, 0, false );
        if( !TestTrue( Label + TEXT( " - replace" ), Performer->TryReplaceThievesToolkit() ) )
            return false;
    }

    const auto Fresh = Fixture.Attempt( *this, 13, 1 );
    if( !TestTrue( TEXT( "New attempt after replacement" ), Fresh.HasValue() ) )
        return false;

    Fixture.VerifyState( *this, 1, false );
    return true;
}// FRPGPickLockToolkitAccessTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockToolkitFinalDegreeTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Execute.ToolkitFinalDegree",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockToolkitFinalDegreeTest::RunTest( const FString& Parameters )
{
    using EDegree = PF2e::EDegreeOfSuccess;
    using EState = ERPGThievesToolkitState;
    struct FCase
    {
        int32 Roll;
        int32 Dexterity;
        int32 Total;
        EDegree Base;
        EDegree Final;
        EState Expected;
    };

    const FCase Cases[] = {
        { 1, 7, 11, EDegree::Failure, EDegree::CriticalFailure, EState::Broken },
        { 20, -13, 10, EDegree::CriticalFailure, EDegree::Failure, EState::Ready }
    };

    for( const FCase& Case : Cases )
    {
        FRPGPickLockExecuteFixture Fixture;
        if( !Fixture.Initialize( *this ) )
            return false;

        Fixture.Data.AttributeModifiers.Dexterity = Case.Dexterity;
        if( !Fixture.ApplyStats( *this ) )
            return false;

        const FString Label = FString::Printf( TEXT( "d20=%d " ), Case.Roll );
        const auto Result = Fixture.Attempt( *this, Case.Roll, 1 );
        if( !TestTrue( Label + TEXT( "Outcome" ), Result.HasValue() ) )
            return false;

        const auto& O = Result.GetValue();
        TestEqual( Label + TEXT( "Total" ), O.CheckResult.TotalResult, Case.Total );
        TestEqual( Label + TEXT( "Base" ), O.CheckResult.DegreeOfSuccess.BaseDegree, Case.Base );
        TestEqual( Label + TEXT( "Final" ), O.CheckResult.DegreeOfSuccess.FinalDegree, Case.Final );
        TestTrue( Label + TEXT( "Snapshot" ),
            O.ToolkitBefore == EState::Ready && O.ToolkitAfter == Case.Expected );
        TestTrue( Label + TEXT( "Performer" ),
            Fixture.Scene.Performer->GetThievesToolkitState() == Case.Expected );
        Fixture.VerifyState( *this, 0, false );
    }

    return true;
}// FRPGPickLockToolkitFinalDegreeTest::RunTest

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FRPGPickLockToolkitDuringRollTest,
    "RPGMechanicsSandbox.Interactions.PickLock.Execute.ToolkitDuringRoll",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter )

bool FRPGPickLockToolkitDuringRollTest::RunTest( const FString& Parameters )
{
    using EAction = ERPGPickLockActionError;
    using EState = ERPGThievesToolkitState;
    struct FChangeDuringRoll final : IRPGRandomSource
    {
        FRPGPickLockExecuteFixture& Fixture;
        bool bOpen;
        bool bChanged = false;
        int32 Calls = 0;

        FChangeDuringRoll( FRPGPickLockExecuteFixture& InFixture, bool bInOpen )
            : Fixture( InFixture ), bOpen( bInOpen ) {}

        virtual TOptional<int32> GenerateInt( int32 Min, int32 Max ) override
        {
            ++Calls;
            bChanged = bOpen ? Fixture.Scene.Lock->Unlock() :
                Fixture.Scene.Performer->TryRemoveThievesToolkit();
            return bOpen ? 1 : 13;
        }
    };

    for( bool bOpen : { true, false } )
    {
        FRPGPickLockExecuteFixture Fixture;
        if( !Fixture.Initialize( *this ) )
            return false;

        const FString Label = bOpen ? TEXT( "External unlock" ) : TEXT( "External removal" );
        FChangeDuringRoll Random( Fixture, bOpen );
        const auto Result = FRPGPickLockAction::Execute( Fixture.Scene.Performer,
            Fixture.Scene.Lock, Fixture.Skill, Random );
        TestTrue( Label + TEXT( " performed" ), Random.bChanged );
        TestEqual( Label + TEXT( " one roll" ), Random.Calls, 1 );
        ExpectPickLockError( *this, Label, Result,
            bOpen ? EAction::ProgressApplicationFailed : EAction::ToolkitApplicationFailed );
        Fixture.VerifyState( *this, 0, bOpen );
        TestTrue( Label + TEXT( " no additional effect" ),
            Fixture.Scene.Performer->GetThievesToolkitState() ==
                ( bOpen ? EState::Ready : EState::Missing ) );
    }

    return true;
}// FRPGPickLockToolkitDuringRollTest::RunTest

#endif // WITH_DEV_AUTOMATION_TESTS