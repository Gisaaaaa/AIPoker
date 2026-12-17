#include "pch.h"
#include "OpponentModeling.h"
#include <stdexcept>
#include "PokerMath.h"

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
		throw std::invalid_argument("Invalid action type");
	}

	if (actionRecord.callAmount > 0) {

		double potOdds = PokerMath::calculatePotOdds(actionRecord.effectivePotBeforeAction, actionRecord.callAmount);

		std::size_t stageIndex = getStageIndex(actionRecord.stage);
		std::size_t potOddsIndex = getPotOddsIndex(potOdds);

		FoldStatistics& statistics = foldStatistics[stageIndex][potOddsIndex];

		facingBetCount++;
		statistics.facingBetCount++;

		if (actionRecord.action.type == ActionType::Fold) {
			foldFacingBetCount++;
			statistics.foldCount++;
		}
	}

	totalActions++;
}


double OpponentModeling::estimateFoldProbability(double priorProbability, GameStage stage, double potOdds) const {
	if (priorProbability < 0 && priorProbability > 1)
		throw std::invalid_argument("Invalide prior probability");

	std::size_t stageIndex = getStageIndex(stage);

	double position = (potOdds - 0.05) / 0.1;
	position = min(position, 4.0);
	position = max(0.0, position);

	std::size_t leftIndex = static_cast<std::size_t>(position);
	std::size_t rightIndex = (std::min)(leftIndex + 1, std::size_t{ 4 });

	double weight = position - leftIndex;

	double leftProbability = estimateCategoryFoldProbability(priorProbability, stageIndex, leftIndex);

	if (weight == 0.0)
		return leftProbability;

	double rightProbability = estimateCategoryFoldProbability(priorProbability, stageIndex, rightIndex);


	return leftProbability + (rightProbability - leftProbability) * weight;
}


double OpponentModeling::estimateCategoryFoldProbability(double priorProbability, std::size_t stageIndex, std::size_t potOddsIndex) const {

	const FoldStatistics& statistics = foldStatistics[stageIndex][potOddsIndex];
	double globalProbability = (foldFacingBetCount - statistics.foldCount + globalPriorWeight * priorProbability) / (facingBetCount - statistics.facingBetCount + globalPriorWeight);
	double estimatedFoldProbability = (statistics.foldCount + localPriorWeight * globalProbability) / (statistics.facingBetCount + localPriorWeight);

	return estimatedFoldProbability;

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

	foldStatistics = {};
}

size_t OpponentModeling::getStageIndex(GameStage stage) {
	switch (stage)
	{
	case GameStage::Preflop:
		return 0;
		break;
	case GameStage::Flop:
		return 1;
		break;
	case GameStage::Turn:
		return 2;
		break;
	case GameStage::River:
		return 3;
		break;
	default:
		throw std::invalid_argument("Invalid stage");
	}
}

size_t OpponentModeling::getPotOddsIndex(double potOdds) {
	if (potOdds < 0)
		throw std::invalid_argument("Invalid pot odds");

	if (potOdds < 0.1)
		return 0;

	if (potOdds < 0.2)
		return 1;

	if (potOdds < 0.3)
		return 2;

	if (potOdds < 0.4)
		return 3;

	return 4;
}