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
	Three,
	Four,
	Five,
	Six,
	Seven,
	Eight,
	Nine,
	Ten,
	Jack,
	Queen,
	King,
	Ace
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
