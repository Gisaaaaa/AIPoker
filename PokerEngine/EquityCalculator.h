#pragma once
#include "MonteCarloEquityCalculator.h"
#include <cstdint>
#include "EquityResult.h"
#include <array>
#include <span>
#include "WeightedEquityResult.h"
#include "EquityProfile.h"

class EquityCalculator
{
private:
	MonteCarloEquityCalculator monteCarloCalculator;
	std::uint64_t numberOfSimulations;

public:
	EquityCalculator(std::uint64_t numberOfSimulations);

	EquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);

	WeightedEquityResult calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRang);

	EquityProfile calculateProfile(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRange);
};

