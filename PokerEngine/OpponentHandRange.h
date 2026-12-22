#pragma once
#include "Card.h"
#include <array>
#include <span>
#include "WeightedHand.h"
#include "HandStrengthEstimator.h"
#include "ActionRecord.h"
#include "ActionLikelihoodEstimator.h"

class HandStrengthEstimator;

class OpponentHandRange
{
private:

	std::array<WeightedHand, 1326> hands;

	std::array<double, 1326> cachedStrengths{};
	int cachedCommunityCardCount = -1;

	void updateStrengthCache(std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator);

	void normalize();

public:
	OpponentHandRange();

	void reset();
	void removeKnownCards(std::span<const Card> cards);

	const std::array<WeightedHand, 1326>& getHands() const;
	double getTotalWeight() const;

	void updateWeights(const ActionRecord& record, std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator);

	const std::array<double, 1326>& getStrengths(std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator);
};