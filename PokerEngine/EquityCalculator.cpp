#include "pch.h"
#include "EquityCalculator.h"
#include <stdexcept>
#include "ExactEquityCalculator.h"

EquityCalculator::EquityCalculator(std::uint64_t numberOfSimulations) : monteCarloCalculator(), numberOfSimulations(numberOfSimulations) {
	if (numberOfSimulations == 0)
		throw std::logic_error("Invalid number of simluations");
}

EquityResult EquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards) {

	if (communityCards.empty())
		return monteCarloCalculator.calculate(holeCards, communityCards, numberOfSimulations);

	return ExactEquityCalculator::calculate(holeCards, communityCards);
}