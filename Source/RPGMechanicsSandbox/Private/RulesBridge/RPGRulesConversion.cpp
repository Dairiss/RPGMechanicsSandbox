#include "RulesBridge/RPGRulesConversion.h"

#include "Checks/RPGCheckModifierTypes.h"

namespace RPGRulesConversion
{
    TOptional<PF2e::EProficiencyRank> TryToCore( ERPGProficiencyRank Rank )
    {
        using enum ERPGProficiencyRank;
        using ECoreRank = PF2e::EProficiencyRank;

        switch( Rank )
        {
            case Untrained:
                return ECoreRank::Untrained;
            case Trained:
                return ECoreRank::Trained;
            case Expert:
                return ECoreRank::Expert;
            case Master:
                return ECoreRank::Master;
            case Legendary:
                return ECoreRank::Legendary;
        }
        
        return {};
    }// TryToCore
    
    
    TOptional<PF2e::EModifierType> TryToCore( ERPGModifierType Type )
    {
        using ECoreType = PF2e::EModifierType;
        switch( Type )
        {
            case ERPGModifierType::Circumstance:
                return ECoreType::Circumstance;
            case ERPGModifierType::Item:
                return ECoreType::Item;
            case ERPGModifierType::Status:
                return ECoreType::Status;
            case ERPGModifierType::Untyped:
                return ECoreType::Untyped;
        }
        return {};
    }// TryToCore
}
