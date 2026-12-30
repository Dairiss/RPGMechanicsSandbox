#include "GAS/Abilities/RPGPickLockAbility.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "Abilities/GameplayAbilityTargetTypes.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"

#include "GameplayAbilitySpec.h"
#include "GameplayAbilitySpecHandle.h"

#include "Templates/SubclassOf.h"
#include "UObject/UObjectGlobals.h"

#include "Interactions/RPGLock.h"
#include "Components/RPGCheckTypes.h"
#include "Characters/RPGCharacterBase.h"
#include "GameplayTags/RPGGameplayTags.h"
#include "Interactions/RPGPickLockTypes.h"
#include "Interactions/RPGPickLockAction.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "Rulesets/PF2e/Checks/CheckTypes.h"

#include "Math/Color.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "RPGMechanicsSandbox.h"

namespace 
{
    const TCHAR* PickLockDegreeName( PF2e::EDegreeOfSuccess Degree )
    {
        using enum PF2e::EDegreeOfSuccess;
        switch( Degree )
        {
            case CriticalFailure:
                return TEXT( "CriticalFailure" );
            case Failure:
                return TEXT( "Failure" );
            case Success:
                return TEXT( "Success" );
            case CriticalSuccess:
                return TEXT( "CriticalSuccess" );
        }
        
        return TEXT( "UnknownDegree" );
    }// PickLockDegreeName
    
    const TCHAR* PickLockToolkitName( ERPGThievesToolkitState State )
    {
        using EState = ERPGThievesToolkitState;
        switch( State )
        {
            case EState::Missing:
                return TEXT( "Missing" );
            case EState::Ready:
                return TEXT( "Ready" );
            case EState::Broken:
                return TEXT( "Broken" );
        }
        return TEXT( "Invalid" );
    }// PickLockToolkitName
    
    // TODO: заменить при переходе к UMG
    void ShowPickLockMessage( const FString& Message, FColor Color )
    {
        if( GEngine )
            GEngine->AddOnScreenDebugMessage( INDEX_NONE, 4.0f, Color, Message );
    }// ShowPickLockMessage
    
    void ReportPickLockOutcome( const FString& Context, const FRPGPickLockOutcome& Outcome, bool bShowOnScreen )
    {
        // Тк blueprint мог изменить или уничтожить замок, то используем снимок попытки
        const auto& Roll = Outcome.CheckResult;
        const auto& State = Outcome.StateAfter;
        const TCHAR* Final = PickLockDegreeName( Roll.DegreeOfSuccess.FinalDegree );
        const TCHAR* ToolkitBefore = PickLockToolkitName( Outcome.ToolkitBefore );
        const TCHAR* ToolkitAfter = PickLockToolkitName( Outcome.ToolkitAfter );
        
        UE_LOG( LogRPGMechanicsSandbox, Log,
            TEXT( "PickLock outcome: %s, d20=%d DEX=%d Prof=%d Mods=%d Total=%d DC=%d Base=%s Final=%s "
                  "Award=%d Applied=%d Progress=%d->%d/%d Unlocked=%d Toolkit=%s->%s" ),
            *Context, Roll.NaturalRoll, Roll.AttributeModifier, Roll.ProficiencyBonus,
            Roll.ModifierResolution.TotalModifier, Roll.TotalResult, Roll.DifficultyClass,
            PickLockDegreeName( Roll.DegreeOfSuccess.BaseDegree ), Final, Outcome.SuccessesToAdd,
            Outcome.GetAppliedSuccesses(), Outcome.PreviousSuccesses, State.GetCurrentSuccesses(),
            State.GetRequiredSuccesses(), int32( State.IsUnlocked() ), ToolkitBefore, ToolkitAfter );
        
        if( !bShowOnScreen )
            return;
        
        const FString Message =FString::Printf( TEXT( "%s | d20 %d | %d vs DC %d | %d/%d%s | Toolkit %s" ),
            Final, Roll.NaturalRoll, Roll.TotalResult, Roll.DifficultyClass, State.GetCurrentSuccesses(),
            State.GetRequiredSuccesses(), State.IsUnlocked() ? TEXT( " | OPEN" ) : TEXT( "" ), ToolkitAfter );
        ShowPickLockMessage( Message, Outcome.GetAppliedSuccesses() > 0 ? FColor::Green : FColor::Yellow ); 
    }// ReportPickLockOutcome
    
