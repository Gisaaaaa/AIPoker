#pragma once
#include <cstdint>
#include "HandValueDTO.h"

struct HandResultDTO
{
	std::int32_t valid;
	std::int32_t endedByFold;
	std::int32_t isSplitPot;

	std::int32_t winnerIndex;
	std::int32_t pot;

	std::int32_t payouts[2];
	HandValueDTO handValues[2];
};