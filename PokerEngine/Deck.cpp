#include "pch.h"
#include "Deck.h"


Deck::Deck() : rng(std::random_device{}()) {
	reset();
}

void Deck::reset() {
	nextCardIndex = 0;
	cards.clear();

	for (int suit = 0; suit < 4; suit++) {
		for (int rank = 2; rank < 15; rank++) {
			cards.push_back(Card(static_cast<Suit>(suit), static_cast<Rank>(rank)));
		}
	}
}

void Deck::shuffle() {
	for (std::size_t i = cards.size() - 1; i > nextCardIndex; i--) {
		std::uniform_int_distribution<std::size_t> dist{ nextCardIndex, i };
		std::size_t j = dist(rng);
		Card temp = cards[i];
		cards[i] = cards[j];
		cards[j] = temp;
	}
}

Card Deck::draw() {
	if (isEmpty()) {
		throw std::runtime_error("Cannot draw from an empty deck");
	}
	return cards[nextCardIndex++];
}

size_t Deck::remainingCards() const {
	return cards.size() - nextCardIndex;
}

bool Deck::isEmpty() const {
	return nextCardIndex >= cards.size();
}
