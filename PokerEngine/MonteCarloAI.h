#pragma once
#include "PokerAI.h"
#include "EquityCalculator.h"
#include <cstdint>
#include "OpponentModeling.h"
#include "OpponentHandRange.h"
#include "EquityProfile.h"
#include <array>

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

	ActionValue findBestBet(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, const LegalActions& legalActions);
	ActionValue findBestRaise(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, const LegalActions& legalActions);

	double calculateAggressiveExpectedValue(double equity, const EquityProfile& profile, const std::array<double, 1326>& foldFactors, const PlayerObservation& observation, int amount, int currentCall);

	void updateOpponentModeling(const PlayerObservation& observation);
	void updateOpponentHandRange(const PlayerObservation& observation);

	static constexpr double foldStrengthScale = 0.08;

	static constexpr double aggressionPenalty = 0.10;

public:
	MonteCarloAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;

	void reset();
};

