#include <iostream>
#include <vector>
#include <stdexcept>
#include "HandEvaluator.h"
#include "Card.h"
#include "Tests.h"

namespace {

    Card makeCard(int rank, int suit) {
        return Card(static_cast<Suit>(suit), static_cast<Rank>(rank));
    }

    void checkRank(const std::vector<Card>& cards, HandRank expected, const char* name) {
        HandValue value = HandEvaluator::evaluate(cards);

        if (value.rank != expected) {
            throw std::logic_error(name);
        }

        std::cout << name << " passed\n";
    }
}

void handEvaluatorTest() {

    using HR = HandRank;

    // High Card
    checkRank({
        makeCard(14, 0),
        makeCard(13, 1),
        makeCard(11, 2),
        makeCard(9, 3),
        makeCard(7, 0),
        makeCard(4, 1),
        makeCard(2, 2) }, 
        HR::HighCard, "High Card");

    // One Pair
    checkRank({
        makeCard(14, 0), 
        makeCard(14, 1),
        makeCard(13, 2), 
        makeCard(11, 3),
        makeCard(9, 0), 
        makeCard(4, 1),
        makeCard(2, 2)}, 
        HR::OnePair, "One Pair");

    // Two Pair
    checkRank({
        makeCard(14, 0), 
        makeCard(14, 1),
        makeCard(13, 0), 
        makeCard(13, 1),
        makeCard(12, 2), 
        makeCard(4, 3),
        makeCard(2, 2)}, 
        HR::TwoPair, "Two Pair");

    // Three of a Kind
    checkRank({
        makeCard(14, 0), 
        makeCard(14, 1),
        makeCard(14, 2), 
        makeCard(13, 3),
        makeCard(11, 0), 
        makeCard(4, 1),
        makeCard(2, 2)}, 
        HR::ThreeOfAKind, "Three of a Kind");

    // Straight
    checkRank({
        makeCard(5, 0), 
        makeCard(6, 1),
        makeCard(7, 2), 
        makeCard(8, 3),
        makeCard(9, 0), 
        makeCard(13, 1),
        makeCard(2, 2)}, 
        HR::Straight, "Straight");

    // Flush
    checkRank({
        makeCard(14, 0), 
        makeCard(11, 0),
        makeCard(9, 0), 
        makeCard(6, 0),
        makeCard(3, 0), 
        makeCard(13, 1),
        makeCard(2, 2)}, 
        HR::Flush, "Flush");

    // Full House with two Three of a Kind
    checkRank({
        makeCard(14, 0), 
        makeCard(14, 1),
        makeCard(14, 2), 
        makeCard(13, 0),
        makeCard(13, 1), 
        makeCard(13, 2),
        makeCard(2, 3)}, 
        HR::FullHouse, "Full House");

    // Four of a Kind
    checkRank({
        makeCard(14, 0), 
        makeCard(14, 1),
        makeCard(14, 2), 
        makeCard(14, 3),
        makeCard(13, 0), 
        makeCard(12, 1),
        makeCard(2, 2)}, 
        HR::FourOfAKind, "Four of a Kind");

    // Straight Flush
    checkRank({
        makeCard(5, 0), 
        makeCard(6, 0),
        makeCard(7, 0), 
        makeCard(8, 0),
        makeCard(9, 0), 
        makeCard(14, 1),
        makeCard(13, 2)}, 
        HR::StraightFlush, "Straight Flush");

    // Ace-low Straight
    std::vector<Card> wheel = {
        makeCard(14, 0), 
        makeCard(2, 1),
        makeCard(3, 2), 
        makeCard(4, 3),
        makeCard(5, 0), 
        makeCard(9, 1),
        makeCard(13, 2)
    };

    HandValue wheelValue = HandEvaluator::evaluate(wheel);

    if (wheelValue.rank != HR::Straight) {
        throw std::logic_error("Ace-low straight not recognized");
    }

    if (wheelValue.tieBreakers[0] != 5) {
        throw std::logic_error("Invalid ace-low straight high card");
    }

    std::cout << "Ace-low Straight passed\n";

    // Royal Flush
    std::vector<Card> royal = {
        makeCard(10, 0), 
        makeCard(11, 0),
        makeCard(12, 0), 
        makeCard(13, 0),
        makeCard(14, 0), 
        makeCard(2, 1),
        makeCard(3, 2)
    };

    HandValue royalValue = HandEvaluator::evaluate(royal);

    if (royalValue.rank < HR::StraightFlush){
        throw std::logic_error("Royal flush not recognized");
    }

    if (royalValue.tieBreakers[0] != 14){
        throw std::logic_error("Invalid royal flush high card");
    }

    std::cout << "Royal Flush passed\n";

    // Hand comparison
    if (!(royalValue > wheelValue)){
        throw std::logic_error("Incorrect hand comparison");
    }

    std::cout << "Hand comparison passed\n";

    std::cout << "HAND EVALUATOR TEST PASSED\n";
}