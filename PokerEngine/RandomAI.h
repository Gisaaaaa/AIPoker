#pragma once
#include "PokerAI.h"
#include "PCG32.h"

class RandomAI : public PokerAI
{
private:
	PCG32 rng;

public:
	RandomAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

