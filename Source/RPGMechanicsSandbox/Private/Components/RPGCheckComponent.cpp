#include "Components/RPGCheckComponent.h"

#include "Checks/RPGCheckContext.h"
#include "Subsystems/RPGRandomSubsystem.h"
#include "RulesBridge/RPGRulesConversion.h"
#include "Components/RPGCharacterStatsComponent.h"

#include "Rulesets/PF2e/Checks/CheckResolver.h"

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#include "Templates/UnrealTemplate.h"

#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"

#include "Logging/RPGLogCategories.h"
#include "GAS/RPGGASModifierCollector.h"


namespace 
{
    using FOwnerModifierCollectionResult = TValueOrError<FRPGCollectedCheckModifiers, ERPGCheckPreparationError>;
    
    FOwnerModifierCollectionResult CollectOwnerModifiers( const AActor& Owner, const FRPGCheckContext& Context )
    {
        using EError = ERPGCheckPreparationError;
        
        if( !Owner.GetClass()->ImplementsInterface( UAbilitySystemInterface::StaticClass() ) )
            return MakeValue( FRPGCollectedCheckModifiers{} );
        
        const auto* ASC = UAbilitySystemGlobals::
                                        GetAbilitySystemComponentFromActor( &Owner, false );
        
        if( !IsValid( ASC ) )
            return MakeError( EError::MissingAbilitySystemComponent );
        
        auto Collected = RPGChecks::CollectGASModifiers( *ASC, Context );
        if( Collected.HasError() )
        {
            const auto& Error = Collected.GetError();
            
            UE_LOG( LogRPGChecks, Warning, TEXT( "Modifier collection failed. "
                       "Effect: %s. Rule index: %d. Error: %s" ),
                 *Error.EffectName, Error.Failure.RuleIndex, RPGChecks::LexToString( Error.Failure.Error ) );
            
            return MakeError( EError::ModifierCollectionFailed );
        }
        
        return MakeValue( Collected.StealValue() );
    }// CollectOwnerModifiers
}


URPGCheckComponent::URPGCheckComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}// URPGCheckComponent

FRPGPrepareCheckResult URPGCheckComponent::PrepareSkillCheck( const URPGSkillDefinition* SkillDefinition,
    int32 DifficultyClass ) const
{
    using EError = ERPGCheckPreparationError;
    
    const auto ContextResult = RPGChecks::BuildSkillCheckContext( SkillDefinition );    
    if( ContextResult.HasError() )
        return MakeError( ContextResult.GetError() );
    
    const auto& Context = ContextResult.GetValue();
    
    const AActor* Owner = GetOwner();    
    if( !IsValid( Owner ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto* Stats = Owner->FindComponentByClass<URPGCharacterStatsComponent>();    
    if( !IsValid( Stats ) )
        return MakeError( EError::MissingCharacterStats );
    
    const auto AttributeModifier = Stats->TryGetAttributeModifier( Context.Attribute );    
    if( !AttributeModifier.IsSet() )
        return MakeError( EError::InvalidAttribute );
    
    const auto ProficiencyRank = Stats->TryGetProficiencyRank( Context.ProficiencyTag );    
    if( !ProficiencyRank.IsSet() )
        return MakeError( EError::MissingOrInvalidProficiency );
    
    const auto CoreRank = RPGRulesConversion::TryToCore( ProficiencyRank.GetValue() );    
    if( !CoreRank.IsSet() )
        return MakeError( EError::InvalidProficiencyMapping );
    
    auto ModifiersResult = CollectOwnerModifiers( *Owner, Context );
    if( ModifiersResult.HasError() )
        return MakeError( ModifiersResult.GetError() );
    
    auto Collected = ModifiersResult.StealValue();
    
    FRPGPreparedSkillCheck Prepared
    {
        .Request = 
            {
                .CharacterLevel = Stats->GetCharacterLevel(),
                .AttributeModifier = AttributeModifier.GetValue(),
                .ProficiencyRank = CoreRank.GetValue(),
                .DifficultyClass = DifficultyClass,
                .Modifiers = MoveTemp( Collected.Modifiers )
            },
        .ModifierSources = MoveTemp( Collected.Sources )
    };
    
    return MakeValue( MoveTemp( Prepared ) );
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
    
    return ResolvePreparedCheck( PreparedCheck.GetValue().Request );
}// ResolveSkillCheck



