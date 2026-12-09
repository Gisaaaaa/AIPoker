#include <iostream>
#include <array>
#include <stdexcept>
#include "Deck.h"
#include "HandEvaluator.h"
#include "Tests.h"

void headsUpEvaluatorTest() {

    constexpr int iterations = 1000000;

    Deck deck;

    for (int i = 0; i < iterations; i++) {

        deck.resetAndShuffle();

        std::array<Card, 5> board;
        std::array<Card, 2> holeCards0;
        std::array<Card, 2> holeCards1;

        for (Card& card : board)
            card = deck.draw();

        for (Card& card : holeCards0)
            card = deck.draw();

        for (Card& card : holeCards1)
            card = deck.draw();


        std::array<Card, 7> cards;

        for (int j = 0; j < 5; j++)
            cards[j] = board[j];

        cards[5] = holeCards0[0];
        cards[6] = holeCards0[1];

        HandValue expected0 = HandEvaluator::evaluate(cards);

        cards[5] = holeCards1[0];
        cards[6] = holeCards1[1];

        HandValue expected1 = HandEvaluator::evaluate(cards);

        // Optimized heads-up evaluation

        auto results = HandEvaluator::evaluateHeadsUp(board, holeCards0, holeCards1);

        if (!(results[0] == expected0) ||
            !(results[1] == expected1)) {

            std::cout << "Iteration: " << i << '\n';

            throw std::logic_error("Heads-up evaluation mismatch");
        }
    }

    std::cout << "Tested boards: " << iterations << '\n';
    std::cout << "Compared hands: " << iterations * 2 << '\n';
    std::cout << "HEADS-UP EVALUATOR TEST PASSED\n";
}