#include "pch.h"
#include "MonteCarloAI.h"
#include "PokerMath.h"

MonteCarloAI::MonteCarloAI() : equityCalculator(numberOfSimulations) {
}

Action MonteCarloAI::getAction(const PlayerObservation& observation, const LegalActions& legalActions) {

	if (legalActions.canCheck)
		return Action{ ActionType::Check, 0 };

	EquityResult equity = equityCalculator.calculate(observation.holeCards, observation.communityCards);

	double callEV = PokerMath::calculateCallExpectedValue(equity.getEquity(), observation.pot, legalActions.callAmount);

	if (callEV >= 0)
		return Action{ ActionType::Call, legalActions.callAmount };

	return Action{ ActionType::Fold, 0 };
}