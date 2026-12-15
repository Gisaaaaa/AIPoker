#include "pch.h"
#include "EquityUtils.h"
#include <stdexcept>
#include "HandEvaluator.h"


int EquityUtils::cardToNumber(Card card) {
	int suit = static_cast<int>(card.getSuit());
	int rank = static_cast<int>(card.getRank());

	if (suit < 0 || suit > 3)
		throw std::logic_error("Invalid suit");
	if (rank < 2 || rank > 14)
		throw std::logic_error("Invalid rank");

	return(suit * 13 + rank - 2);
}



Card EquityUtils::numberToCard(int n) {
	if (n < 0 || n > 51)
		throw std::logic_error("Invalid card");

	return Card((Suit)(n / 13), (Rank)((n % 13) + 2));
}



int EquityUtils::buildUnknownCards(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::array<Card, 52>& unknownCards) {
	if (!(communityCards.size() == 0 || communityCards.size() == 3 || communityCards.size() == 4 || communityCards.size() == 5))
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

	int unknownCardCount = 0;

	for (int i = 0; i < 52; i++)
	{
		if ((cardMask & (1ULL << i)) == 0) {
			unknownCards[unknownCardCount] = numberToCard(i);
			unknownCardCount++;
		}
	}

	return unknownCardCount;
}



void EquityUtils::evaluateCombination(const std::array<Card, 5>& board, const std::array<Card, 2>& holeCards, const std::array<Card, 2>& opponentCards, EquityResult& result) {

	std::array<HandValue, 2> values = HandEvaluator::evaluateHeadsUp(board, holeCards, opponentCards);

	if (values[0] > values[1])
		result.wins++;

	else if (values[0] < values[1])
		result.losses++;

	else
		result.ties++;
}