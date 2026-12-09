#pragma once
#include "Card.h"
#include <array>
#include "PCG32.h"

class Deck
{
private:
	std::array<Card, 52> cards;
	std::size_t nextCardIndex;
	static thread_local PCG32 rng;
	bool shuffled;

public:
	Deck();
	void reset();
	void shuffle();
	void resetAndShuffle();
	Card draw();
	std::size_t remainingCards() const;
	bool isEmpty() const;
};