#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "Card.h"
#include "HandValue.h"

class HandEvaluator
{
private:
    static void addCards(std::array<std::uint16_t, 4>& suitMasks, std::span<const Card> cards);

    static std::array<std::uint16_t, 4> getSuitMasks(std::span<const Card> cards);

    static std::uint16_t getRankMask(const std::array<std::uint16_t, 4>& suitMasks);

    static int getStraightHighCard(std::uint16_t rankMask);

    static std::uint16_t getFlushMask(const std::array<std::uint16_t, 4>& suitMasks);

    static int takeHighestRank(std::uint16_t& mask);

    static HandValue evaluateMasks(const std::array<std::uint16_t, 4>& suitMasks);

public:
    static HandValue evaluate(std::span<const Card> cards);

    static std::array<HandValue, 2> evaluateHeadsUp(const std::array<Card, 5>& board, const std::array<Card, 2>& holeCards0, const std::array<Card, 2>& holeCards1);
};