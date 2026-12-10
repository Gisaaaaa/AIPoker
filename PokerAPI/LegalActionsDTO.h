#pragma once
#include <cstdint>

struct LegalActionsDTO
{
	std::int32_t canFold;
	std::int32_t canCheck;
	std::int32_t canCall;
	std::int32_t canBet;
	std::int32_t canRaise;

	std::int32_t callAmount;
	std::int32_t minBet;
	std::int32_t maxBet;
	std::int32_t minRaise;
	std::int32_t maxRaise;
};