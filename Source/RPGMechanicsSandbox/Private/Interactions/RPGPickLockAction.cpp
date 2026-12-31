#include "Interactions/RPGPickLockAction.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"
#include "Characters/RPGCharacterBase.h"

#include "Checks/RPGCheckModifierTypes.h"
#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Random/IRPGRandomSource.h"
#include "Data/RPGProficiencyTypes.h"
#include "Data/RPGCharacterStatsTypes.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Rulesets/PF2e/Checks/CheckTypes.h"

#include "Misc/Optional.h"
#include "Containers/Array.h"
#include "Templates/UnrealTemplate.h"

#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Engine/EngineTypes.h"

#include "Math/Vector.h"
#include "Math/UnrealMathUtility.h"

#include "CollisionQueryParams.h"
#include "UObject/UObjectGlobals.h"

namespace 
{
    FRPGPickLockError PickLockActionError( ERPGPickLockActionError Error )
    {
        return FRPGPickLockError( TInPlaceType<ERPGPickLockActionError>{},Error );
    }// PickLockActionError
    
    FRPGPickLockError PickLockCheckError( const FRPGSkillCheckError& Error )
    {
        return FRPGPickLockError( TInPlaceType<FRPGSkillCheckError>{},Error );
    }// PickLockCheckError
    
    FRPGPickLockError PickLockPreparationError( ERPGCheckPreparationError Error )
    {
        return PickLockCheckError( FRPGSkillCheckError( TInPlaceType<ERPGCheckPreparationError>{}, Error ) );
    }// PickLockPreparationError
    
    bool IsPickLockSkill( const URPGSkillDefinition& Skill )
    {
        return  Skill.ProficiencyTag.MatchesTagExact( RPGTags::Proficiency_Skill_Thievery ) &&
                Skill.CheckTag.MatchesTagExact( RPGTags::Check_Skill_Thievery ) && 
                Skill.DefaultAttribute == ERPGAttribute::Dexterity;
    }// IsPickLockSkill
    
    TOptional<int32> GetPickLockSuccesses( PF2e::EDegreeOfSuccess Degree )
    {
        using enum PF2e::EDegreeOfSuccess;
        switch( Degree )
        {
            case CriticalFailure:
            case Failure:
                return 0;
            case Success:
                return 1;
            case CriticalSuccess:
                return 2;
        }
        return {};
    }// GetPickLockSuccesses
    
    FRPGPickLockResult ApplyPickLockResult( ARPGCharacterBase* Performer,  ARPGLock* Target, 
        PF2e::FCheckResult CheckResult, const TArray<FRPGModifierSourceSnapshot>& ModifierSources )
    {
        using EAction = ERPGPickLockActionError;
        using EState = ERPGThievesToolkitState;
        const auto FinalDegree = CheckResult.DegreeOfSuccess.FinalDegree;
        const auto Successes = GetPickLockSuccesses( CheckResult.DegreeOfSuccess.FinalDegree );
        if( !Successes.IsSet() )
            return MakeError( PickLockActionError( EAction::InvalidDegree ) );
        
        // После Resolve уже состоялся бросок, поэтому нельзя автоматически повторять попытку
        if( !IsValid( Target ) || Target->IsActorBeingDestroyed() )
            return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
        
        const FRPGLockState* Before = Target->GetLockState();
        if( !Target->CanBePicked() || !Before || Before->IsUnlocked() )
            return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
        
        if( !IsValid( Performer ) || Performer->IsActorBeingDestroyed() )
            return MakeError( PickLockActionError( EAction::ToolkitApplicationFailed ) );
        
        const EState ToolkitBefore = Performer->GetThievesToolkitState();
        if( ToolkitBefore != EState::Ready )
            return MakeError( PickLockActionError( EAction::ToolkitApplicationFailed ) );
        
        const int32 Previous = Before->GetCurrentSuccesses();
        const int32 Award = Successes.GetValue();
        FRPGLockState StateAfter = *Before;
        EState ToolkitAfter = ToolkitBefore;
        
        if( FinalDegree == PF2e::EDegreeOfSuccess::CriticalFailure )
        {
            if( !Performer->TryBreakThievesToolkit() )
                return MakeError( PickLockActionError( EAction::ToolkitApplicationFailed ) );
            
            ToolkitAfter = EState::Broken;
        }
        else if( Award > 0 )
        {
            const auto Applied = Target->TryAddSuccessesAndGetState( Award );
            if( !Applied.IsSet() )
                return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
            
            StateAfter = Applied.GetValue();
        }
        
        return MakeValue(  FRPGPickLockOutcome{
                                .CheckResult = MoveTemp( CheckResult ),
                                .ModifierSources = ModifierSources,
                                .PreviousSuccesses = Previous,
                                .SuccessesToAdd = Award,
                                .StateAfter = StateAfter,
                                .ToolkitBefore = ToolkitBefore,
                                .ToolkitAfter = ToolkitAfter });
    }//ApplyPickLockResult
    
