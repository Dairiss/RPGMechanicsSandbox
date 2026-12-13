#include "Data/RPGCharacterStatsTypes.h"


TOptional<int32> FRPGAttributeModifiers::TryGetModifier( ERPGAttribute Attribute ) const
{
    using enum ERPGAttribute;

    switch( Attribute )
    {
        case Strength:
            return this->Strength;
        case Dexterity:
            return this->Dexterity;
        case Constitution:
            return this->Constitution;
        case Intelligence:
            return this->Intelligence;
        case Wisdom:
            return this->Wisdom;
        case Charisma:
            return this->Charisma;
        default:
            return {};
    }    
}// TryGetModifier
