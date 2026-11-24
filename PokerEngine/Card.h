#pragma once

enum class Suit
{
	Clubs,
	Diamonds,
	Hearts,
	Spades
};

enum class Rank
{
	Two = 2,
	Three = 3,
	Four = 4,
	Five = 5,
	Six = 6,
	Seven = 7,
	Eight = 8,
	Nine = 9,
	Ten = 10,
	Jack = 11,
	Queen = 12,
	King = 13,
	Ace = 14
};


class Card
{
private:
	Rank rank;
	Suit suit;

public:
	Card(Suit suit, Rank rank);
	Suit getSuit() const;
	Rank getRank() const;
};
