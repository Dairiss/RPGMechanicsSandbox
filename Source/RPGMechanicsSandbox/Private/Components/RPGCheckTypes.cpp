#include "Components/RPGCheckTypes.h"

const TCHAR* LexToString( ERPGCheckPreparationError Error )
{
    using enum ERPGCheckPreparationError;
    switch( Error )
    {
        case MissingSkillDefinition:
            return TEXT( "MissingSkillDefinition" );
        case InvalidSkillDefinition:
            return TEXT( "InvalidSkillDefinition" );
        case MissingCharacterStats:
            return TEXT( "MissingCharacterStats" );
        case InvalidAttribute:
            return TEXT( "InvalidAttribute" );
        case MissingOrInvalidProficiency:
            return TEXT( "MissingOrInvalidProficiency" );
        case InvalidProficiencyMapping:
            return TEXT( "InvalidProficiencyMapping" );
        case MissingAbilitySystemComponent:
            return TEXT( "MissingAbilitySystemComponent" );
        case ModifierCollectionFailed:
            return TEXT( "ModifierCollectionFailed" );
    }

    return TEXT( "UnknownCheckPreparationError" );
}// LexToString

const TCHAR* LexToString( ERPGCheckRuntimeError Error )
{
    using enum ERPGCheckRuntimeError;
    switch( Error )
    {
        case MissingWorld:
            return TEXT( "MissingWorld" );
        case MissingGameInstance:
            return TEXT( "MissingGameInstance" );
        case MissingRandomSubsystem:
            return TEXT( "MissingRandomSubsystem" );
        case MissingRandomSource:
            return TEXT( "MissingRandomSource" );
    }

    return TEXT( "UnknownCheckRuntimeError" );
}// LexToString

FString LexToString( const FRPGSkillCheckError& Error )
{
    if( const auto* PreparationError = Error.TryGet<ERPGCheckPreparationError>() )    
        return FString::Printf( TEXT( "Preparation: %s" ), LexToString( *PreparationError ) );    

    if( const auto* RuntimeError = Error.TryGet<ERPGCheckRuntimeError>() )    
        return FString::Printf( TEXT( "Runtime: %s" ), LexToString( *RuntimeError ) );
    
    if( const auto* ResolveError = Error.TryGet<PF2e::ECheckResolveError>() )
        return FString::Printf( TEXT( "Core: %s" ), PF2e::LexToString( *ResolveError ) );    

    return TEXT( "UnknownSkillCheckError" );
}// LexToString
