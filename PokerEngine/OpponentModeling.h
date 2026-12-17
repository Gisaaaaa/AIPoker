#pragma once
#include <cstdint>
#include "ActionRecord.h"
#include <array>

class OpponentModeling
{
private:

	struct FoldStatistics
	{
		std::uint64_t facingBetCount = 0;
		std::uint64_t foldCount = 0;
	};


	std::uint64_t totalActions = 0;
	std::uint64_t foldCount = 0;
	std::uint64_t checkCount = 0;
	std::uint64_t callCount = 0;
	std::uint64_t betCount = 0;
	std::uint64_t raiseCount = 0;
	std::uint64_t facingBetCount = 0;
	std::uint64_t foldFacingBetCount = 0;

	std::array < std::array< FoldStatistics, 5>, 4> foldStatistics;

	const double globalPriorWeight = 10.0;
	const double localPriorWeight = 10.0;

	static std::size_t getStageIndex(GameStage stage);
	static std::size_t getPotOddsIndex(double potOdds);

public:
	OpponentModeling();

	void recordAction(const ActionRecord& actionRecord);

	double estimateFoldProbability(double priorProbability, GameStage stage, double potOdds) const;
	double estimateCategoryFoldProbability(double priorProbability, std::size_t stageIndex, std::size_t potOddsIndex) const;

	void reset();
};