#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>

class MonteCarloAI : public PokerAI
{
private:
	static const std::uint64_t numberOfSimulations = 10000000;
	EquityCalculator equityCalculator;

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

