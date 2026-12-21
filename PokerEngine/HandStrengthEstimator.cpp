#include "pch.h"
#include "HandStrengthEstimator.h"
#include "MonteCarloEquityCalculator.h"
#include <stdexcept>
#include <algorithm>
#include <span>
#include "ExactEquityCalculator.h"



HandStrengthEstimator::HandStrengthEstimator() {
}

HandStrengthEstimator::PreflopTable


HandStrengthEstimator::initializePreflopStrengths()
{
    PreflopTable table{};

    MonteCarloEquityCalculator calculator;

    for (int i = 0; i < 13; i++)
    {
        for (int j = 0; j < 13; j++)
        {
            Rank firstRank = static_cast<Rank>(14 - i);
            Rank secondRank = static_cast<Rank>(14 - j);

            Suit firstSuit = Suit::Clubs;

            Suit secondSuit = i < j ? Suit::Clubs : Suit::Diamonds;

            std::array<Card, 2> holeCards{Card(firstSuit, firstRank), Card(secondSuit, secondRank)};

            EquityResult result = calculator.calculate(holeCards, std::span<const Card>{}, preflopSimulations);

            table[i][j] = result.getEquity();
        }
    }

    return table;
}


const HandStrengthEstimator::PreflopTable& 

HandStrengthEstimator::getPreflopStrengths()
{
    static const PreflopTable table = initializePreflopStrengths();

    return table;
}


double HandStrengthEstimator::getPreflopStrength(const std::array<Card, 2>& holeCards) const
{
    int rank0 = static_cast<int>(holeCards[0].getRank());
    int rank1 = static_cast<int>(holeCards[1].getRank());

    int suit0 = static_cast<int>(holeCards[0].getSuit());
    int suit1 = static_cast<int>(holeCards[1].getSuit());

    if (rank0 < 2 || rank0 > 14 || rank1 < 2 || rank1 > 14)
    {
        throw std::invalid_argument("Invalid rank");
    }

    if (suit0 < 0 || suit0 > 3 || suit1 < 0 || suit1 > 3)
    {
        throw std::invalid_argument("Invalid suit");
    }

    if (rank0 == rank1 && suit0 == suit1)
    {
        throw std::invalid_argument("Duplicate cards");
    }

    int highRank = (std::max)(rank0, rank1);
    int lowRank = (std::min)(rank0, rank1);

    int highIndex = 14 - highRank;
    int lowIndex = 14 - lowRank;

    const PreflopTable& table = getPreflopStrengths();

    if (rank0 == rank1)
        return table[highIndex][highIndex];

    if (suit0 == suit1)
        return table[highIndex][lowIndex];

    return table[lowIndex][highIndex];
}


double HandStrengthEstimator::getStrength(const std::array<Card, 2>& holeCards, std::span<const Card> communityCards) {
    if (communityCards.size() < 0 || communityCards.size() > 5)
        throw std::invalid_argument("Invalid communiy cards number");

    if (communityCards.size() == 0)
        return getPreflopStrength(holeCards);

    return getPostflopStrength(holeCards, communityCards);
}


double HandStrengthEstimator::getPostflopStrength(
    const std::array<Card, 2>& holeCards,
    std::span<const Card> communityCards)
{
    switch (communityCards.size())
    {
    case 3:
    case 4:
        return monteCarloCalculator.calculate(holeCards, communityCards, postflopSimulations).getEquity();

    case 5:
        return ExactEquityCalculator::calculate(holeCards, communityCards).getEquity();

    default:
        throw std::invalid_argument("Invalid postflop board size");
    }
}