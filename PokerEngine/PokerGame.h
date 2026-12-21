#pragma once
#include "GameState.h"
#include "Deck.h"
#include "Action.h"
#include "LegalActions.h"
#include "PlayerObservation.h"
#include "HandResult.h"
#include "ActionRecord.h"


class PokerGame
{
private:
	GameState state;
	Deck deck;
	int smallBlind;
	int bigBlind;
	std::vector<ActionRecord> actionHistory;
	std::uint64_t handNumber;



	void dealHoleCards();
	void dealCommunityCards(int count);
	void postBlinds();
	void switchCurrentPlayer();
	bool isBettingRoundFinished() const;
	void advanceStage();
	void resetBettingRound();
	void refundUncalledBet();
	void runoutBoard();
	void showdown();
	void awardPot(int winnerIndex);
	void splitPot();
	void finishHand();
	HandResult lastHandResult{};


public:
	PokerGame(int startingChips, int smallBlind, int bigBlind);

	void startHand();
	void applyAction(const Action& action);

	bool isActionLegal(const Action& action) const;
	bool isHandFinished() const;
	bool isGameOver() const;

	PlayerObservation getPlayerObservation(int playerIndex) const;
	LegalActions getLegalActions() const;

	const HandResult& getLastHandResult() const;

	const GameState& getState() const;
	int getSmallBlind() const;
	int getBigBlind() const;
};

