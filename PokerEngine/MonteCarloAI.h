#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>

class MonteCarloAI : public PokerAI
{
private:
	static const std::uint64_t numberOfSimulations = 1000000;
	EquityCalculator equityCalculator;


	Action decideFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions);
	Action decideWithoutFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions);

	int calculateBetAmount(double equity, int pot, const LegalActions& legalActions);
	int calculateRaiseAmount(double equity, int pot, const LegalActions& legalActions);

	double estimateFoldProbabillity(const PlayerObservation& observation, int amount, int currentCall);

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

