#include "pch.h"
#include "MonteCarloEquityCalculator.h"
#include <stdexcept>
#include "HandEvaluator.h"
#include "EquityUtils.h"
#include "EquityResult.h"
#include "OpponentHandRange.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>


MonteCarloEquityCalculator::MonteCarloEquityCalculator() : rng{} {
}

EquityResult MonteCarloEquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber) {

	if (simulationsNumber == 0)
		throw std::logic_error("Invalid number of simulations");

	std::array<Card, 52> unknownCards;
	int unknownCardCount = EquityUtils::buildUnknownCards(holeCards, communityCards, unknownCards);


	EquityResult result;
	std::array<Card, 5> board;
	std::array<Card, 2> opponentCards;
	int knownBoardCount = 0;
	for (Card c : communityCards)
	{
		board[knownBoardCount] = c;
		knownBoardCount++;
	}
	int shuffleCount = 2 + 5 - knownBoardCount;



	for (std::uint64_t i = 0; i < simulationsNumber; i++)
	{
		partialShuffle(unknownCards, unknownCardCount, shuffleCount);

		int drawedCount = 0;

		for (int j = knownBoardCount; j < 5; j++)
			board[j] = unknownCards[drawedCount++];

		for (int j = 0; j < 2; j++)
			opponentCards[j] = unknownCards[drawedCount++];

		EquityUtils::evaluateCombination(board, holeCards, opponentCards, result);
	}


	return result;
}




EquityResult MonteCarloEquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber, const OpponentHandRange& opponentRange)
{
    if (simulationsNumber == 0)
        throw std::invalid_argument("Invalid number of simulations");

    std::array<Card, 52> unknownCards;

    int unknownCardCount = EquityUtils::buildUnknownCards(holeCards, communityCards, unknownCards);

    std::uint64_t knownCardMask = 0;

    for (const Card& card : holeCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);

    for (const Card& card : communityCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);


	const std::array<WeightedHand, 1326>& hands = opponentRange.getHands();

    std::array<double, 1326> weights{};
	std::array<std::uint64_t, 1326> opponentMasks{};
    double totalWeight = 0.0;

    for (std::size_t i = 0; i < hands.size(); i++) {

        if (hands[i].weight < 0.0)
            throw std::invalid_argument("Invalid hand weight");

        if (hands[i].weight == 0.0)
            continue;

        std::uint64_t handMask = (1ULL << EquityUtils::cardToNumber(hands[i].cards[0])) | (1ULL << EquityUtils::cardToNumber(hands[i].cards[1]));

        if ((handMask & knownCardMask) != 0)
            continue;

        weights[i] = hands[i].weight;
        totalWeight += weights[i];
		opponentMasks[i] = handMask;
    }

    if (!std::isfinite(totalWeight) || totalWeight <= 0.0)
        throw std::logic_error("Invalid total range weight");

    std::discrete_distribution<int> distribution(
        weights.begin(),
        weights.end()
    );


    EquityResult result{};

    std::array<Card, 5> board;
    std::array<std::uint64_t, 52> unknownMasks{};

    int knownBoardCount = static_cast<int>(communityCards.size());


    for (int i = 0; i < knownBoardCount; i++) {
        board[i] = communityCards[i];
    }


    for (int i = 0; i < unknownCardCount; i++) {
        unknownMasks[i] = 1ULL << EquityUtils::cardToNumber(unknownCards[i]);
    }


    std::uniform_int_distribution<int> cardDistribution(0, unknownCardCount - 1);


    for (std::uint64_t i = 0; i < simulationsNumber; i++) {

        int opponentIndex = distribution(rng);

        const std::array<Card, 2>& opponentCards = hands[opponentIndex].cards;

        std::uint64_t usedCardMask = knownCardMask | opponentMasks[opponentIndex];


        for (int j = knownBoardCount; j < 5; j++) {

            int cardIndex;

            do {
                cardIndex = cardDistribution(rng);
            } 
            while ((usedCardMask & unknownMasks[cardIndex]) != 0);

            board[j] = unknownCards[cardIndex];

            usedCardMask |= unknownMasks[cardIndex];
        }


        EquityUtils::evaluateCombination(board, holeCards, opponentCards, result);
    }

    return result;
}



