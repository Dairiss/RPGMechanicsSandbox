#include "Rulesets/PF2e/Checks/CheckResolverTypes.h"

namespace PF2e
{
    const TCHAR* LexToString( ECheckResolveError Error )
    {
        using enum ECheckResolveError;

        switch( Error )
        {
            case InvalidProficiencyInput:
                return TEXT( "InvalidProficiencyInput" );
            case ModifierResolutionFailed:
                return TEXT( "ModifierResolutionFailed" );
            case DiceRollFailed:
                return TEXT( "DiceRollFailed" );
            case TotalOutOfRange:
                return TEXT( "TotalOutOfRange" );
            case DegreeResolutionFailed:
                return TEXT( "DegreeResolutionFailed" );
        }
        
        return TEXT( "UnknownCheckResolveError" );
    }// LexToString
}
