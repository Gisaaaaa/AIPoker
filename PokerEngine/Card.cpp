#include "pch.h"
#include "Card.h"

Card::Card()
	: suit(Suit::Clubs), rank(Rank::Two) {
}

Card::Card(Suit suit, Rank rank)
	: suit(suit), rank(rank) {
}

Rank Card::getRank() const {
	return rank;
}

Suit Card::getSuit() const {
	return suit;
}
