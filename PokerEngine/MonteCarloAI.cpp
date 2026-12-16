#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"

MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{
    EquityResult equity = equityCalculator.calculate(observation.holeCards, std::span<const Card>(observation.communityCards.data(), observation.communityCardCount));

    if (legalActions.callAmount > 0)
        return decideFacingBet(equity.getEquity(), observation.pot, legalActions);

    return decideWithoutFacingBet(equity.getEquity(), observation.pot, legalActions);
}



Action MonteCarloAI::decideFacingBet(double equity, int pot, const LegalActions& legalActions) {
    if (legalActions.canCall) {
        double callEV = PokerMath::calculateCallExpectedValue(equity, pot, legalActions.callAmount);

        if (callEV >= 0)
            return Action{ ActionType::Call, legalActions.callAmount };
    }

    if(legalActions.canFold)
        return Action{ ActionType::Fold, 0 };

    throw std::logic_error("No supported legal action");
}


Action MonteCarloAI::decideWithoutFacingBet(double equity, int pot, const LegalActions& legalActions) {

    if (legalActions.canBet && equity >= 0.6) {
        if (equity < 0.6)
            return Action{ ActionType::Check, 0 };

        if (equity < 0.75)
            return (Action{ ActionType::Bet, getLegalBetAmount(pot * 0.5, legalActions.maxBet, legalActions.minBet) });

        if(equity < 0.9)
            return (Action{ ActionType::Bet, getLegalBetAmount(pot * 0.75, legalActions.maxBet, legalActions.minBet) });

        return (Action{ ActionType::Bet, getLegalBetAmount(pot, legalActions.maxBet, legalActions.minBet) });
    }

    if (legalActions.canCheck)
        return Action{ ActionType::Check, 0 };

    throw std::logic_error("No supported legal action");
}



int MonteCarloAI::getLegalBetAmount(int amount, int maxBet, int minBet) {
    amount = max(amount, minBet);
    amount = min(amount, maxBet);
    return amount;
}