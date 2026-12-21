#pragma once
#include "Action.h"
#include "GameStage.h"
#include "LegalActions.h"
#include <cstdint>


struct ActionRecord {
	Action action;
	int playerIndex;
	GameStage stage;
	int potBeforeAction;
	int effectivePotBeforeAction;
	int callAmount;
	std::uint64_t handNumber;
	LegalActions legalActions;
};