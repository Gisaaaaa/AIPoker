#pragma once
#include <cstdint>
#include "Rank.h"
#include "Suit.h"


class Card
{
private:
	Rank rank;
	Suit suit;

public:
	Card();
	Card(Suit suit, Rank rank);
	Suit getSuit() const;
	Rank getRank() const;
};
