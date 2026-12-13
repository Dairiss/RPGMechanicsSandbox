#include "Components/RPGCheckComponent.h"

#include "Subsystems/RPGRandomSubsystem.h"
#include "Data/Skills/RPGSkillDefinition.h"
#include "RulesBridge/RPGRulesConversion.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Rulesets/PF2e/Checks/CheckResolver.h"

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"



URPGCheckComponent::URPGCheckComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}// URPGCheckComponent

FRPGPrepareCheckResult URPGCheckComponent::PrepareSkillCheck( const URPGSkillDefinition* SkillDefinition,
    int32 DifficultyClass ) const
{
    using EError = ERPGCheckPreparationError;
    
    if(!IsValid( SkillDefinition ) )
        return MakeError( EError::MissingSkillDefinition );
    
    if( !SkillDefinition->ProficiencyTag.IsValid() ||
        !SkillDefinition->CheckTag.IsValid() )
        return MakeError( EError::InvalidSkillDefinition );
    
    const AActor* Owner = GetOwner();
    
    if( !IsValid( Owner ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto* Stats = Owner->FindComponentByClass<URPGCharacterStatsComponent>();
    
    if( !IsValid( Stats ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto AttributeModifier = Stats->TryGetAttributeModifier( SkillDefinition->DefaultAttribute );
    
    if( !AttributeModifier.IsSet() )
        return MakeError( EError::InvalidAttribute );
    
    const auto ProficiencyRank = Stats->TryGetProficiencyRank( SkillDefinition->ProficiencyTag );
    
    if( !ProficiencyRank.IsSet() )
        return MakeError( EError::MissingOrInvalidProficiency );
    
    const auto CoreRank = RPGRulesConversion::TryToCore( ProficiencyRank.GetValue() );
    
    if( !CoreRank.IsSet() )
        return MakeError( EError::InvalidProficiencyMapping );
    
    PF2e::FCheckRequest Request
    {
        .CharacterLevel = Stats->GetCharacterLevel(),
        .AttributeModifier = AttributeModifier.GetValue(),
        .ProficiencyRank = CoreRank.GetValue(),
        .DifficultyClass = DifficultyClass,
        .Modifiers = {}
    };
    
    return MakeValue( MoveTemp( Request ) );
}//PrepareSkillCheck


FRPGSkillCheckResult URPGCheckComponent::ResolvePreparedCheck( const PF2e::FCheckRequest& Request ) const
{
    using EError = ERPGCheckRuntimeError;
    
    const UWorld* World = GetWorld();
    
    if( !World )
        return MakeError( FRPGSkillCheckError(TInPlaceType<EError>{}, EError::MissingWorld ) );
    
    const UGameInstance* GameInstance = World->GetGameInstance();
    
    if( !GameInstance )
        return MakeError( FRPGSkillCheckError( TInPlaceType<EError>{}, EError::MissingGameInstance ) );
    
    const auto* RandomSubsystem = GameInstance->GetSubsystem<URPGRandomSubsystem>();
    
    if( !RandomSubsystem )
        return MakeError( FRPGSkillCheckError( TInPlaceType<EError>{}, EError::MissingRandomSubsystem ) );
    
    IRPGRandomSource* RandomSource = RandomSubsystem->GetRandomSource();
    
    if( !RandomSource )
        return MakeError( FRPGSkillCheckError( TInPlaceType<EError>{}, EError::MissingRandomSource ) );
    
    return ResolvePreparedCheck( Request, *RandomSource );  
}// ResolvePreparedCheck

FRPGSkillCheckResult URPGCheckComponent::ResolvePreparedCheck( const PF2e::FCheckRequest& Request,
    IRPGRandomSource& RandomSource ) const
{
    auto Result = PF2e::FCheckResolver::Resolve( Request, RandomSource );
    
    if( Result.HasError() )
        return MakeError( FRPGSkillCheckError( TInPlaceType<PF2e::ECheckResolveError>{}, Result.GetError() ) );    
    
    return MakeValue( Result.StealValue() );
}// ResolverPreparedCheck

FRPGSkillCheckResult URPGCheckComponent::ResolveSkillCheck( const URPGSkillDefinition* SkillDefinition,
    int32 DifficultyClass ) const
{
    const auto PreparedCheck = PrepareSkillCheck( SkillDefinition, DifficultyClass );
    
    if( PreparedCheck.HasError() )
        return MakeError( FRPGSkillCheckError( TInPlaceType<ERPGCheckPreparationError>{}, PreparedCheck.GetError()) );
    
    return ResolvePreparedCheck( PreparedCheck.GetValue() );
}// ResolveSkillCheck



