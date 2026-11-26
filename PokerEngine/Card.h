#pragma once
#include <cstdint>

enum class Suit : std::uint8_t
{
	Clubs,
	Diamonds,
	Hearts,
	Spades
};

enum class Rank : std::uint8_t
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
	Card();
	Card(Suit suit, Rank rank);
	Suit getSuit() const;
	Rank getRank() const;
};
