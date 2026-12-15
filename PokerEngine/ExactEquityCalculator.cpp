#include "pch.h"
#include "ExactEquityCalculator.h"
#include "EquityUtils.h"
#include "HandEvaluator.h"
#include <stdexcept>


EquityResult ExactEquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards) {

	std::array<Card, 52> unknownCards;
	int unknownCardCount = EquityUtils::buildUnknownCards(holeCards, communityCards, unknownCards);
	std::array<Card, 5> board;
	int index = 0;
	for (Card c : communityCards) {
		board[index++] = c;
	}


	switch (communityCards.size())
	{
	case 3:
		return calculateFlop(holeCards, board, unknownCards, unknownCardCount);
	case 4:
		return calculateTurn(holeCards, board, unknownCards, unknownCardCount);
	case 5:
		return calculateRiver(holeCards, board, unknownCards, unknownCardCount);
	default:
		throw std::invalid_argument("Exact preflop calculation is not supported");
	}
}




EquityResult ExactEquityCalculator::calculateFlop(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount) {

	EquityResult result;
	std::array<Card, 2> opponentCards;

	for (int i = 0; i < unknownCardCount - 1; i++)
	{
		board[3] = unknownCards[i];

		for (int j = i + 1; j < unknownCardCount; j++)
		{
			board[4] = unknownCards[j];

			for (int k = 0; k < unknownCardCount - 1; k++)
			{
				if (k == i || k == j)
					continue;

				opponentCards[0] = unknownCards[k];

				for (int m = k + 1; m < unknownCardCount; m++)
				{
					if (m == i || m == j)
						continue;

					opponentCards[1] = unknownCards[m];

					EquityUtils::evaluateCombination(board, holeCards, opponentCards, result);
				}
			}
		}
	}

	return result;
}



EquityResult ExactEquityCalculator::calculateTurn(const std::array<Card, 2>& holeCards, std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount) {

	EquityResult result;
	std::array<Card, 2> opponentCards;

	for (int i = 0; i < unknownCardCount; i++) 
	{
		board[4] = unknownCards[i];

		for(int j = 0; j < unknownCardCount - 1; j++)
		{
			if (i == j)
				continue;

			opponentCards[0] = unknownCards[j];

			for (int k = j + 1; k < unknownCardCount; k++)
			{
				if (i == k)
					continue;

				opponentCards[1] = unknownCards[k];

				EquityUtils::evaluateCombination(board, holeCards, opponentCards, result);
			}
		}
	}

	return result;
}



EquityResult ExactEquityCalculator::calculateRiver(const std::array<Card, 2>& holeCards, const std::array<Card, 5>& board, const std::array<Card, 52>& unknownCards, int unknownCardCount) {

	EquityResult result;
	std::array<Card, 2> opponentCards;

	for (int i = 0; i < unknownCardCount - 1; i++)
	{
		opponentCards[0] = unknownCards[i];

		for (int j = i + 1; j < unknownCardCount; j++) 
		{
			opponentCards[1] = unknownCards[j];

			EquityUtils::evaluateCombination(board, holeCards, opponentCards, result);
		}
	}

	return result;
}