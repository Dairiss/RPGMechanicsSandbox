#include "RulesBridge/RPGRulesConversion.h"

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
}
