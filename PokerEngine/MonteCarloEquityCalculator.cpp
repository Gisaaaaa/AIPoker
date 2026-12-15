#include "pch.h"
#include "MonteCarloEquityCalculator.h"
#include <stdexcept>
#include "HandEvaluator.h"


MonteCarloEquityCalculator::MonteCarloEquityCalculator() : rng{} {
}

EquityResult MonteCarloEquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber) {

	if (simulationsNumber == 0)
		throw std::logic_error("Invalid number of simulations");

	if(!(communityCards.size() == 0 || communityCards.size() == 3 || communityCards.size() == 4 || communityCards.size() == 5))
		throw std::logic_error("Invalid number of community cards");

	std::uint64_t cardMask = 0;

	for (Card c : communityCards)
	{
		int cardNum = cardToNumber(c);

		if ((cardMask & (1ULL << cardNum)) != 0)
			throw std::logic_error("Duplicate card");

		cardMask |= (1ULL << cardNum);
	}

	for (Card c : holeCards)
	{
		int cardNum = cardToNumber(c);

		if ((cardMask & (1ULL << cardNum)) != 0)
			throw std::logic_error("Duplicate card");

		cardMask |= (1ULL << cardNum);
	}


	std::array<Card, 52> unknownCards;
	int unknownCardCount = 0;

	for (int i = 0; i < 52; i++)
	{
		if ((cardMask & (1ULL << i)) == 0) {
			unknownCards[unknownCardCount] = numberToCard(i);
			unknownCardCount++;
		}
	}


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

		std::array<HandValue, 2> values = HandEvaluator::evaluateHeadsUp(board, holeCards, opponentCards);

		if (values[0] > values[1])
			result.wins++;

		else if (values[0] < values[1])
			result.losses++;

		else
			result.ties++;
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


int MonteCarloEquityCalculator::cardToNumber(Card card) {
	int suit = static_cast<int>(card.getSuit());
	int rank = static_cast<int>(card.getRank());

	if(suit < 0 || suit > 3)
		throw std::logic_error("Invalid suit");
	if (rank < 2 || rank > 14)
		throw std::logic_error("Invalid rank");

	return(suit * 13 + rank - 2);
}

Card MonteCarloEquityCalculator::numberToCard(int n) {
	if (n < 0 || n > 51)
		throw std::logic_error("Invalid card");

	return Card((Suit)(n / 13), (Rank)((n % 13) + 2));
}