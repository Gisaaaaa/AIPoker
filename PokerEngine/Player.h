#pragma once
#include <array>
#include "Card.h"

class Player
{
private:
	int id;
	int chips;
	std::array<Card, 2> holeCards;
	int currentBet;
	int totalBet;
	bool folded;

	int holeCardCount;
public:
	Player(int id, int chips);

	void receiveCard(const Card& card);
	void bet(int amount);
	void addChips(int amount);
	void refundBet(int amount);
	void fold();
	void resetCurrentBet();
	void resetForNewHand();
	void clearBets();
	bool isAllIn() const;



	int getId() const;
	int getChips() const;
	int getCurrentBet() const;
	int getTotalBet() const;
	int getHoleCardCount() const;
	bool isFolded() const;
	const std::array<Card, 2>& getHoleCards() const;
};

