#include "pch.h"
#include "GameState.h"
#include <stdexcept>
#include <algorithm>

GameState::GameState(int startingChips)
	: players{ Player(0, startingChips), Player(1,startingChips) },
	communityCards{},
	communityCardCount(0),
	stage(GameStage::WaitingForHand),
	dealerIndex(0),
	currentPlayerIndex(-1),
	highestBet(0),
	lastFullRaise(0),
	hasActed{ false, false } {
}


int GameState::getPot() const {
	return players[0].getTotalBet() + players[1].getTotalBet();
}

int GameState::getAmountToCall(int playerIndex) const {
	if (playerIndex < 0 || playerIndex >= players.size()) {
		throw std::out_of_range("Invalid player index");
	}
	return (std::min)(highestBet - players[playerIndex].getCurrentBet(),players[playerIndex].getChips());
}