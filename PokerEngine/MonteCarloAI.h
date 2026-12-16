#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>

class MonteCarloAI : public PokerAI
{
private:
	static const std::uint64_t numberOfSimulations = 10000000;
	EquityCalculator equityCalculator;


	Action decideFacingBet(double equity, int pot, const LegalActions& legalActions);
	Action decideWithoutFacingBet(double equity, int pot, const LegalActions& legalActions);

	int getLegalBetAmount(int amount, int maxBet, int minBet);

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

