#pragma once

struct LegalActions
{
	bool canFold = false;
	bool canCheck = false;
	bool canCall = false;
	bool canBet = false;
	bool canRaise = false;

	int callAmount = 0;
	int minBet = 0;
	int maxBet = 0;
	int minRaise = 0;
	int maxRaise = 0;
};