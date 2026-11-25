#pragma once
#include "Card.h"
#include <vector>
#include <random>

class Deck
{
private:
	std::vector<Card> cards;
	std::size_t nextCardIndex;
	std::mt19937 rng;

public:
	Deck();
	void reset();
	void shuffle();
	Card draw();
	std::size_t remainingCards() const;
	bool isEmpty() const;
};