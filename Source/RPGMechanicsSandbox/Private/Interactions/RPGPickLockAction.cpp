#include "Interactions/RPGPickLockAction.h"

#include "Interactions/RPGLock.h"
#include "Interactions/RPGLockState.h"
#include "Characters/RPGCharacterBase.h"

#include "Components/RPGCheckComponent.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Data/RPGProficiencyTypes.h"
#include "Data/RPGCharacterStatsTypes.h"
#include "Data/Skills/RPGSkillDefinition.h"

#include "GameplayTags/RPGGameplayTags.h"
#include "Rulesets/PF2e/Checks/CheckTypes.h"

#include "Misc/Optional.h"
#include "Templates/UnrealTemplate.h"

#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Engine/EngineTypes.h"

#include "Math/Vector.h"
#include "Math/UnrealMathUtility.h"

#include "CollisionQueryParams.h"
#include "UObject/UObjectGlobals.h"

const TCHAR* LexToString( ERPGPickLockActionError Error )
{
    using enum ERPGPickLockActionError;
    switch( Error )
    {
        case WrongSkillDefinition:     
            return TEXT( "WrongSkillDefinition" );
        case InsufficientProficiency:  
            return TEXT( "InsufficientProficiency" );
        case MissingCheckComponent:    
            return TEXT( "MissingCheckComponent" );
        case InvalidDegree:            
            return TEXT( "InvalidDegree" );
        case ProgressApplicationFailed: 
            return TEXT( "ProgressApplicationFailed" );
    }
    return TEXT( "UnknownPickLockActionError" );
}// LexToString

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
    
    FRPGPickLockResult ApplyPickLockResult( ARPGLock* Target, PF2e::FCheckResult CheckResult )
    {
        using EAction = ERPGPickLockActionError;
        const auto Successes = GetPickLockSuccesses( CheckResult.DegreeOfSuccess.FinalDegree );
        if( !Successes.IsSet() )
            return MakeError( PickLockActionError( EAction::InvalidDegree ) );
        
        // После Resolve уже состоялся броско, поэтому нельзя автоматически повторять попытку
        if( !IsValid( Target ) || Target->IsActorBeingDestroyed() )
            return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
        
        const FRPGLockState* Before = Target->GetLockState();
        if( !Target->CanBePicked() || !Before || Before->IsUnlocked() )
            return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
        
        const int32 Previous = Before->GetCurrentSuccesses();
        const int32 Award = Successes.GetValue();
        
        // При 0 ничего не должно изменяться
        const TOptional<FRPGLockState> After = Award == 0 ? TOptional<FRPGLockState>{ *Before } :
                                                            Target->TryAddSuccessesAndGetState( Award );
        
        if( !After.IsSet() )
            return MakeError( PickLockActionError( EAction::ProgressApplicationFailed ) );
        
        return MakeValue(  FRPGPickLockOutcome{ MoveTemp( CheckResult ), Previous, Award, 
            After.GetValue() } );
    }//ApplyPickLockResult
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

const TCHAR* FRPGPickLockAction::GetAccessResultName( ERPGPickLockAccessResult Result )
{
    switch( Result )
    {
        case ERPGPickLockAccessResult::Allowed:
            return TEXT( "Allowed" );
        case ERPGPickLockAccessResult::InvalidPerformer:
            return TEXT( "InvalidPerformer" );
        case ERPGPickLockAccessResult::InvalidTarget:
            return TEXT( "InvalidTarget" );
        case ERPGPickLockAccessResult::InvalidWorld:
            return TEXT( "InvalidWorld" );
        case ERPGPickLockAccessResult::InvalidLockState:
            return TEXT( "InvalidLockState" );
        case ERPGPickLockAccessResult::InvalidInteractionPoint:
            return TEXT( "InvalidInteractionPoint" );
        case ERPGPickLockAccessResult::InvalidPerformerLocation:
            return TEXT( "InvalidPerformerLocation" );
        case ERPGPickLockAccessResult::InvalidInteractionLocation:
            return TEXT( "InvalidInteractionLocation" );
        case ERPGPickLockAccessResult::AlreadyUnlocked:
            return TEXT( "AlreadyUnlocked" );
        case ERPGPickLockAccessResult::NotPickable:
            return TEXT( "NotPickable" );
        case ERPGPickLockAccessResult::TooFar:
            return TEXT( "TooFar" );
        case ERPGPickLockAccessResult::Obstructed:
            return TEXT( "Obstructed" );
    }

    return TEXT( "Unknown" );
}// GetAccessResultName

FRPGPickLockResult FRPGPickLockAction::Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
    const URPGSkillDefinition* Thievery )
{
    return ExecuteInternal( Performer, Target, Thievery, nullptr );
}// Execute

FRPGPickLockResult FRPGPickLockAction::Execute( const ARPGCharacterBase* Performer, ARPGLock* Target,
    const URPGSkillDefinition* Thievery, IRPGRandomSource& RandomSource )
{
    return ExecuteInternal( Performer, Target, Thievery, &RandomSource );
}// Execute with RandomSource

FRPGPickLockResult FRPGPickLockAction::ExecuteInternal( const ARPGCharacterBase* Performer, ARPGLock* Target,
    const URPGSkillDefinition* Thievery, IRPGRandomSource* RandomSource )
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
    
    const auto Prepared = Check->PrepareSkillCheck( Thievery, Target->GetDifficultyClass() );
    if( Prepared.HasError() )
        return MakeError( PickLockPreparationError( Prepared.GetError() ) );
    
    const auto& Request = Prepared.GetValue();
    auto Resolved = RandomSource ? Check->ResolvePreparedCheck( Request, *RandomSource ) : 
                                                     Check->ResolvePreparedCheck( Request );
    
    if( Resolved.HasError() )
        return MakeError( PickLockCheckError( Resolved.GetError() ) );
    
    return ApplyPickLockResult( Target, Resolved.StealValue() );
}// ExecuteInternal