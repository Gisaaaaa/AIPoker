#include "pch.h"
#include "Player.h"
#include <stdexcept>


Player::Player(int id, int chips)
	: id(id), chips(chips), holeCards{}, currentBet(0), totalBet(0), folded(false), holeCardCount(0) {

	if (chips < 0) {
		throw std::invalid_argument("Invalid chip count");
	}
}




void Player::receiveCard(const Card& card) {
	if (holeCardCount >= 2) {
		throw std::runtime_error("Player already has two hole cards");
	}
	holeCards[holeCardCount] = card;
	holeCardCount++;
}

void Player::bet(int amount) {
	if (amount > chips || amount < 0) {
		throw std::runtime_error("Invalid bet amount");
	}
	chips -= amount;
	currentBet += amount;
	totalBet += amount;
}

void Player::addChips(int amount) {
	if (amount < 0) {
		throw std::invalid_argument("Invalid chip amount");
	}

	chips += amount;
}

void Player::refundBet(int amount) {
	if (amount < 0 || amount > currentBet) {
		throw std::invalid_argument("Invalid refund amount");
	}

	chips += amount;
	currentBet -= amount;
	totalBet -= amount;
}

void Player::fold() {
	folded = true;
}

void Player::resetCurrentBet() {
	currentBet = 0;
}

void Player::resetForNewHand() {
	holeCardCount = 0;
	folded = false;
	resetCurrentBet();
	totalBet = 0;
}

void Player::clearBets() {
	currentBet = 0;
	totalBet = 0;
}

bool Player::isAllIn() const {
	return (chips == 0 && totalBet > 0 && !folded);
}




int Player::getId() const {
	return id;
}

int Player::getChips() const {
	return chips;
}

int Player::getCurrentBet() const {
	return currentBet;
}

int Player::getTotalBet() const {
	return totalBet;
}

int Player::getHoleCardCount() const {
	return holeCardCount;
}

bool Player::isFolded() const {
	return folded;
}

const std::array<Card, 2>& Player::getHoleCards() const {
	return holeCards;
}