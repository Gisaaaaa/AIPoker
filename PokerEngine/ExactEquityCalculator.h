#pragma once
#include "EquityResult.h"
#include <array>
#include "Card.h"
#include <span>
#include "WeightedEquityResult.h"
#include "OpponentHandRange.h"
#include "EquityProfile.h"

class ExactEquityCalculator
{
private:
	static EquityResult calculateFlop(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);

	static EquityResult calculateTurn(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);

	static EquityResult calculateRiver(const std::array<Card, 2>& holeCards, const std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount);
	
public:
	static EquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);

	static WeightedEquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRange, EquityProfile* profile = nullptr);
};

