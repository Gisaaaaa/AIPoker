#pragma once
#include <array>
#include "HandRank.h"

struct HandValue{
	HandRank rank = HandRank::HighCard;
	std::array<int, 5> tieBreakers{};

	bool operator>(const HandValue& other) const;
	bool operator<(const HandValue& other) const;
	bool operator==(const HandValue& other) const;
};