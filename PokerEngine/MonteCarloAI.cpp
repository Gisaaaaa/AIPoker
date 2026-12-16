#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"

MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{

    if (legalActions.canCheck)
        return Action{ ActionType::Check, 0 };

    if (legalActions.canCall)
    {

        EquityResult equity = equityCalculator.calculate(observation.holeCards, std::span<const Card>(observation.communityCards.data(), observation.communityCardCount));

        double callEV = PokerMath::calculateCallExpectedValue(equity.getEquity(), observation.pot, legalActions.callAmount);

        if (callEV >= 0.0)
            return Action{ ActionType::Call, legalActions.callAmount };
    }

    if (legalActions.canFold)
        return Action{ ActionType::Fold, 0 };

    throw std::logic_error("No supported legal action");
}