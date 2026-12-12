#include "RulesBridge/RPGRulesConversion.h"

namespace RPGRulesConversion
{
    TOptional<PF2e::EProficiencyRank> TryToCore( ERPGProficiencyRank Rank )
    {
        using enum ERPGProficiencyRank;
        using FCoreRank = PF2e::EProficiencyRank;

        switch( Rank )
        {
            case Untrained:
                return FCoreRank::Untrained;
            case Trained:
                return FCoreRank::Trained;
            case Expert:
                return FCoreRank::Expert;
            case Master:
                return FCoreRank::Master;
            case Legendary:
                return FCoreRank::Legendary;
        }
        
        return {};
    }// TryToCore
}
