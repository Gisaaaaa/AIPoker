#pragma once
#include "Action.h"
#include "GameStage.h"


struct ActionRecord {
	Action action;
	int playerIndex;
	GameStage stage;
	int potBeforeAction;
	int effectivePotBeforeAction;
	int callAmount;
};