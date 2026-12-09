#include "pch.h"
#include "HandEvaluator.h"
#include <bit>
#include <stdexcept>


std::array<std::uint16_t, 4> HandEvaluator::getSuitMasks(std::span<const Card> cards) {
    std::array<std::uint16_t, 4> suitMasks{};
    addCards(suitMasks, cards);
    return suitMasks;
}



std::uint16_t HandEvaluator::getRankMask(
    const std::array<std::uint16_t, 4>& suitMasks) {
    return suitMasks[0] | suitMasks[1] | suitMasks[2] | suitMasks[3];
}



int HandEvaluator::getStraightHighCard(std::uint16_t rankMask) {
    rankMask |= (rankMask >> 13) & 2u;
    std::uint16_t consecutive = rankMask & (rankMask >> 1);
    std::uint16_t straights = consecutive & (consecutive >> 2) & (rankMask >> 4);

    return straights == 0 ? 0 : std::bit_width(straights) + 3;
}


std::uint16_t HandEvaluator::getFlushMask(const std::array<std::uint16_t, 4>& suitMasks) {
    for (std::uint16_t suitMask : suitMasks) {
        if (std::popcount(suitMask) >= 5) {
            return suitMask;
        }
    }

    return 0;
}


int HandEvaluator::takeHighestRank(std::uint16_t& mask) {
    int rank = std::bit_width(mask) - 1;
    mask ^= (1u << rank);
    return rank;
}


void HandEvaluator::addCards(std::array<std::uint16_t, 4>& suitMasks, std::span<const Card> cards) {
    for (const Card& card : cards) {
        suitMasks[static_cast<int>(card.getSuit())] |= (1u << static_cast<int>(card.getRank()));
    }
}




HandValue HandEvaluator::evaluateMasks(const std::array<std::uint16_t, 4>& suitMasks) {

    std::uint16_t rankMask = getRankMask(suitMasks);
    std::uint16_t flushMask = getFlushMask(suitMasks);


    // Straight Flush i Flush

    if (flushMask != 0) {
        int straightFlushHighCard = getStraightHighCard(flushMask);

        if (straightFlushHighCard > 0) {
            return HandValue{ HandRank::StraightFlush,{ straightFlushHighCard } };
        }

        return HandValue{ HandRank::Flush,{ takeHighestRank(flushMask), takeHighestRank(flushMask), takeHighestRank(flushMask), takeHighestRank(flushMask), takeHighestRank(flushMask) } };
    }

    std::uint16_t ab = suitMasks[0] & suitMasks[1];
    std::uint16_t cd = suitMasks[2] & suitMasks[3];

    std::uint16_t fourMask = ab & cd;

    // Four of a Kind

    if (fourMask != 0) {
        int fourOfAKindRank = std::bit_width(fourMask) - 1;

        std::uint16_t kickerMask = rankMask & ~fourMask;
        int kicker = takeHighestRank(kickerMask);

        return HandValue{HandRank::FourOfAKind,{ fourOfAKindRank, kicker }};
    }

    std::uint16_t abUnion = suitMasks[0] | suitMasks[1];
    std::uint16_t cdUnion = suitMasks[2] | suitMasks[3];

    std::uint16_t threeMask = (ab & cdUnion) | (cd & abUnion);

    std::uint16_t pairMask = ab | cd | (abUnion & cdUnion);

    int threeRank = 0;

    // Full House

    if (threeMask != 0) {
        threeRank = std::bit_width(threeMask) - 1;

        std::uint16_t fullHousePairMask =pairMask & ~(1u << threeRank);

        if (fullHousePairMask != 0) {
            int pairRank = takeHighestRank(fullHousePairMask);

            return HandValue{HandRank::FullHouse,{ threeRank, pairRank }};
        }
    }

    // Straight

    int straightHighCard = getStraightHighCard(rankMask);

    if (straightHighCard > 0) {
        return HandValue{HandRank::Straight,{ straightHighCard }};
    }

    // Three of a Kind

    if (threeRank > 0) {
        std::uint16_t kickerMask = rankMask & ~(1u << threeRank);

        return HandValue{HandRank::ThreeOfAKind,{threeRank, takeHighestRank(kickerMask), takeHighestRank(kickerMask)}};
    }

    if (pairMask != 0) {
        int firstPair = takeHighestRank(pairMask);

        std::uint16_t kickerMask = rankMask & ~(1u << firstPair);

        // Two Pair

        if (pairMask != 0) {
            int secondPair = takeHighestRank(pairMask);

            kickerMask &= ~(1u << secondPair);

            return HandValue{ HandRank::TwoPair,{ firstPair,secondPair,takeHighestRank(kickerMask) } };
        }

        // One Pair

        return HandValue{ HandRank::OnePair, {firstPair,takeHighestRank(kickerMask),takeHighestRank(kickerMask),takeHighestRank(kickerMask) }};
    }

    // High Card

    return HandValue{HandRank::HighCard,{takeHighestRank(rankMask),takeHighestRank(rankMask),takeHighestRank(rankMask),takeHighestRank(rankMask),takeHighestRank(rankMask)}};
}


HandValue HandEvaluator::evaluate(std::span<const Card> cards) {
    if (cards.size() < 5 || cards.size() > 7) {
        throw std::invalid_argument("Invalid number of cards");
    }

    return evaluateMasks(getSuitMasks(cards));
}


std::array<HandValue, 2> HandEvaluator::evaluateHeadsUp(const std::array<Card, 5>& board, const std::array<Card, 2>& holeCards0, const std::array<Card, 2>& holeCards1) {
    auto masks0 = getSuitMasks(board);
    auto masks1 = masks0;

    addCards(masks0, holeCards0);
    addCards(masks1, holeCards1);

    return {evaluateMasks(masks0), evaluateMasks(masks1)};
}