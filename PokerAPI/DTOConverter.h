#pragma once
#include "CardDTO.h"
#include "PlayerDTO.h"
#include "HandValueDTO.h"
#include "HandResultDTO.h"
#include "GameStateDTO.h"
#include "LegalActionsDTO.h"
#include "Card.h"
#include "Player.h"
#include "HandValue.h"
#include "HandResult.h"
#include "LegalActions.h"
#include "PokerSession.h"

namespace DTOConverter
{
	CardDTO convertCard(const Card& card);

	PlayerDTO convertPlayer(const Player& player, bool revealCards);

	HandValueDTO convertHandValue(const HandValue& handValue);

	HandResultDTO convertHandResult(const HandResult& handResult);

	GameStateDTO convertGameState(const PokerSession& session);

	LegalActionsDTO convertLegalActions(const LegalActions& legalActions);
};


