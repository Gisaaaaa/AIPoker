#include "pch.h"
#include "PokerSession.h"
#include <stdexcept>
#include <utility>

PokerSession::PokerSession(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, std::unique_ptr<PokerAI> ai)
	: game(startingChips, smallBlind, bigBlind), ai(std::move(ai)), humanPlayerIndex(humanPlayerIndex), aiPlayerIndex(-1) {

	if(humanPlayerIndex < 0 || humanPlayerIndex > 1) {
		throw std::invalid_argument("Invalid human player index. Must be 0 or 1.");
	}

	if(this->ai == nullptr) {
		throw std::invalid_argument("Invalid AI instance. Must be a valid pointer.");
	}

	aiPlayerIndex = 1 - humanPlayerIndex;
}


void PokerSession::startHand() {
	game.startHand();
}

void PokerSession::applyHumanAction(const Action& action) {
	if (!isHumanTurn()) {
		throw std::runtime_error("It's not the human player's turn.");
	}

	game.applyAction(action);
}

void PokerSession::playAIAction() {
	if (!isAITurn()) {
		throw std::runtime_error("It's not the AI player's turn.");
	}

	Action aiAction = ai->getAction(game.getPlayerObservation(aiPlayerIndex), game.getLegalActions());
	game.applyAction(aiAction);
}


bool PokerSession::isHumanTurn() const {
	return game.getState().currentPlayerIndex == humanPlayerIndex;
}

bool PokerSession::isAITurn() const {
	return game.getState().currentPlayerIndex == aiPlayerIndex;
}

bool PokerSession::isHandFinished() const {
	return game.isHandFinished();
}

bool PokerSession::isGameOver() const {
	return game.isGameOver();
}

const PokerGame& PokerSession::getGame() const {
	return game;
}

int PokerSession::getHumanPlayerIndex() const {
	return humanPlayerIndex;
}

int PokerSession::getAIPlayerIndex() const {
	return aiPlayerIndex;
}