EquityProfile MonteCarloEquityCalculator::calculateProfile(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber, const OpponentHandRange& opponentRange) 
{
    if (simulationsNumber == 0)
        throw std::invalid_argument("Invalid number of simulations");

    EquityProfile profile{};

    std::array<Card, 52> unknownCards;

    int unknownCardCount = EquityUtils::buildUnknownCards(holeCards, communityCards, unknownCards);

    std::uint64_t knownCardMask = 0;

    for (const Card& card : holeCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);

    for (const Card& card : communityCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);


    std::array<std::uint64_t, 52> unknownMasks{};

    for (int i = 0; i < unknownCardCount; i++) {
        unknownMasks[i] = 1ULL << EquityUtils::cardToNumber(unknownCards[i]);
    }


    const std::array<WeightedHand, 1326>& hands = opponentRange.getHands();

    std::array<std::uint64_t, 1326> opponentMasks{};

    std::uint64_t validHandCount = 0;



    for (std::size_t i = 0; i < hands.size(); i++) {

        const WeightedHand& hand = hands[i];

        if (!std::isfinite(hand.weight) || hand.weight < 0.0)
            throw std::invalid_argument("Invalid hand weight");

        if (hand.weight == 0.0)
            continue;

        std::uint64_t opponentMask = (1ULL << EquityUtils::cardToNumber(hand.cards[0])) | (1ULL << EquityUtils::cardToNumber(hand.cards[1]));

        if ((opponentMask & knownCardMask) != 0)
            continue;

        opponentMasks[i] = opponentMask;

        profile.weights[i] = hand.weight;
        profile.totalWeight += hand.weight;

        validHandCount++;
    }


    if (validHandCount == 0 || !std::isfinite(profile.totalWeight) || profile.totalWeight <= 0.0) {
        throw std::logic_error("Empty opponent range");
    }



    std::uint64_t simulationBudget = (std::max)(simulationsNumber, validHandCount);

    std::uint64_t simulationsPerHand = simulationBudget / validHandCount;

    std::uint64_t remainingSimulations = simulationBudget % validHandCount;


    std::array<Card, 5> board;

    int knownBoardCount = static_cast<int>(communityCards.size());

    for (int i = 0; i < knownBoardCount; i++) {
        board[i] = communityCards[i];
    }


    std::uniform_int_distribution<int> cardDistribution(0, unknownCardCount - 1);




    for (std::size_t handIndex = 0; handIndex < hands.size(); handIndex++) 
    {
        if (profile.weights[handIndex] == 0.0)
            continue;

        const std::array<Card, 2>& opponentCards = hands[handIndex].cards;

        std::uint64_t handSimulations = simulationsPerHand;

        if (remainingSimulations > 0) {
            handSimulations++;
            remainingSimulations--;
        }

        EquityResult handResult{};

        std::uint64_t baseMask = knownCardMask | opponentMasks[handIndex];



        for (std::uint64_t i = 0; i < handSimulations; i++) {

            std::uint64_t usedCardMask = baseMask;

            for (int j = knownBoardCount; j < 5; j++) {

                int cardIndex;

                do {
                    cardIndex = cardDistribution(rng);
                } while (
                    (usedCardMask & unknownMasks[cardIndex]) != 0
                    );

                board[j] = unknownCards[cardIndex];

                usedCardMask |= unknownMasks[cardIndex];
            }

            EquityUtils::evaluateCombination(board, holeCards, opponentCards, handResult);
        }

        profile.handEquities[handIndex] = handResult.getEquity();
    }

    return profile;
}



void MonteCarloEquityCalculator::partialShuffle(std::array<Card, 52>& cards, int cardCount, int shuffleCount) {
	for (int i = 0; i < shuffleCount; i++)
	{
		std::uniform_int_distribution<int> dist(i, cardCount - 1);
		int randomIndex = dist(rng);

		Card c1 = cards[i];
		cards[i] = cards[randomIndex];
		cards[randomIndex] = c1;
	}
}