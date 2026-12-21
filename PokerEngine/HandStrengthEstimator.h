#pragma once
#include <array>
#include <cstdint>
#include "Card.h"

class HandStrengthEstimator
{
private:
    using PreflopTable = std::array<std::array<double, 13>, 13>;

    static const std::uint64_t preflopSimulations = 50000;

    static PreflopTable initializePreflopStrengths();

    static const PreflopTable& getPreflopStrengths();

    double getPreflopStrength(const std::array<Card, 2>& holeCards) const;

    MonteCarloEquityCalculator monteCarloCalculator;

    static constexpr std::uint64_t postflopSimulations = 2000;

    double getPostflopStrength(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);

public:
    HandStrengthEstimator();


    double getStrength(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards);
};