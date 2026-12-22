#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"
#include <limits>
#include <span>


MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations), opponentModeling(), lastProccesedActionIndex(0), opponentHandRange(), lastHandNumber(0), lastRangeProcessedActionIndex(0) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{
    updateOpponentModeling(observation);
    updateOpponentHandRange(observation);

    WeightedEquityResult equityResult = equityCalculator.calculate(observation.holeCards, std::span<const Card>(observation.communityCards.data(), observation.communityCardCount), opponentHandRange);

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
        MonteCarloAI::ActionValue value = findBestBet(equity, observation, legalActions);

        if (value.expectedValue > bestEV) {
            bestAction = value.action;
            bestEV = value.expectedValue;
        }
    }

    if (legalActions.canRaise) {
        MonteCarloAI::ActionValue value = findBestRaise(equity, observation, legalActions);

        if (value.expectedValue > bestEV) {
            bestAction =value.action;
            bestEV = value.expectedValue;
        }
    }

    if (bestEV == -std::numeric_limits<double>::infinity())
        throw std::logic_error("There are no legal action");
    
    return bestAction;
}


MonteCarloAI::ActionValue MonteCarloAI::findBestBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions) {

    ActionValue result{};
    result.expectedValue = -std::numeric_limits<double>::infinity();

    int searchMax = max(legalActions.minBet, min(legalActions.maxBet, observation.opponentChips));


    for (int amount = legalActions.minBet; amount <= searchMax; amount++) {
        int effectiveAmount = min(amount, observation.opponentChips);
        double foldProbability = estimateFoldProbabillity(observation, amount, 0);
        double expectedValue = PokerMath::calculateBetExpectedValue(equity, foldProbability, observation.pot, effectiveAmount);

        if (expectedValue > result.expectedValue) {
            result.action = Action{ ActionType::Bet, amount };
            result.expectedValue = expectedValue;
        }
    }

    return result;
}


MonteCarloAI::ActionValue MonteCarloAI::findBestRaise(double equity, const PlayerObservation& observation, const LegalActions& legalActions) {
    ActionValue result{};
    result.expectedValue = -std::numeric_limits<double>::infinity();

    int searchMax = max(legalActions.minRaise, min(legalActions.maxRaise, legalActions.callAmount + observation.opponentChips));

    for (int amount = legalActions.minRaise; amount <= searchMax; amount++) {
        int effectiveAmount = legalActions.callAmount + min(amount - legalActions.callAmount, observation.opponentChips);
        double foldProbability = estimateFoldProbabillity(observation, amount, legalActions.callAmount);
        double expectedValue = PokerMath::calculateRaiseExpectedValue(equity, foldProbability, observation.pot, effectiveAmount, legalActions.callAmount);

        if (expectedValue > result.expectedValue) {
            result.action = Action{ ActionType::Raise, amount };
            result.expectedValue = expectedValue;
        }
    }

    return result;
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

    double priorProbability = 0.1 + 0.8 * opponentPotOdds;

    double estimatedFoldProbability = opponentModeling.estimateFoldProbability(priorProbability, observation.stage, opponentPotOdds);;

    return estimatedFoldProbability;
}


void MonteCarloAI::updateOpponentModeling(const PlayerObservation& observation) {
    for (lastRangeProcessedActionIndex; lastProccesedActionIndex < observation.actionHistory.size(); lastProccesedActionIndex++) {

        const ActionRecord& record = observation.actionHistory[lastProccesedActionIndex];

        if(record.playerIndex != observation.playerIndex)
            opponentModeling.recordAction(record);
    }
}


void MonteCarloAI::updateOpponentHandRange(const PlayerObservation& observation) {

    if (observation.handNumber != lastHandNumber) {
        opponentHandRange.reset();
        lastHandNumber = observation.handNumber;
    }

    opponentHandRange.removeKnownCards(observation.holeCards);
    opponentHandRange.removeKnownCards(std::span<const Card>(observation.communityCards.data(), observation.communityCardCount));

    for (lastRangeProcessedActionIndex; lastRangeProcessedActionIndex < observation.actionHistory.size(); lastRangeProcessedActionIndex++) {
        const ActionRecord& record = observation.actionHistory[lastRangeProcessedActionIndex];

        if (record.handNumber != observation.handNumber)
            continue;

        if (record.playerIndex == observation.playerIndex)
            continue;

        int cardCount;
        switch (record.stage)
        {
        case GameStage::Preflop:
            cardCount = 0;
            break;
        case GameStage::Flop:
            cardCount = 3;
            break;
        case GameStage::Turn:
            cardCount = 4;
            break;
        case GameStage::River:
            cardCount = 5;
            break;
        default:
            throw std::logic_error("Invalid stage");
        }

        if (cardCount > observation.communityCardCount)
            throw std::logic_error("Invalid community card count");

        std::span<const Card> communityCards(observation.communityCards.data(), cardCount);
        opponentHandRange.updateWeights(record, communityCards, handStrengthEstimator);

    }
}


void MonteCarloAI::reset() {
    opponentModeling.reset();
    lastProccesedActionIndex = 0;

    opponentHandRange.reset();
    lastHandNumber = 0;
}