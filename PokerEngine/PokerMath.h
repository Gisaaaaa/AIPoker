#pragma once

class PokerMath
{
public:
	static double calculatePotOdds(int pot, int callAmount);

	static int calculateEffectivePot(int pot, int currentBet, int opponentCurrentBet, int callAmount);

	static double calculateCallExpectedValue(double equity, int pot, int callAmount);
	static double calculateBetExpectedValue(double equity, double foldProbability, int pot, int betAmount);
	static double calculateRaiseExpectedValue(double equity, double foldProbability, int pot, int raiseAmount, int callAmount);
	static double calculateCheckExpectedValue(double equity, int pot);
};
