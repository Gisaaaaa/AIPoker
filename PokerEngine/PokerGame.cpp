#include "pch.h"
#include "PokerGame.h"
#include <stdexcept>

PokerGame::PokerGame(int startingChips, int smallBlind, int bigBlind)
	: state(startingChips), deck(), smallBlind(smallBlind), bigBlind(bigBlind)
{
	if (smallBlind <= 0 || bigBlind <= 0) {
		throw std::invalid_argument("Blind amounts must be positive");
	}

	if (startingChips <= 0) {
		throw std::invalid_argument("Starting chips must be positive");
	}

	if (bigBlind <= smallBlind) {
		throw std::invalid_argument("Big blind must be greater than small blind");
	}
}




void PokerGame::dealHoleCards() {
	state.players[1 - state.dealerIndex].receiveCard(deck.draw());
	state.players[state.dealerIndex].receiveCard(deck.draw());
	state.players[1 - state.dealerIndex].receiveCard(deck.draw());
	state.players[state.dealerIndex].receiveCard(deck.draw());
}


void PokerGame::postBlinds() {
	int smallBlindIndex = state.dealerIndex;
	int bigBlindIndex = 1 - state.dealerIndex;

	int sbAmount = (std::min)(
		smallBlind,
		state.players[smallBlindIndex].getChips()
		);

	int bbAmount = (std::min)(
		bigBlind,
		state.players[bigBlindIndex].getChips()
		);

	state.players[smallBlindIndex].bet(sbAmount);
	state.players[bigBlindIndex].bet(bbAmount);

	state.highestBet = (std::max)(sbAmount, bbAmount);
	state.lastFullRaise = bigBlind;
}


void PokerGame::startHand() {
	if(!(state.stage == GameStage::WaitingForHand || state.stage == GameStage::HandFinished))
	{
		throw std::invalid_argument("Cannot start a new hand in the current stage");
	}
	if(state.players[0].getChips() <= 0 || state.players[1].getChips() <= 0)
	{
		throw std::invalid_argument("Both players must have chips to start a new hand");
	}

	if(state.stage == GameStage::HandFinished)
		state.dealerIndex = 1 - state.dealerIndex;

	state.players[0].resetForNewHand();
	state.players[1].resetForNewHand();

	state.communityCardCount = 0;
	state.highestBet = 0;
	state.lastFullRaise = 0;
	state.hasActed = { false, false };
	state.currentPlayerIndex = -1;
	state.stage = GameStage::Preflop;

	deck.reset();
	deck.shuffle();
	
	dealHoleCards();
	postBlinds();
	state.currentPlayerIndex = state.dealerIndex;

}


bool PokerGame::isActionLegal(const Action& action) const {

	if (state.stage == GameStage::HandFinished
		|| state.stage == GameStage::WaitingForHand
		|| state.stage == GameStage::Showdown
		|| state.currentPlayerIndex < 0
		|| state.currentPlayerIndex >= 2) {
		return false;
	}

	const Player& player = state.players[state.currentPlayerIndex];
	const Player& opponent = state.players[1 - state.currentPlayerIndex];

	int chips = player.getChips();

	if (player.isFolded()
		|| chips <= 0
		|| action.amount < 0
		|| action.amount > chips) {
		return false;
	}

	int currentBet = player.getCurrentBet();
	int toCall = state.highestBet - currentBet;
	int newBet = currentBet + action.amount;
	int raiseAmount = newBet - state.highestBet;

	bool isAllIn = action.amount == chips;
	bool opponentAllIn = opponent.isAllIn();

	if (opponentAllIn && toCall == 0)
		return false;

	switch (action.type) {

	case ActionType::Fold:
		return action.amount == 0;

	case ActionType::Check:
		return action.amount == 0
			&& toCall == 0;

	case ActionType::Call:
		return toCall > 0
			&& action.amount == (std::min)(toCall, chips);

	case ActionType::Bet:
		return state.highestBet == 0
			&& !opponentAllIn
			&& action.amount > 0
			&& (action.amount >= bigBlind || isAllIn);

	case ActionType::Raise:
		return state.highestBet > 0
			&& !opponentAllIn
			&& newBet > state.highestBet
			&& (raiseAmount >= state.lastFullRaise || isAllIn);

	default:
		return false;
	}
}





const GameState& PokerGame::getState() const{
	return state;
}

int PokerGame::getSmallBlind() const {
	return smallBlind;
}

int PokerGame::getBigBlind() const {
	return bigBlind;
}