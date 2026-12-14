#pragma once
#include "GameStateDTO.h"
#include "LegalActionsDTO.h"
#include "HandResultDTO.h"

extern "C" __declspec(dllexport)
void* Poker_Create(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, int aiType);

extern "C" __declspec(dllexport)
void Poker_Destroy(void* handle);

extern "C" __declspec(dllexport)
int Poker_StartHand(void* handle);

extern "C" __declspec(dllexport)
int Poker_ApplyHumanAction(void* handle, int actionType, int amount);

extern "C" __declspec(dllexport)
int Poker_PlayAIAction(void* handle);

extern "C" __declspec(dllexport)
int Poker_IsHumanTurn(void* handle);

extern "C" __declspec(dllexport)
int Poker_IsAITurn(void* handle);

extern "C" __declspec(dllexport)
int Poker_IsHandFinished(void* handle);

extern "C" __declspec(dllexport)
int Poker_IsGameOver(void* handle);

extern "C" __declspec(dllexport)
int Poker_GetState(void* handle, GameStateDTO* result);

extern "C" __declspec(dllexport)
int Poker_GetLegalActions(void* handle, LegalActionsDTO* result);

extern "C" __declspec(dllexport)
int Poker_GetHandResult(void* handle, HandResultDTO* result);