#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>
#include "OpponentModeling.h"
#include "OpponentHandRange.h"

class MonteCarloAI : public PokerAI
{
private:
	struct ActionValue
	{
		Action action;
		double expectedValue;
	};

	static const std::uint64_t numberOfSimulations = 1000000;
	EquityCalculator equityCalculator;

	OpponentModeling opponentModeling;
	std::size_t lastProccesedActionIndex;

	OpponentHandRange opponentHandRange;
	std::uint64_t lastHandNumber;

	HandStrengthEstimator handStrengthEstimator;
	std::size_t lastRangeProcessedActionIndex = 0;


	Action decideFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions);
	Action decideWithoutFacingBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions);

	ActionValue findBestBet(double equity, const PlayerObservation& observation, const LegalActions& legalActions);
	ActionValue findBestRaise(double equity, const PlayerObservation& observation, const LegalActions& legalActions);

	double estimateFoldProbabillity(const PlayerObservation& observation, int amount, int currentCall);

	void updateOpponentModeling(const PlayerObservation& observation);
	void updateOpponentHandRange(const PlayerObservation& observation);

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;

	void reset();
};

