#include "pch.h"
#include "OpponentHandRange.h"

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