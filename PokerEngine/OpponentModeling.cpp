#include "pch.h"
#include "OpponentModeling.h"
#include <stdexcept>

OpponentModeling::OpponentModeling() {}

void OpponentModeling::recordAction(const ActionRecord& actionRecord) {

	switch (actionRecord.action.type) {
	case ActionType::Fold:
			foldCount++;
			break;
	case ActionType::Check:
		checkCount++;
		break;
	case ActionType::Call:
		callCount++;
		break;
	case ActionType::Bet:
		betCount++;
		break;
	case ActionType::Raise:
		raiseCount++;
		break;
	default:
		throw std::invalid_argument("Invalide action type");
	}

	if (actionRecord.callAmount > 0) {
		facingBetCount++;

		if (actionRecord.action.type == ActionType::Fold)
			foldFacingBetCount++;
	}

	totalActions++;
}


double OpponentModeling::estimateFoldProbability(double priorProbability) const {
	if (priorProbability < 0 && priorProbability > 1)
		throw std::invalid_argument("Invalide prior probability");

	return (foldFacingBetCount + priorWeight * priorProbability) / (facingBetCount + priorWeight);
}


void OpponentModeling::reset() {
	totalActions = 0;
	foldCount = 0;
	checkCount = 0;
	callCount = 0;
	betCount = 0;
	raiseCount = 0;
	facingBetCount = 0;
	foldFacingBetCount = 0;
}