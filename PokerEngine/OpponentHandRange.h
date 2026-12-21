#pragma once
#include "Card.h"
#include <array>
#include <span>
#include "WeightedHand.h"


class OpponentHandRange
{
private:

	std::array<WeightedHand, 1326> hands;

public:
	OpponentHandRange();

	void reset();
	void removeKnownCards(std::span<const Card> cards);

	const std::array<WeightedHand, 1326>& getHands() const;
	double getTotalWeight() const;
};