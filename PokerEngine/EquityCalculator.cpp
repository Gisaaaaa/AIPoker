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

WeightedEquityResult EquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRange) {

	if (communityCards.empty()) {
		EquityResult result = monteCarloCalculator.calculate(holeCards, communityCards, numberOfSimulations, opponentRange);

		return WeightedEquityResult{
		static_cast<double>(result.wins),
		static_cast<double>(result.losses),
		static_cast<double>(result.ties)
		};
	}
	

	return ExactEquityCalculator::calculate(holeCards, communityCards, opponentRange);
}



EquityProfile EquityCalculator::calculateProfile(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRange) 
{
    if (communityCards.empty()) {
        return monteCarloCalculator.calculateProfile(holeCards, communityCards, numberOfSimulations, opponentRange);
    }

    EquityProfile profile{};

    ExactEquityCalculator::calculate(holeCards, communityCards, opponentRange, &profile);

    return profile;
}