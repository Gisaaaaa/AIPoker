#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"

MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{
    EquityResult equity = equityCalculator.calculate(observation.holeCards, std::span<const Card>(observation.communityCards.data(), observation.communityCardCount));

    if (legalActions.callAmount > 0)
        return decideFacingBet(equity.getEquity(), observation, legalActions);

    return decideWithoutFacingBet(equity.getEquity(), observation, legalActions);
}



Action MonteCarloAI::decideFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions) {

    if (legalActions.canRaise && equity >= 0.7){
        return Action{ ActionType::Raise, calculateRaiseAmount(equity, observation.pot, legalActions) };
    }

    if (legalActions.canCall) {

        int effectivePot = PokerMath::calculateEffectivePot(observation.pot, observation.currentBet, observation.opponentCurrentBet, legalActions.callAmount);
        double callEV = PokerMath::calculateCallExpectedValue(equity, effectivePot, legalActions.callAmount);

        if (callEV >= 0)
            return Action{ ActionType::Call, legalActions.callAmount };
    }

    if(legalActions.canFold)
        return Action{ ActionType::Fold, 0 };

    throw std::logic_error("No supported legal action");
}


Action MonteCarloAI::decideWithoutFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions) {

    if (legalActions.canRaise && equity >= 0.7){
        return Action{ ActionType::Raise, calculateRaiseAmount(equity, observation.pot, legalActions) };
    }

    if (legalActions.canBet && equity >= 0.6) {
        return Action{ ActionType::Bet, calculateBetAmount(equity, observation.pot, legalActions) };
    }

    if (legalActions.canCheck)
        return Action{ ActionType::Check, 0 };

    throw std::logic_error("No supported legal action");
}



int MonteCarloAI::calculateBetAmount(double equity, int pot, const LegalActions& legalActions) {

    double amount = 0;

    if (equity < 0.75)
        amount = pot * 0.5;

    else if (equity < 0.9)
        amount = pot * 0.75;

    else
        amount = pot;

    amount = max(amount, legalActions.minBet);
    amount = min(amount, legalActions.maxBet);

    return amount;
}

int MonteCarloAI::calculateRaiseAmount(double equity, int pot, const LegalActions& legalActions) {

    double raisePercentage = 0;

    if (equity < 0.8)
        raisePercentage = 0.5;

    else if (equity < 0.9)
        raisePercentage = 0.75;

    else
        raisePercentage = 1;

    int potAfterCall = pot + legalActions.callAmount;
    int raiseAmount = legalActions.callAmount + potAfterCall * raisePercentage;

    raiseAmount = max(raiseAmount, legalActions.minRaise);
    raiseAmount = min(raiseAmount, legalActions.maxRaise);

    return raiseAmount;
}