#pragma once
#include "PokerAI.h"
#include <random>

class RandomAI : public PokerAI
{
private:
	std::mt19937 rng;

public:
	RandomAI();

	Action getAction(const PlayerObservation& observation, const LegalActions& legalActions) override;
};

