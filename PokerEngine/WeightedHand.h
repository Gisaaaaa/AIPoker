#pragma once
#include "Card.h"
#include <array>

struct WeightedHand
{
	std::array<Card, 2> cards{};
	double weight = 0.0;
};