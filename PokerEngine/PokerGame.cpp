#include "pch.h"
#include "PokerGame.h"
#include <stdexcept>
#include "HandEvaluator.h"
#include "PokerMath.h"


PokerGame::PokerGame(int startingChips, int smallBlind, int bigBlind)
	: state(startingChips), deck(), smallBlind(smallBlind), bigBlind(bigBlind), actionHistory{}, handNumber(0)
{
	if (smallBlind <= 0 || bigBlind <= 0) {
		throw std::invalid_argument("Blind amounts must be positive");
	}

	if (startingChips <= 0 || startingChips > (std::numeric_limits<int>::max)() / 2) {
		throw std::invalid_argument("invalid starting chips count");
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

	if (state.stage != GameStage::WaitingForHand &&
		state.stage != GameStage::HandFinished) {
		throw std::invalid_argument(
			"Cannot start a new hand in the current stage"
		);
	}

	Player& p0 = state.players[0];
	Player& p1 = state.players[1];

	if (p0.getChips() <= 0 || p1.getChips() <= 0) {
		throw std::invalid_argument(
			"Both players must have chips to start a new hand"
		);
	}

	handNumber++;
	lastHandResult = HandResult{};

	if (state.stage == GameStage::HandFinished) {
		state.dealerIndex = 1 - state.dealerIndex;
	}

	p0.resetForNewHand();
	p1.resetForNewHand();

	state.communityCardCount = 0;
	state.hasActed = { false, false };
	state.currentPlayerIndex = -1;
	state.stage = GameStage::Preflop;

	deck.resetAndShuffle();

	dealHoleCards();
	postBlinds();

	const bool allIn0 = p0.getChips() == 0;
	const bool allIn1 = p1.getChips() == 0;

	if (allIn0 || allIn1) {

		if (isBettingRoundFinished()) {
			runoutBoard();
		}
		else {
			state.currentPlayerIndex = allIn0 ? 1 : 0;
		}

		return;
	}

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


void PokerGame::applyAction(const Action& action) {
	if (!isActionLegal(action)) {
		throw std::invalid_argument("Illegal action");
	}

	Player& player = state.players[state.currentPlayerIndex];

	ActionRecord record;
	record.stage = state.stage;
	record.potBeforeAction = state.getPot();
	record.playerIndex = state.currentPlayerIndex;
	record.action = action;
	record.callAmount = state.getAmountToCall(state.currentPlayerIndex);
	record.effectivePotBeforeAction = PokerMath::calculateEffectivePot(record.potBeforeAction, player.getCurrentBet(), state.players[1 - state.currentPlayerIndex].getCurrentBet(), record.callAmount);
	record.handNumber = handNumber;
	record.legalActions = getLegalActions();

	actionHistory.push_back(record);


	switch (action.type) {

	case ActionType::Fold:
		player.fold();
		lastHandResult.endedByFold = true;
		break;

	case ActionType::Check:
		break;

	case ActionType::Call:
		player.bet(action.amount);
		break;

	case ActionType::Bet:
		player.bet(action.amount);
		state.highestBet = player.getCurrentBet();
		state.lastFullRaise = (std::max)(bigBlind, action.amount);
		state.hasActed[1 - state.currentPlayerIndex] = false;
		break;

	case ActionType::Raise: {
		int previousHighestBet = state.highestBet;
		player.bet(action.amount);
		state.highestBet = player.getCurrentBet();
		int raiseAmount = state.highestBet - previousHighestBet;
		if (raiseAmount >= state.lastFullRaise) {
			state.lastFullRaise = raiseAmount;
		}
		state.hasActed[1 - state.currentPlayerIndex] = false;
		break;
	}
	default:
		break;
	}

	state.hasActed[state.currentPlayerIndex] = true;

	if (player.isFolded()) {
		refundUncalledBet();
		awardPot(1 - state.currentPlayerIndex);
		finishHand();
		return;
	}

	if (isBettingRoundFinished()) {
		if (player.isAllIn() || state.players[1 - state.currentPlayerIndex].isAllIn()) {
			runoutBoard();
		}
		else {
			advanceStage();
		}

		return;
	}

	switchCurrentPlayer();
}


bool PokerGame::isBettingRoundFinished() const {
	const Player& p0 = state.players[0];
	const Player& p1 = state.players[1];

	const int bet0 = p0.getCurrentBet();
	const int bet1 = p1.getCurrentBet();

	if (bet0 < bet1)
		return p0.isAllIn();

	if (bet1 < bet0)
		return p1.isAllIn();

	return ((state.hasActed[0] && state.hasActed[1])|| p0.isAllIn() || p1.isAllIn());
}


void PokerGame::switchCurrentPlayer() {
	state.currentPlayerIndex = 1 - state.currentPlayerIndex;
}

void PokerGame::resetBettingRound() {
	state.players[0].resetCurrentBet();
	state.players[1].resetCurrentBet();
	state.highestBet = 0;
	state.lastFullRaise = bigBlind;
	state.hasActed = { false, false };
	state.currentPlayerIndex = 1 - state.dealerIndex;
}

void PokerGame::dealCommunityCards(int count) {
	if (count <= 0) {
		throw std::out_of_range("Count must be positive");
	}

	if (5 - state.communityCardCount < count) {
		throw std::out_of_range("There are too many cards");
	}

	for (int i = 0; i < count; i++) {
		state.communityCards[state.communityCardCount] = deck.draw();
		state.communityCardCount++;
	}
}


void PokerGame::advanceStage() {

	switch (state.stage) {

	case GameStage::Preflop:
		dealCommunityCards(3);
		resetBettingRound();
		state.stage = GameStage::Flop;
		break;

	case GameStage::Flop:
		dealCommunityCards(1);
		resetBettingRound();
		state.stage = GameStage::Turn;
		break;

	case GameStage::Turn:
		dealCommunityCards(1);
		resetBettingRound();
		state.stage = GameStage::River;
		break;

	case GameStage::River:
		state.currentPlayerIndex = -1;
		state.stage = GameStage::Showdown;
		showdown();
		break;

	default: 
		throw std::logic_error("Invalid game stage");
	}
}


void PokerGame::refundUncalledBet() {
	int diff = state.players[0].getCurrentBet() - state.players[1].getCurrentBet();
	if (diff > 0) {
		state.players[0].refundBet(diff);
		state.highestBet = state.players[1].getCurrentBet();
		return;
	}
	if (diff < 0) {
		state.players[1].refundBet(-diff);
		state.highestBet = state.players[0].getCurrentBet();
		return;
	}
}


void PokerGame::runoutBoard() {
	refundUncalledBet();
	if (state.communityCardCount < 5) {
		dealCommunityCards(5 - state.communityCardCount);
	}
	state.currentPlayerIndex = -1;
	state.stage = GameStage::Showdown;
	showdown();
}


void PokerGame::showdown() {

	if (state.communityCardCount != 5 ||
		state.players[0].getHoleCardCount() != 2 ||
		state.players[1].getHoleCardCount() != 2) {

		throw std::out_of_range("Wrong number of cards");
	}

	if (state.players[0].isFolded() ||
		state.players[1].isFolded()) {

		throw std::logic_error("Player is folded");
	}

	const auto values = HandEvaluator::evaluateHeadsUp(
		state.communityCards,
		state.players[0].getHoleCards(),
		state.players[1].getHoleCards()
	);

	if (values[0] > values[1]) {
		awardPot(0);
	}
	else if (values[0] < values[1]) {
		awardPot(1);
	}
	else {
		splitPot();
	}

	lastHandResult.handValues = values;

	finishHand();
}


void PokerGame::awardPot(int index) {
	if (index < 0 || index >= 2) {
		throw std::out_of_range("Invalid winner index");
	}

	const int pot = state.getPot();

	state.players[index].addChips(pot);
	lastHandResult.winnerIndex = index;
	lastHandResult.pot = pot;
	lastHandResult.payouts[index] = pot;
	lastHandResult.payouts[1 - index] = 0;
}

void PokerGame::splitPot() {
	int pot = state.getPot();

	lastHandResult.isSplitPot = true;
	lastHandResult.pot = pot;
	lastHandResult.winnerIndex = -1;

	state.players[0].addChips(pot / 2);
	state.players[1].addChips(pot / 2);

	lastHandResult.payouts[0] = pot / 2;
	lastHandResult.payouts[1] = pot / 2;

	if (pot % 2 != 0) {
		state.players[1 - state.dealerIndex].addChips(1);
		lastHandResult.payouts[1 - state.dealerIndex] += 1;
	}
}

void PokerGame::finishHand() {

	state.currentPlayerIndex = -1;
	state.highestBet = 0;
	state.lastFullRaise = 0;
	state.hasActed = { false, false };
	state.players[0].clearBets();
	state.players[1].clearBets();
	state.stage = GameStage::HandFinished;
	lastHandResult.valid = true;
}

bool PokerGame::isHandFinished() const {
	return state.stage == GameStage::HandFinished;
}

bool PokerGame::isGameOver() const {
	if (state.stage != GameStage::HandFinished && state.stage != GameStage::WaitingForHand) {
		return false;
	}

	return state.players[0].getChips() == 0 || state.players[1].getChips() == 0;
}



PlayerObservation PokerGame::getPlayerObservation(int playerIndex) const {
	if (playerIndex < 0 || playerIndex > 1) {
		throw std::out_of_range("Invalid player index");
	}

	const Player& player = state.players[playerIndex];
	const Player& opponent = state.players[1 - playerIndex];

	PlayerObservation observation{};
	observation.playerIndex = playerIndex;
	observation.holeCards = player.getHoleCards();
	for (int i = 0; i < state.communityCardCount; i++) {
		observation.communityCards[i] = state.communityCards[i];
	}
	observation.communityCardCount = state.communityCardCount;
	observation.stage = state.stage;
	observation.dealerIndex = state.dealerIndex;
	observation.chips = player.getChips();
	observation.opponentChips = opponent.getChips();
	observation.currentBet = player.getCurrentBet();
	observation.opponentCurrentBet = opponent.getCurrentBet();
	observation.totalBet = player.getTotalBet();
	observation.opponentTotalBet = opponent.getTotalBet();
	observation.pot = state.getPot();
	observation.highestBet = state.highestBet;
	observation.lastFullRaise = state.lastFullRaise;
	observation.smallBlind = smallBlind;
	observation.bigBlind = bigBlind;
	observation.actionHistory = actionHistory;
	observation.handNumber = handNumber;

	return observation;
}



LegalActions PokerGame::getLegalActions() const {

	LegalActions actions{};

	if (state.stage == GameStage::WaitingForHand ||
		state.stage == GameStage::HandFinished ||
		state.stage == GameStage::Showdown) {
		return actions;
	}

	int playerIndex = state.currentPlayerIndex;

	if (playerIndex < 0 || playerIndex >= 2) {
		return actions;
	}

	const Player& player = state.players[playerIndex];
	const Player& opponent = state.players[1 - playerIndex];

	int chips = player.getChips();

	if (player.isFolded() || chips <= 0) {
		return actions;
	}

	int toCall = state.getAmountToCall(playerIndex);
	bool opponentAllIn = opponent.isAllIn();

	if (opponentAllIn && toCall == 0) {
		return actions;
	}

	// Fold
	actions.canFold = true;

	// Check
	actions.canCheck = (toCall == 0);

	// Call
	if (toCall > 0) {
		actions.canCall = true;
		actions.callAmount = toCall;
	}

	// Bet and Raise
	if (!opponentAllIn) {

		if (state.highestBet == 0) {
			actions.canBet = true;

			actions.minBet = (std::min)(bigBlind, chips);
			actions.maxBet = chips;
		}
		else if (chips > toCall) {
			actions.canRaise = true;

			actions.minRaise = toCall + (std::min)(state.lastFullRaise, chips - toCall);
			actions.maxRaise = chips;
		}
	}

	return actions;
}


const HandResult& PokerGame::getLastHandResult() const {
	return lastHandResult;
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