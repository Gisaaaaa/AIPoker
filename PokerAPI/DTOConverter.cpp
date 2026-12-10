#include "pch.h"
#include "DTOConverter.h"

CardDTO DTOConverter::convertCard(const Card& card)
{
	CardDTO dto{};

	dto.suit = static_cast<std::int32_t>(card.getSuit());
	dto.rank = static_cast<std::int32_t>(card.getRank());

	return dto;
}

PlayerDTO DTOConverter::convertPlayer(const Player& player, bool revealCards)
{
	PlayerDTO dto{};

	dto.id = player.getId();
	dto.chips = player.getChips();
	dto.currentBet = player.getCurrentBet();
	dto.totalBet = player.getTotalBet();
	dto.folded = player.isFolded();
	dto.holeCardCount = player.getHoleCardCount();

	for (int i = 0; i < 2; ++i)
	{
		if (revealCards && i < dto.holeCardCount)
		{
			dto.holeCards[i] = convertCard(player.getHoleCards()[i]);
		}
		else
		{
			dto.holeCards[i] = CardDTO{ -1, 0 };
		}
	}

	return dto;
}

GameStateDTO DTOConverter::convertGameState(const PokerSession& session)
{
	GameStateDTO dto{};

	const PokerGame& game = session.getGame();
	const GameState& state = game.getState();
	const HandResult& result = game.getLastHandResult();

	const bool revealOpponentCards = result.valid && !result.endedByFold;

	for (int i = 0; i < 2; ++i)
	{
		bool revealCards = i == session.getHumanPlayerIndex() || revealOpponentCards;
		dto.players[i] = convertPlayer(state.players[i], revealCards);
	}

	for (int i = 0; i < 5; ++i)
	{
		if (i < state.communityCardCount)
		{
			dto.communityCards[i] = convertCard(state.communityCards[i]);
		}
		else
		{
			dto.communityCards[i] = CardDTO{ -1, 0 };
		}
	}

	dto.communityCardCount = state.communityCardCount;
	dto.stage = static_cast<std::int32_t>(state.stage);
	dto.dealerIndex = state.dealerIndex;
	dto.currentPlayerIndex = state.currentPlayerIndex;
	dto.highestBet = state.highestBet;
	dto.lastFullRaise = state.lastFullRaise;
	dto.pot = state.getPot();
	dto.smallBlind = game.getSmallBlind();
	dto.bigBlind = game.getBigBlind();
	dto.humanPlayerIndex = session.getHumanPlayerIndex();
	dto.aiPlayerIndex = session.getAIPlayerIndex();

	return dto;
}

LegalActionsDTO DTOConverter::convertLegalActions(const LegalActions& legalActions)
{
	LegalActionsDTO dto{};

	dto.canFold = static_cast<std::int32_t>(legalActions.canFold);
	dto.canCheck = static_cast<std::int32_t>(legalActions.canCheck);
	dto.canCall = static_cast<std::int32_t>(legalActions.canCall);
	dto.canBet = static_cast<std::int32_t>(legalActions.canBet);
	dto.canRaise = static_cast<std::int32_t>(legalActions.canRaise);
	dto.callAmount = static_cast<std::int32_t>(legalActions.callAmount);
	dto.minBet = static_cast<std::int32_t>(legalActions.minBet);
	dto.maxBet = static_cast<std::int32_t>(legalActions.maxBet);
	dto.minRaise = static_cast<std::int32_t>(legalActions.minRaise);
	dto.maxRaise = static_cast<std::int32_t>(legalActions.maxRaise);

	return dto;
}

HandValueDTO DTOConverter::convertHandValue(const HandValue& handValue)
{
	HandValueDTO dto{};

	dto.rank = static_cast<std::int32_t>(handValue.rank);

	for (std::size_t i = 0; i < 5; ++i)
	{
		dto.tieBreakers[i] = static_cast<std::int32_t>(handValue.tieBreakers[i]);
	}

	return dto;
}

HandResultDTO DTOConverter::convertHandResult(const HandResult& handResult)
{
	HandResultDTO dto{};

	dto.valid = static_cast<std::int32_t>(handResult.valid);
	dto.endedByFold = static_cast<std::int32_t>(handResult.endedByFold);
	dto.isSplitPot = static_cast<std::int32_t>(handResult.isSplitPot);
	dto.winnerIndex = static_cast<std::int32_t>(handResult.winnerIndex);
	dto.pot = static_cast<std::int32_t>(handResult.pot);

	for (std::size_t i = 0; i < 2; ++i)
	{
		dto.payouts[i] = static_cast<std::int32_t>(handResult.payouts[i]);
		dto.handValues[i] = convertHandValue(handResult.handValues[i]);
	}

	return dto;
}