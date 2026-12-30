#include "Interactions/RPGPickLockTypes.h"


const TCHAR* LexToString( const ERPGPickLockActionError Error )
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
        case DifficultyClassChanged:
            return TEXT( "DifficultyClassChanged" );
        case ToolkitMissing:
            return TEXT( "ToolkitMissing" );
        case ToolkitBroken:
            return TEXT( "ToolkitBroken" );
        case InvalidToolkitState:
            return TEXT( "InvalidToolkitState" );
        case ToolkitApplicationFailed:
            return TEXT( "ToolkitApplicationFailed" );
    }
    return TEXT( "UnknownPickLockActionError" );
}// LexToString

const TCHAR* LexToString( const ERPGPickLockAccessResult Result )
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

    return TEXT( "UnknownPickLockAccessResult" );
}// LexToString