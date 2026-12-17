#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"
#include <limits>

MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{
    EquityResult equityResult = equityCalculator.calculate(observation.holeCards, std::span<const Card>(observation.communityCards.data(), observation.communityCardCount));
    double equity = equityResult.getEquity();

    Action bestAction = Action{};
    double bestEV = -std::numeric_limits<double>::infinity();
    

    if (legalActions.canCheck) {
        double checkEV = PokerMath::calculateCheckExpectedValue(equity, observation.pot);
        if (checkEV > bestEV) {
            bestAction = Action{ ActionType::Check, 0 };
            bestEV = checkEV;
        }
    }

    if (legalActions.canFold) {
        if (0 > bestEV) {
            bestAction = Action{ ActionType::Fold, 0 };
            bestEV = 0;
        }
    }

    if (legalActions.canCall) {
        int effectivePot = PokerMath::calculateEffectivePot(observation.pot, observation.currentBet, observation.opponentCurrentBet, legalActions.callAmount);
        double callEV = PokerMath::calculateCallExpectedValue(equity, effectivePot, legalActions.callAmount);
        if (callEV > bestEV) {
            bestAction = Action{ ActionType::Call, legalActions.callAmount };
            bestEV = callEV;
        }
    }

    if (legalActions.canBet) {
        int betAmount = calculateBetAmount(equity, observation.pot, legalActions);
        double foldProbability = estimateFoldProbabillity(observation, betAmount, 0);
        double betEV = PokerMath::calculateBetExpectedValue(equity, foldProbability, observation.pot, min(betAmount, observation.opponentChips));
        if (betEV > bestEV) {
            bestAction = Action{ ActionType::Bet, betAmount };
            bestEV = betEV;
        }
    }

    if (legalActions.canRaise) {
        int raiseAmount = calculateRaiseAmount(equity, observation.pot, legalActions);
        int effectiveRaiseAmount = legalActions.callAmount + min(raiseAmount - legalActions.callAmount, observation.opponentChips);
        double foldProbability = estimateFoldProbabillity(observation, raiseAmount, legalActions.callAmount);
        double raiseEV = PokerMath::calculateRaiseExpectedValue(equity, foldProbability, observation.pot, effectiveRaiseAmount, legalActions.callAmount);
        if (raiseEV > bestEV) {
            bestAction = Action{ ActionType::Raise, raiseAmount };
            bestEV = raiseEV;
        }
    }

    if (bestEV == -std::numeric_limits<double>::infinity())
        throw std::logic_error("There are no legal action");
    
    return bestAction;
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



double MonteCarloAI::estimateFoldProbabillity(const PlayerObservation& observation, int amount, int currentCall) {

    if (observation.opponentChips == 0)
        return 0.0;

    int newBet = observation.currentBet + amount;

    int opponentCall = newBet - observation.opponentCurrentBet;
    opponentCall = max(0, opponentCall);
    opponentCall = min(opponentCall, observation.opponentChips);

    if (opponentCall == 0)
        return 0.0;

    int effectiveAmount = currentCall + opponentCall;

    int newPot = observation.pot + effectiveAmount;

    double opponentPotOdds = PokerMath::calculatePotOdds(newPot, opponentCall);

    double estimatedFoldProbability = 0.1 + 0.8 * opponentPotOdds;

    return estimatedFoldProbability;
}