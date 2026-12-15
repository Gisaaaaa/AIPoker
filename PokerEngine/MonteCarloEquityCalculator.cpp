#include "pch.h"
#include "MonteCarloEquityCalculator.h"
#include <stdexcept>
#include "HandEvaluator.h"
#include "EquityUtils.h"
#include "EquityResult.h"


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