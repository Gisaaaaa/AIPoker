#pragma once
#include <array>
#include "Player.h"
#include "GameStage.h"

struct GameState
{
	std::array<Player, 2> players;
	std::array<Card, 5> communityCards;
	int communityCardCount;
	GameStage stage;
	int dealerIndex;
	int currentPlayerIndex;
	int highestBet;
	int lastFullRaise;
	std::array<bool, 2> hasActed;


	GameState(int startingChips);

	int getPot() const;
	int getAmountToCall(int playerIndex) const;
};

