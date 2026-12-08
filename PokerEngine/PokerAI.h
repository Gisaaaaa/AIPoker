#pragma once
#include "Action.h"
#include "PlayerObservation.h"
#include "LegalActions.h"


class PokerAI {

public:
	virtual Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) = 0;

	virtual ~PokerAI() = default;
};