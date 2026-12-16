#include "pch.h"
#include "PokerMath.h"
#include <stdexcept>

double PokerMath::calculatePotOdds(int pot, int callAmount) {
	if (pot < 0 || callAmount < 0)
		throw std::invalid_argument("Invalid pot or call amount");

	if (callAmount == 0)
		return 0.0;

	return callAmount / ((pot * 1.0) + callAmount);
}

double PokerMath::calculateCallExpectedValue(double equity, int pot, int callAmount) {
	if (pot < 0 || callAmount < 0)
		throw std::invalid_argument("Invalid pot or call amount");

	if (equity < 0.0 || equity > 1.0)
		throw std::invalid_argument("Invalid equity");

	return equity * ((pot*1.0)+ callAmount) - callAmount;
}

int PokerMath::calculateEffectivePot(int pot, int currentBet, int opponentCurrentBet, int callAmount) {

	if (pot < 0 || currentBet < 0 || opponentCurrentBet < 0 || callAmount < 0)
		throw std::invalid_argument("Invalid betting parameters");

	if (static_cast<long long>(currentBet) + opponentCurrentBet > pot)
		throw std::invalid_argument("Invalid pot");

	int toCall = (std::max)(0, opponentCurrentBet - currentBet);

	if (callAmount > toCall)
		throw std::invalid_argument("Invalid call amount");

	int uncalledBet = toCall - callAmount;

	return pot - uncalledBet;
}