#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"
#include <limits>
#include <span>
#include <algorithm>
#include <cmath>
#include <stdexcept>


MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations), opponentModeling(), lastProccesedActionIndex(0), opponentHandRange(), lastHandNumber(0), lastRangeProcessedActionIndex(0) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions)
{
    updateOpponentModeling(observation);
    updateOpponentHandRange(observation);


    std::span<const Card> communityCards(observation.communityCards.data(), observation.communityCardCount);


    EquityProfile profile = equityCalculator.calculateProfile(observation.holeCards, communityCards, opponentHandRange);

    double equity = profile.getEquity();


    Action bestAction{};

    double bestEV = -std::numeric_limits<double>::infinity();


    if (legalActions.canCheck) {

        double checkEV = PokerMath::calculateCheckExpectedValue(equity, observation.pot);

        if (checkEV > bestEV) {
            bestAction = Action{ ActionType::Check, 0 };
            bestEV = checkEV;
        }
    }


    if (legalActions.canFold) {

        if (0.0 > bestEV) {
            bestAction = Action{ ActionType::Fold, 0 };
            bestEV = 0.0;
        }
    }



    if (legalActions.canCall) {

        int effectivePot = PokerMath::calculateEffectivePot(observation.pot, observation.currentBet, observation.opponentCurrentBet, legalActions.callAmount);

        double callEV = PokerMath::calculateCallExpectedValue(equity, effectivePot, legalActions.callAmount);

        if (callEV > bestEV) {

            bestAction = Action{ActionType::Call, legalActions.callAmount};

            bestEV = callEV;
        }
    }



    if (legalActions.canBet || legalActions.canRaise) {

        const std::array<double, 1326>& strengths = opponentHandRange.getStrengths(communityCards, handStrengthEstimator);

        std::array<double, 1326> foldFactors{};

        for (std::size_t i = 0; i < foldFactors.size(); i++)
        {
            if (profile.weights[i] > 0.0) {

                foldFactors[i] = std::exp(strengths[i] / foldStrengthScale);
            }
        }


        if (legalActions.canBet) {

            ActionValue value = findBestBet(equity, profile, foldFactors, observation, legalActions);

            if (value.expectedValue > bestEV) {
                bestAction = value.action;
                bestEV = value.expectedValue;
            }
        }


        if (legalActions.canRaise) {

            ActionValue value = findBestRaise(equity, profile, foldFactors, observation, legalActions);

            if (value.expectedValue > bestEV) {
                bestAction = value.action;
                bestEV = value.expectedValue;
            }
        }
    }


    if (bestEV == -std::numeric_limits<double>::infinity()) {
        throw std::logic_error("There are no legal actions");
    }

    return bestAction;
}


MonteCarloAI::ActionValue MonteCarloAI::findBestBet(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, const LegalActions& legalActions) {
    ActionValue result{};

    result.expectedValue = -std::numeric_limits<double>::infinity();

    int searchMax = (std::max)(legalActions.minBet, (std::min)(legalActions.maxBet, observation.opponentChips));

    for (int amount = legalActions.minBet; amount <= searchMax; amount++)
    {
        double expectedValue = calculateAggressiveExpectedValue(equity, profile, foldFactors, observation, amount, 0);

        int effectiveBet = (std::min)(amount, observation.opponentChips);
        expectedValue -= aggressionPenalty * effectiveBet;

        if (expectedValue > result.expectedValue) {

            result.action = Action{ActionType::Bet, amount};

            result.expectedValue = expectedValue;
        }
    }

    return result;
}


MonteCarloAI::ActionValue MonteCarloAI::findBestRaise(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, const LegalActions& legalActions) {
    ActionValue result{};

    result.expectedValue = -std::numeric_limits<double>::infinity();

    int searchMax = (std::max)(legalActions.minRaise, (std::min)(legalActions.maxRaise, legalActions.callAmount + observation.opponentChips));

    for (int amount = legalActions.minRaise; amount <= searchMax; amount++)
    {
        double expectedValue = calculateAggressiveExpectedValue(equity, profile, foldFactors, observation, amount, legalActions.callAmount);

        int effectiveRaise = (std::min)(amount - legalActions.callAmount, observation.opponentChips);
        expectedValue -= aggressionPenalty * effectiveRaise;

        if (expectedValue > result.expectedValue) {

            result.action = Action{ActionType::Raise, amount};

            result.expectedValue = expectedValue;
        }
    }

    return result;
}


double MonteCarloAI::calculateAggressiveExpectedValue(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, int amount, int currentCall) {

    int newBet = observation.currentBet + amount;

    int opponentCall = newBet - observation.opponentCurrentBet;

    opponentCall = (std::max)(0, opponentCall);

    opponentCall = (std::min)(opponentCall, observation.opponentChips);

    int effectiveAmount = currentCall + opponentCall;


    if (opponentCall == 0) {
        return PokerMath::calculateRaiseExpectedValue(equity, 0.0, observation.pot, effectiveAmount, currentCall);
    }


    int newPot = observation.pot + effectiveAmount;

    double opponentPotOdds = PokerMath::calculatePotOdds(newPot, opponentCall);



    double priorProbability = 0.1 + 0.8 * opponentPotOdds;

    double foldProbability =opponentModeling.estimateFoldProbability(priorProbability, observation.stage, opponentPotOdds);

    foldProbability = std::clamp(foldProbability, 0.0, 1.0);


    if (foldProbability >= 1.0)
        return observation.pot;

    if (foldProbability <= 0.0) {
        return PokerMath::calculateRaiseExpectedValue(equity, 0.0, observation.pot, effectiveAmount, currentCall);
    }



    double oddsFactor = std::exp(-opponentPotOdds / foldStrengthScale);

    double baseFoldMass = 0.0;
    double baseFoldEquityMass = 0.0;

    for (std::size_t i = 0; i < profile.weights.size(); i++)
    {
        if (profile.weights[i] == 0.0)
            continue;

        double handFoldProbability = 1.0 / (1.0 + foldFactors[i] * oddsFactor);

        double weightedFold = profile.weights[i] * handFoldProbability;

        baseFoldMass += weightedFold;

        baseFoldEquityMass += weightedFold * profile.handEquities[i];
    }


    baseFoldMass /= profile.totalWeight;
    baseFoldEquityMass /= profile.totalWeight;



    double adjustedFoldEquityMass;

    if (foldProbability <= baseFoldMass) {

        double scale = foldProbability / baseFoldMass;

        adjustedFoldEquityMass = baseFoldEquityMass * scale;
    }
    else {

        double scale = (foldProbability - baseFoldMass) / (1.0 - baseFoldMass);

        adjustedFoldEquityMass = baseFoldEquityMass + (equity - baseFoldEquityMass) * scale;
    }


    double continueProbability = 1.0 - foldProbability;

    double conditionalEquity = (equity - adjustedFoldEquityMass) / continueProbability;

    conditionalEquity = std::clamp(conditionalEquity, 0.0, 1.0);


    return PokerMath::calculateRaiseExpectedValue(conditionalEquity, foldProbability, observation.pot, effectiveAmount, currentCall);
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

    lastRangeProcessedActionIndex = 0;
}