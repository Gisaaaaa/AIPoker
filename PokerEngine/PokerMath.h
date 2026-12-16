#pragma once

class PokerMath
{
public:
	static double calculatePotOdds(int pot, int callAmount);

	static double calculateCallExpectedValue(double equity, int pot, int callAmount);
};