    void LogPickLockAttemptError( const TCHAR* Phase, const FString& Context, const FRPGPickLockError& Error, 
        bool bShowOnScreen )
    {
        using EAccess = ERPGPickLockAccessResult;
        FString Reason;
        bool bRejected = false;
        
        if( const auto* Access = Error.TryGet<EAccess>() )
        {
            Reason = LexToString( *Access );
            bRejected = *Access == EAccess::AlreadyUnlocked || *Access == EAccess::NotPickable || 
                *Access == EAccess::TooFar || *Access == EAccess::Obstructed;
        }
        else if( const auto* Action = Error.TryGet<ERPGPickLockActionError>() )
        {
            using EAction = ERPGPickLockActionError;
            Reason = LexToString( *Action );
            bRejected = *Action == ERPGPickLockActionError::InsufficientProficiency || 
                *Action == EAction::ToolkitBroken || *Action == EAction::ToolkitMissing;
        }
        else if( const auto* SkillError = Error.TryGet<FRPGSkillCheckError>() )
            Reason = LexToString( *SkillError );
        else
            Reason = TEXT( "UnknownPickLockError" );
        
        if( bRejected )
        {
            UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock %s rejected: %s, %s" ), Phase, *Reason, *Context );
        }
        else
        {
            UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock %s error: %s, %s" ), Phase, *Reason, *Context );
        }
        
        if( bShowOnScreen )
            ShowPickLockMessage( Reason, bRejected ? FColor::Yellow : FColor::Red );
    }// LogPickLockAttemptError
    
}

URPGPickLockAbility::URPGPickLockAbility( const FObjectInitializer& ObjectInitializer ) : Super( ObjectInitializer )
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
    bRetriggerInstancedAbility = false;
}// URPGPickLockAbility

bool URPGPickLockAbility::TryActivateForLock( ARPGCharacterBase& Performer, ARPGLock& Target )
{
    if( !IsValid( &Performer ) || Performer.IsActorBeingDestroyed() )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock command: InvalidPerformer" ) );
        return false;
    }

    if( !IsValid( &Target ) || Target.IsActorBeingDestroyed() )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock command: InvalidTarget, Pawn=%s" ),
            *GetNameSafe( &Performer ) );
        return false;
    }
    
    if( !Performer.HasAuthority() )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock: requires authority" ) );
        return false;
    }
    
    UAbilitySystemComponent* ASC = Performer.GetAbilitySystemComponent();    
    FGameplayAbilityActorInfo* ActorInfo = IsValid( ASC ) ? ASC->AbilityActorInfo.Get() : nullptr;
    
    if( !ActorInfo || ActorInfo->AbilitySystemComponent.Get() != ASC || ActorInfo->OwnerActor.Get() != &Performer ||
        ActorInfo->AvatarActor.Get() != &Performer )
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock: invalid ASC or ActorInfo on %s" ),
            *GetNameSafe( &Performer ) );
        return false;
    }
    
    const bool bShowOnScreen = Performer.IsPlayerControlled() && Performer.IsLocallyControlled();
    const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass( StaticClass() );
    
    if( !Spec || Spec->IsActive() )
    {
        const TCHAR* Reason = Spec ? TEXT( "Already active" ) : TEXT( "Not granted" );
        UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock: %s on %s" ),  Reason, *GetNameSafe( &Performer ) );
        if( bShowOnScreen )
            ShowPickLockMessage( FString::Printf( TEXT( "PickLock: %s " ), Reason ), FColor::Yellow );
        return false;
    }
    
    // При активации может измениться список, поэтому для однозначного определения используем Handle
    const FGameplayAbilitySpecHandle Handle = Spec->Handle;
    
    FGameplayEventData Event;
    Event.EventTag = RPGTags::Event_Interaction_PickLock;
    Event.Instigator = &Performer;
    Event.TargetData = UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor( &Target );
    
    const bool bActivated = ASC->TriggerAbilityFromGameplayEvent( Handle, ActorInfo, Event.EventTag, &Event, *ASC );
    if( !bActivated )
    {
        UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock: activation rejected by GAS" ) );
        if( bShowOnScreen )
            ShowPickLockMessage( FString::Printf( TEXT( "PickLock: activation rejected by GAS " ) ), FColor::Yellow );
    }
    
    return bActivated;
}// TryActivateForLock

void URPGPickLockAbility::ActivateAbility( const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData )
{
    check( ActorInfo );
    
    const bool bHasOutcome = IsActive() && RunAttempt( Handle, *ActorInfo, ActivationInfo, TriggerEventData );
    
    // В RunAttempt способность может быть завершена, поэтому повторно проверяем
    if( IsActive() )
    {
        EndAbility( Handle, ActorInfo, ActivationInfo, false, !bHasOutcome );
    }
    
}// ActivateAbility

