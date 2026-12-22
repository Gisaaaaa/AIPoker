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

	int toCall = (std::max)(0, opponentCurrentBet - currentBet);
	int uncalledBet = toCall - callAmount;
	return pot - uncalledBet;
}

double PokerMath::calculateBetExpectedValue(double equity, double foldProbability, int pot, int betAmount) {

	double callEV = calculateCallExpectedValue(equity, pot + betAmount, betAmount);
	return (foldProbability * pot) + (1.0 - foldProbability) * callEV;
}

double PokerMath::calculateRaiseExpectedValue(double equity, double foldProbability, int pot, int raiseAmount, int callAmount) {

	double finalPot =pot + 2.0 * raiseAmount - callAmount;
	double callEV = equity * finalPot - raiseAmount;
	return (foldProbability * pot) + (1.0 - foldProbability) * callEV;
}

double PokerMath::calculateCheckExpectedValue(double equity, int pot) {
	return equity * pot;
}

