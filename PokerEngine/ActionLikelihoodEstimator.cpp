#include "pch.h"
#include "ActionLikelihoodEstimator.h"
#include <cmath>
#include "PokerMath.h"
#include <stdexcept>

double ActionLikelihoodEstimator::sigmoid(double value) {
	return(1.0 / (1.0 + std::exp(-value)));
}


double ActionLikelihoodEstimator::estimateLikelihood(double strength, const ActionRecord& record) {

	if (!std::isfinite(strength) || strength < 0.0 || strength > 1.0)
		throw std::invalid_argument("Invalid hand strength");

	double foldOdds = 0;
	double checkOdds = 0;
	double callOdds = 0;
	double betOdds = 0;
	double raiseOdds = 0;

	if (record.callAmount > 0) {
		double potOdds = PokerMath::calculatePotOdds(record.effectivePotBeforeAction, record.callAmount);

		double continueGameOdds = sigmoid((strength - potOdds) / 0.08);

		double RaiseOdds = 0;
		if (record.legalActions.canRaise)
			RaiseOdds = 0.05 + 0.85 * sigmoid((strength - 0.72) / 0.08);

		foldOdds = 1 - continueGameOdds;
		callOdds = continueGameOdds * (1 - RaiseOdds);
		raiseOdds = continueGameOdds * RaiseOdds;
	}

	else {
		double agressiveActionOdds = 0.05 + 0.85 * sigmoid((strength - 0.65) / 0.1);

		if (record.legalActions.canBet)
			betOdds = agressiveActionOdds;
		else if (record.legalActions.canRaise)
			raiseOdds = agressiveActionOdds;
		checkOdds = 1.0 - betOdds - raiseOdds;
	}

	std::array<double, 5> probabilities{foldOdds, checkOdds, callOdds, betOdds, raiseOdds};
	const std::array<bool, 5> legal{record.legalActions.canFold, record.legalActions.canCheck, record.legalActions.canCall, record.legalActions.canBet, record.legalActions.canRaise};
	int legalActionCount = 0;
	double probabilitiesSum = 0.0;


	for (int i = 0; i < 5; i++) {
		if (!legal[i]) {
			probabilities[i] = 0.0;
		}
		else {
			legalActionCount++;
			probabilitiesSum += probabilities[i];
		}
	}

	if (legalActionCount == 0)
		throw std::logic_error("No legal actions available");


	if (probabilitiesSum > 0.0) {
		for (int i = 0; i < 5; i++) {
			if (legal[i])
				probabilities[i] /= probabilitiesSum;
		}
	}
	else {
		for (int i = 0; i < 5; i++) {
			if (legal[i])
				probabilities[i] = 1.0 / legalActionCount;
		}
	}


	const double randomActionProbability = 0.05;

	for (int i = 0; i < 5; i++) {
		if (legal[i]) {
			probabilities[i] = (1.0 - randomActionProbability) * probabilities[i] + randomActionProbability / legalActionCount;
		}
	}


	int actionIndex = static_cast<int>(record.action.type);

	if (actionIndex < 0 || actionIndex >= 5)
		throw std::invalid_argument("Invalid action type");

	if (!legal[actionIndex])
		throw std::logic_error("Recorded action is illegal");

	return probabilities[actionIndex];
}
