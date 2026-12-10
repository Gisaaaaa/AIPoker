#pragma once
#include <cstdint>
#include "PlayerDTO.h"
#include "CardDTO.h"

struct GameStateDTO
{
	PlayerDTO players[2];
	CardDTO communityCards[5];
	std::int32_t communityCardCount;
	std::int32_t stage;
	std::int32_t dealerIndex;
	std::int32_t currentPlayerIndex;
	std::int32_t highestBet;
	std::int32_t lastFullRaise;

	std::int32_t pot;
	std::int32_t smallBlind;
	std::int32_t bigBlind;
	std::int32_t humanPlayerIndex;
	std::int32_t aiPlayerIndex;
};