    TOptional<ERPGPickLockActionError> GetPickLockToolkitError( const ARPGCharacterBase& Performer )
    {
        using EState = ERPGThievesToolkitState;
        using EError = ERPGPickLockActionError;

        switch( Performer.GetThievesToolkitState() )
        {
            case EState::Ready:
                return {};
            case EState::Missing:
                return EError::ToolkitMissing;
            case EState::Broken:
                return EError::ToolkitBroken;
        }
        
        return EError::InvalidToolkitState;
    }// GetPickLockToolkitError
}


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

FRPGPickLockPrepareResult FRPGPickLockAction::Prepare( const ARPGCharacterBase* Performer, const ARPGLock* Target,
    const URPGSkillDefinition* Thievery )
{
    using EAction = ERPGPickLockActionError;
    using EAccess = ERPGPickLockAccessResult;
    using EPrepare = ERPGCheckPreparationError;
    
    const EAccess Access = CheckAccess( Performer, Target );
    if( Access != EAccess::Allowed )
        return MakeError( FRPGPickLockError( TInPlaceType<EAccess>{}, Access ) );
    
    if( !IsValid( Thievery ) )
        return MakeError( PickLockPreparationError( EPrepare::MissingSkillDefinition ) );
    
    if( !IsPickLockSkill( *Thievery ) )
        return MakeError( PickLockActionError( EAction::WrongSkillDefinition ) );
    
    const auto* Stats = Performer->GetCharacterStatsComponent();
    if( !IsValid( Stats ) )
        return MakeError( PickLockPreparationError( EPrepare::MissingCharacterStats ) );
    
    const auto Rank = Stats->TryGetProficiencyRank( Thievery->ProficiencyTag );
    if( !Rank.IsSet() )
        return MakeError( PickLockPreparationError( EPrepare::MissingOrInvalidProficiency ) );
    
    if( Rank.GetValue() == ERPGProficiencyRank::Untrained )
        return MakeError( PickLockActionError( EAction::InsufficientProficiency ) );
    
    const auto* Check = Performer->GetCheckComponent();
    if( !IsValid( Check ) )
        return MakeError( PickLockActionError( EAction::MissingCheckComponent ) );
    
    if( const auto ToolkitError = GetPickLockToolkitError( *Performer );
        ToolkitError.IsSet() )
        return MakeError( PickLockActionError( ToolkitError.GetValue() ) );
    
    auto Prepared = Check->PrepareSkillCheck( Thievery, Target->GetDifficultyClass() );
    if( Prepared.HasError() )
        return MakeError( PickLockPreparationError( Prepared.GetError() ) );
    
    return MakeValue( Prepared.StealValue() );
}// Prepare

FRPGPickLockResult FRPGPickLockAction::ResolveAndApply( ARPGCharacterBase* Performer, ARPGLock* Target,
    const FRPGPreparedSkillCheck& Prepared, IRPGRandomSource* RandomSource )
{
    using EAction = ERPGPickLockActionError;
    using EAccess = ERPGPickLockAccessResult;
    
    const auto& Request = Prepared.Request;    
    const EAccess Access = CheckAccess( Performer, Target );
    if( Access != EAccess::Allowed )
        return MakeError( FRPGPickLockError( TInPlaceType<EAccess>{}, Access ) );
    
    if( Target->GetDifficultyClass() != Request.DifficultyClass )
        return MakeError( PickLockActionError( EAction::DifficultyClassChanged ) );
    
    const auto* Check = Performer->GetCheckComponent();
    if( !IsValid( Check ) )
        return MakeError( PickLockActionError( EAction::MissingCheckComponent ) );
    
    if( const auto ToolkitError = GetPickLockToolkitError( *Performer );
        ToolkitError.IsSet() )
        return MakeError( PickLockActionError( ToolkitError.GetValue() ) );
    
    auto Resolved = RandomSource ? Check->ResolvePreparedCheck( Request, *RandomSource ) :
                                                     Check->ResolvePreparedCheck( Request ); 
    
    if( Resolved.HasError() )
        return MakeError( PickLockCheckError( Resolved.GetError() ) );
    
    return ApplyPickLockResult( Performer, Target, Resolved.StealValue(), Prepared.ModifierSources );
}// ResolveAndApply

#if WITH_DEV_AUTOMATION_TESTS

FRPGPickLockResult FRPGPickLockAction::Execute( ARPGCharacterBase* Performer, ARPGLock* Target,
    const URPGSkillDefinition* Thievery, IRPGRandomSource& RandomSource )
{
    const auto Prepared = Prepare( Performer, Target, Thievery );
    if( Prepared.HasError() )
        return MakeError( Prepared.GetError() );
    
    return ResolveAndApply( Performer, Target, Prepared.GetValue(), &RandomSource );
}// Execute with RandomSource

#endif