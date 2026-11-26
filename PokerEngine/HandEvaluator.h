#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include "Card.h"
#include "HandValue.h"

class HandEvaluator
{
private:
	static std::array<uint16_t, 4> getSuitMasks(const std::vector<Card>& cards);

	static std::uint16_t getRankMask(const std::array<std::uint16_t, 4>& suitMasks);

	static int getStraightHighCard(uint16_t rankMask);

	static std::uint16_t getFlushMask(const std::array<std::uint16_t, 4>& suitMasks);

	static int takeHighestRank(std::uint16_t& mask);

public:
	static HandValue evaluate(const std::vector<Card>& cards);
};

