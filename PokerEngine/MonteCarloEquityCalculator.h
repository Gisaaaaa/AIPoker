#pragma once
#include "EquityResult.h"
#include <cstdint>
#include <array>
#include "Card.h"
#include <span>
#include "PCG32.h"
#include "WeightedHand.h"
#include "EquityProfile.h"

class OpponentHandRange;

class MonteCarloEquityCalculator
{
private:
	PCG32 rng;

	void partialShuffle(std::array<Card, 52>& cards, int cardCount, int shuffleCount);

public:
	MonteCarloEquityCalculator();

	EquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber);

	EquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber, const OpponentHandRange& opponentRange);

	EquityProfile calculateProfile(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, std::uint64_t simulationsNumber, const OpponentHandRange& opponentRange);
};

