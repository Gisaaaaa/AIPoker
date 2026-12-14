#include "pch.h"
#include "PokerAPI.h"
#include "PokerSession.h"
#include "PokerAIFactory.h"
#include <memory>
#include <utility>
#include "DTOConverter.h"


//int - 0 for success, -1 for null handle, -2 for exception, -3 for invalid action type, -4 for null result pointer
//bool - 1 for true, 0 for false, -1 for null handle, -2 for exception

void* Poker_Create(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, int aiType) {
    try {
        auto ai = PokerAIFactory::create(static_cast<AIType>(aiType));
        PokerSession* session = new PokerSession(startingChips, smallBlind, bigBlind, humanPlayerIndex, std::move(ai));
        return session;
    }
    catch (...) {
        return nullptr;
    }
}


void Poker_Destroy(void* handle) {
    PokerSession* session = static_cast<PokerSession*>(handle);
    delete session;
}


int Poker_StartHand(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        session->startHand();
        return 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_ApplyHumanAction(void* handle, int actionType, int amount) {
    if (handle == nullptr)
        return -1;

    if (actionType < static_cast<int>(ActionType::Fold) ||actionType > static_cast<int>(ActionType::Raise))
        return -3;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        session->applyHumanAction(Action{ static_cast<ActionType>(actionType),amount });
        return 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_PlayAIAction(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        session->playAIAction();
        return 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_IsHumanTurn(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        return session->isHumanTurn() ? 1 : 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_IsAITurn(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        return session->isAITurn() ? 1 : 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_IsHandFinished(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        return session->isHandFinished() ? 1 : 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_IsGameOver(void* handle) {
    if (handle == nullptr)
        return -1;

    try {
        PokerSession* session = static_cast<PokerSession*>(handle);
        return session->isGameOver() ? 1 : 0;
    }
    catch (...) {
        return -2;
    }
}


int Poker_GetState(void* handle, GameStateDTO* result) {
	if (handle == nullptr)
		return -1;
    if (result == nullptr)
        return -4;
	try {
		PokerSession* session = static_cast<PokerSession*>(handle);
		*result = DTOConverter::convertGameState(*session);
		return 0;
	}
	catch (...) {
		return -2;
	}
}


int Poker_GetLegalActions(void* handle, LegalActionsDTO* result) {
	if (handle == nullptr)
		return -1;
	if (result == nullptr)
		return -4;
	try {
		PokerSession* session = static_cast<PokerSession*>(handle);
        if (!session->isHumanTurn()) {
            *result = LegalActionsDTO{};
            return 0;
        }
		*result = DTOConverter::convertLegalActions(session->getGame().getLegalActions());
		return 0;
	}
	catch (...) {
		return -2;
	}
}


int Poker_GetHandResult(void* handle, HandResultDTO* result) {
	if (handle == nullptr)
		return -1;
	if (result == nullptr)
		return -4;
	try {
		PokerSession* session = static_cast<PokerSession*>(handle);
		*result = DTOConverter::convertHandResult(session->getGame().getLastHandResult());
		return 0;
	}
	catch (...) {
		return -2;
	}
}