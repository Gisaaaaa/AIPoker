#pragma once
#include <cstdint>
#include "Rank.h"
#include "Suit.h"


class Card
{
private:
	Suit suit;
	Rank rank;

public:
	Card();
	Card(Suit suit, Rank rank);
	Suit getSuit() const;
	Rank getRank() const;
};
