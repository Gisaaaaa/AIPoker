#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>

class MonteCarloAI : public PokerAI
{
private:
	EquityCalculator equityCalculator;
	std::uint64_t numberOfSimulations = 10000000;

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

