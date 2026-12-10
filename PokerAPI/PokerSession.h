#pragma once
#include "PokerGame.h"
#include "PokerAI.h"
#include <memory>

class PokerSession
{
private:
	PokerGame game;
	std::unique_ptr<PokerAI> ai;
	int humanPlayerIndex;
	int aiPlayerIndex;

public:
	PokerSession(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, std::unique_ptr<PokerAI> ai);

	void startHand();
	void applyHumanAction(const Action& action);
	void playAIAction();
	bool isHumanTurn() const;
	bool isAITurn() const;
	bool isHandFinished() const;
	bool isGameOver() const;

	const PokerGame& getGame() const;
	int getHumanPlayerIndex() const;
	int getAIPlayerIndex() const;
};

