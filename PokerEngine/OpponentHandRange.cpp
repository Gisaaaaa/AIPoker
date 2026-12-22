#include "pch.h"
#include "OpponentHandRange.h"
#include "HandStrengthEstimator.h"
#include "ActionLikelihoodEstimator.h"
#include <stdexcept>

OpponentHandRange::OpponentHandRange() {

	std::array<Card, 52> cards;
	int nextIndex = 0;

	for (std::uint8_t suit = 0; suit < 4; suit++) {
		for (std::uint8_t rank = 2; rank < 15; rank++) {
			cards[nextIndex++] = Card((Suit)suit, (Rank)rank);
		}
	}

	nextIndex = 0;

	for (int i = 0; i < 52; i++) {
		for (int j = i + 1; j < 52; j++) {
			hands[nextIndex].cards[0] = cards[i];
			hands[nextIndex].cards[1] = cards[j];
			hands[nextIndex++].weight = 1.0;
		}
	}
}


void OpponentHandRange::reset() {
	for (int i = 0; i < 1326; i++) {
		hands[i].weight = 1.0;
	}

	cachedCommunityCardCount = -1;
}

void OpponentHandRange::removeKnownCards(std::span<const Card> cards) {
	for (Card card : cards) {
		for (int i = 0; i < 1326; i++) {
			if ((card.getRank() == hands[i].cards[0].getRank() && card.getSuit() == hands[i].cards[0].getSuit()) || (card.getRank() == hands[i].cards[1].getRank() && card.getSuit() == hands[i].cards[1].getSuit())) {
				hands[i].weight = 0.0;
			}
		}
	}
}



const std::array<WeightedHand, 1326>& OpponentHandRange::getHands() const {
	return hands;
}

double OpponentHandRange::getTotalWeight() const{
	double sum = 0;
	for (int i = 0; i < 1326; i++) {
		sum += hands[i].weight;
	}

	return sum;
}


void OpponentHandRange::updateWeights(const ActionRecord& record, std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator) {

	updateStrengthCache(communityCards, strengthEstimator);

	for (int i = 0; i < 1326; i++) {
		if (hands[i].weight > 0.0) {
			hands[i].weight *= ActionLikelihoodEstimator::estimateLikelihood(cachedStrengths[i], record);
		}
	}

	normalize();
}


void OpponentHandRange::normalize() {
	double totalWeight = getTotalWeight();

	if (!std::isfinite(totalWeight) || totalWeight <= 0.0)
		throw std::logic_error("Invalid total weight");

	for (int i = 0; i < 1326; i++) {
		hands[i].weight /= totalWeight;
	}
}

void OpponentHandRange::updateStrengthCache(std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator)
{
	int cardCount = static_cast<int>(communityCards.size());

	if (cachedCommunityCardCount == cardCount)
		return;

	for (std::size_t i = 0; i < hands.size(); i++) {
		if (hands[i].weight > 0.0) {
			cachedStrengths[i] = strengthEstimator.getStrength(
				hands[i].cards,
				communityCards
			);
		}
	}

	cachedCommunityCardCount = cardCount;
}



const std::array<double, 1326>& OpponentHandRange::getStrengths(std::span<const Card> communityCards, HandStrengthEstimator& strengthEstimator) {
	updateStrengthCache(communityCards, strengthEstimator);
	return cachedStrengths;
}