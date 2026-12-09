#pragma once

extern "C" __declspec(dllexport)
void* Poker_Create(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex);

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