#pragma once
#include <array>
#include "GameStage.h"
#include "Card.h"

struct PlayerObservation
{
	int playerIndex;
	std::array<Card, 2> holeCards;
	std::array<Card, 5> communityCards;
	int communityCardCount;
	GameStage stage;
	int dealerIndex;
	int chips;
	int opponentChips;
	int currentBet;
	int opponentCurrentBet;
	int totalBet;
	int opponentTotalBet;
	int pot;
	int highestBet;
	int lastFullRaise;
	int smallBlind;
	int bigBlind;
};