#pragma once

#include <array>
#include <cstdint>
#include <span>
#include "Card.h"
#include "MonteCarloEquityCalculator.h"

class HandStrengthEstimator
{
private:
    using PreflopTable = std::array<std::array<double, 13>, 13>;

    static constexpr std::uint64_t preflopSimulations = 50'000;
    static constexpr std::uint64_t postflopSimulations = 2'000;

    MonteCarloEquityCalculator monteCarloCalculator;

    static PreflopTable initializePreflopStrengths();

    static const PreflopTable& getPreflopStrengths();

    double getPostflopStrength(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);

public:
    HandStrengthEstimator() = default;

    double getPreflopStrength(const std::array<Card, 2>& holeCards) const;

    double getStrength(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);
};