bool URPGPickLockAbility::RunAttempt( FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo& ActorInfo,
    FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* Event )
{
    auto* Performer = Cast<ARPGCharacterBase>( ActorInfo.AvatarActor.Get() );
    if( !IsValid( Performer ) || Performer->IsActorBeingDestroyed() )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock activation: InvalidPerformer" ) );
        return false;
    }
    
    UAbilitySystemComponent* ASC = ActorInfo.AbilitySystemComponent.Get();
    if( !IsValid( ASC ) || Performer->GetAbilitySystemComponent() != ASC || ActorInfo.OwnerActor.Get() != Performer )
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock activation: inconsistent ActorInfo" ) );
        return false;
    }
    
    if( !Event || !Event->EventTag.MatchesTagExact( RPGTags::Event_Interaction_PickLock ) )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock activation: missing or wrong event" ) );
        return false;
    }
    
    if( Event->Instigator.Get() != Performer )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock activation: instigator mismatch" ) );
        return false;
    }
    
    if( Event->TargetData.Num() != 1 || !Event->TargetData.IsValid( 0 ) )
    {
        UE_LOG( LogRPGMechanicsSandbox, Warning, TEXT( "PickLock activation: invalid TargetData" ) );
        return false;
    }
    
    const TArray<AActor*> Actors = UAbilitySystemBlueprintLibrary::GetActorsFromTargetData( Event->TargetData, 0 );
    ARPGLock* Target = Actors.Num() == 1 ? Cast<ARPGLock>( Actors[0] ) : nullptr;
    
    const bool bShowOnScreen = Performer->IsPlayerControlled() && Performer->IsLocallyControlled();
    const FString Context = FString::Printf( TEXT( "Pawn = %s, Target = %s"), *GetNameSafe( Performer ), 
        *GetNameSafe( Target ) );
    const auto* Skill = Cast<URPGSkillDefinition>( GetSourceObject( Handle, &ActorInfo ) );
    const auto Prepared = FRPGPickLockAction::Prepare( Performer, Target, Skill );
    
    if( Prepared.HasError() )
    {
        LogPickLockAttemptError( TEXT( "Prepare" ), Context, Prepared.GetError(), bShowOnScreen );
        return false;
    }
    
    if( !IsActive() )
        return false;
    
    const TWeakObjectPtr<ARPGLock> WeakTarget( Target );
    if( !CommitAbility( Handle, &ActorInfo, ActivationInfo, nullptr ) )
    {
        UE_LOG( LogRPGMechanicsSandbox, Log, TEXT( "PickLock Commit rejected: %s" ), *Context );
        if( bShowOnScreen )
                ShowPickLockMessage( TEXT( "PickLock: Commit rejected" ), FColor::Yellow );
        return false;
    }
    
    if( !IsActive() )
        return false;
    
    // Commit может вызвать подписчиков,
    // которые изменят исполнителя или его ASC.
    if( !IsValid( ASC ) || !IsValid( Performer ) || Performer->IsActorBeingDestroyed() ||
        Performer->GetAbilitySystemComponent() != ASC || ActorInfo.AbilitySystemComponent.Get() != ASC ||
        ActorInfo.OwnerActor.Get() != Performer || ActorInfo.AvatarActor.Get() != Performer )
    {
        UE_LOG( LogRPGMechanicsSandbox, Error, TEXT( "PickLock ActorInfo changed after Commit: %s" ), *Context );
        return false;
    }
    
    IRPGRandomSource* RandomSource = nullptr;
#if WITH_DEV_AUTOMATION_TESTS
    RandomSource = TestRandomSource;
#endif
    
    const auto Result = FRPGPickLockAction::ResolveAndApply( Performer, WeakTarget.Get(), 
        Prepared.GetValue(), RandomSource );
    if( Result.HasError() )
    {
        LogPickLockAttemptError( TEXT( "ResolveAndApply" ), Context, Result.GetError(), bShowOnScreen );
        return false;
    }
    
    ReportPickLockOutcome( Context, Result.GetValue(), bShowOnScreen );
    return true;
}// RunAttempt

#if WITH_DEV_AUTOMATION_TESTS

bool URPGPickLockAbility::CommitCheck( FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
    FGameplayAbilityActivationInfo ActivationInfo, FGameplayTagContainer* OptionalRelevantTags )
{
    if( TestRandomSource )
    {
        ++TestCommitChecks;

        if( bRejectCommitForTest )
            return false;
    }

    return Super::CommitCheck( Handle, ActorInfo, ActivationInfo, OptionalRelevantTags );
}

#endif