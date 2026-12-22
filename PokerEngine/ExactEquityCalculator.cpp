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





WeightedEquityResult ExactEquityCalculator::calculate(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards, const OpponentHandRange& opponentRange, EquityProfile* profile = nullptr)
{
	if (profile != nullptr)
		*profile = EquityProfile{};

    int knownBoardCount = static_cast<int>(communityCards.size());

    if (knownBoardCount != 3 &&  knownBoardCount != 4 && knownBoardCount != 5)
    {
        throw std::invalid_argument("Invalid community card count");
    }


    std::array<Card, 52> unknownCards;

    int unknownCardCount = EquityUtils::buildUnknownCards(holeCards, communityCards, unknownCards);



    std::uint64_t knownCardMask = 0;

    for (const Card& card : holeCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);

    for (const Card& card : communityCards)
        knownCardMask |= 1ULL << EquityUtils::cardToNumber(card);



    std::array<std::uint64_t, 52> unknownMasks{};

    for (int i = 0; i < unknownCardCount; i++) {
        unknownMasks[i] = 1ULL << EquityUtils::cardToNumber(unknownCards[i]);
    }



    std::array<Card, 5> board;

    for (int i = 0; i < knownBoardCount; i++) {
        board[i] = communityCards[i];
    }


    WeightedEquityResult result{};

    const std::array<WeightedHand, 1326>& hands = opponentRange.getHands();



	for (std::size_t handIndex = 0; handIndex < hands.size(); handIndex++) 
	{
		const WeightedHand& hand = hands[handIndex];

        if (hand.weight < 0.0)
            throw std::invalid_argument("Invalid hand weight");

        if (hand.weight == 0.0)
            continue;


        std::uint64_t opponentMask = (1ULL << EquityUtils::cardToNumber(hand.cards[0])) | (1ULL << EquityUtils::cardToNumber(hand.cards[1]));

        if ((opponentMask & knownCardMask) != 0)
            continue;


        EquityResult handResult{};


        switch (knownBoardCount)
        {
        case 3:

            for (int i = 0; i < unknownCardCount - 1; i++) {

                if ((opponentMask & unknownMasks[i]) != 0)
                    continue;

                board[3] = unknownCards[i];

                for (int j = i + 1; j < unknownCardCount; j++) {

                    if ((opponentMask & unknownMasks[j]) != 0)
                        continue;

                    board[4] = unknownCards[j];

                    EquityUtils::evaluateCombination(board, holeCards, hand.cards, handResult);
                }
            }

            break;

        case 4:

            for (int i = 0; i < unknownCardCount; i++) {

                if ((opponentMask & unknownMasks[i]) != 0)
                    continue;

                board[4] = unknownCards[i];

                EquityUtils::evaluateCombination(board, holeCards, hand.cards, handResult);
            }

            break;

        case 5:

            EquityUtils::evaluateCombination(board, holeCards, hand.cards, handResult);
            break;
        }


        result.weightedWins += handResult.wins * hand.weight;
        result.weightedLosses += handResult.losses * hand.weight;
        result.weightedTies += handResult.ties * hand.weight;

		if (profile != nullptr) {
			profile->weights[handIndex] = hand.weight;

			profile->handEquities[handIndex] =
				handResult.getEquity();

			profile->totalWeight += hand.weight;
		}
    }


    double totalWeight = result.getTotalWeight();

    if (totalWeight <= 0.0)
        throw std::logic_error("Invalid total equity weight");

    return result;
}