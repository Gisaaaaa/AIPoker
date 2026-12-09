#include "pch.h"
#include "Deck.h"


thread_local PCG32 Deck::rng{};

Deck::Deck() {
	reset();
}

void Deck::reset() {
	nextCardIndex = 0;

	for (std::uint8_t suit = 0; suit < 4; suit++) {
		for (std::uint8_t rank = 2; rank < 15; rank++) {
			cards[nextCardIndex++] = Card((Suit)suit, (Rank)rank);
		}
	}

	nextCardIndex = 0;
	shuffled = false;
}

void Deck::shuffle() {
	/*for (std::size_t i = cards.size() - 1; i > nextCardIndex; i--) {
		std::uniform_int_distribution<std::size_t> dist{ nextCardIndex, i };
		std::size_t j = dist(rng);
		Card temp = cards[i];
		cards[i] = cards[j];
		cards[j] = temp;
	}*/

	shuffled = true;
}

void Deck::resetAndShuffle() {
	nextCardIndex = 0;
	shuffled = true;
}

Card Deck::draw() {
	if (isEmpty()) {
		throw std::runtime_error("Cannot draw from an empty deck");
	}

	if (shuffled && nextCardIndex + 1 < 51) {

		std::uniform_int_distribution<int> dist(static_cast<int>(nextCardIndex), 51);

		int randomIndex = dist(rng);

		Card c1 = cards[nextCardIndex];
		cards[nextCardIndex] = cards[randomIndex];
		cards[randomIndex] = c1;
	}

	return cards[nextCardIndex++];
}

size_t Deck::remainingCards() const {
	return cards.size() - nextCardIndex;
}

bool Deck::isEmpty() const {
	return nextCardIndex >= cards.size();
}
