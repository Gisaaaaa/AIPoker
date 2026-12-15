#pragma once
#include "EquityResult.h"
#include <array>
#include "Card.h"
#include <span>

class ExactEquityCalculator
{
private:
	EquityResult calculateFlop(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);

	EquityResult calculateTurn(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);

	EquityResult calculateRiver(const std::array<Card, 2>& holeCards, const std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);
	
public:
	EquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);
};

