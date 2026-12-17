#pragma once
#include <cstdint>
#include "ActionRecord.h"



class OpponentModeling
{
private:
	std::uint64_t totalActions = 0;
	std::uint64_t foldCount = 0;
	std::uint64_t checkCount = 0;
	std::uint64_t callCount = 0;
	std::uint64_t betCount = 0;
	std::uint64_t raiseCount = 0;
	std::uint64_t facingBetCount = 0;
	std::uint64_t foldFacingBetCount = 0;

	const double priorWeight = 10.0;

public:
	OpponentModeling();

	void recordAction(const ActionRecord& actionRecord);

	double estimateFoldProbability(double priorProbability) const;

	void reset();
};