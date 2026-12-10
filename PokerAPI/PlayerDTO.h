#pragma once
#include <cstdint>
#include "CardDTO.h"

struct PlayerDTO
{
	std::int32_t id;
	std::int32_t chips;
	CardDTO holeCards[2];
	std::int32_t currentBet;
	std::int32_t totalBet;
	std::int32_t folded;
	std::int32_t holeCardCount;
};