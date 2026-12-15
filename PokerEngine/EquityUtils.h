#pragma once
#include "Card.h"
#include <array>
#include <span>
#include "EquityResult.h"


class EquityUtils
{
public:
	static int cardToNumber(Card card);

	static Card numberToCard(int n);

	static int buildUnknownCards(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::array<Card, 52>& unknownCards);

	static void evaluateCombination(const std::array<Card, 5>& board, const std::array<Card, 2>& holeCards, const std::array<Card, 2>& opponentCards, EquityResult& result);
};

