#include <iostream>
#include <stdexcept>
#include "PokerGame.h"
#include "Tests.h"

namespace {

    void validateFinishedHand(
        const PokerGame& game, int totalChips
    ) {
        const GameState& state = game.getState();

        if (!game.isHandFinished()) {
            throw std::logic_error("Hand not finished");
        }

        if (state.getPot() != 0) {
            throw std::logic_error("Pot not empty");
        }

        if (state.currentPlayerIndex != -1) {
            throw std::logic_error("Invalid current player");
        }

        if (state.players[0].getChips() + state.players[1].getChips() != totalChips) {
            throw std::logic_error("Chip conservation violated");
        }
    }
}

void allInTest() {

    // TEST 1: Both players all-in after blinds
    {
        PokerGame game(10, 10, 20);

        game.startHand();

        validateFinishedHand(game, 20);

        if (game.getState().communityCardCount != 5) {
            throw std::logic_error("Board not completed");
        }

        std::cout << "Test 1 passed\n";
    }

    // TEST 2: Big Blind is all-in
    {
        PokerGame game(15, 10, 20);

        game.startHand();

        LegalActions actions = game.getLegalActions();

        if (!actions.canCall)
            throw std::logic_error("Call unavailable");

        if (actions.callAmount != 5)
            throw std::logic_error("Invalid call amount");

        if (actions.canRaise)
            throw std::logic_error("Raise against all-in");

        game.applyAction({ ActionType::Call, 5 });

        validateFinishedHand(game, 30);

        std::cout << "Test 2 passed\n";
    }

    // TEST 3: Short all-in raise
    {
        PokerGame game(35, 10, 20);

        game.startHand();

        LegalActions actions = game.getLegalActions();

        if (!actions.canRaise){
            throw std::logic_error("Short all-in raise unavailable");
        }

        if (actions.minRaise != 25){
            throw std::logic_error("Invalid min raise");
        }

        if (actions.maxRaise != 25){
            throw std::logic_error("Invalid max raise");
        }

        game.applyAction({ ActionType::Raise, 25 });

        if (game.getState().highestBet != 35){
            throw std::logic_error("Invalid highest bet");
        }

        if (game.getState().lastFullRaise != 20){
            throw std::logic_error("Short raise changed lastFullRaise");
        }

        game.applyAction({ ActionType::Call, 15 });

        validateFinishedHand(game, 70);

        std::cout << "Test 3 passed\n";
    }

    // TEST 4: All-in raise followed by fold
    {
        PokerGame game(1000, 10, 20);

        game.startHand();

        game.applyAction({ ActionType::Raise, 990 });
        game.applyAction({ ActionType::Fold, 0 });

        validateFinishedHand(game, 2000);

        if (game.getState().players[0].getChips() != 1020){
            throw std::logic_error("Incorrect winner stack");
        }

        if (game.getState().players[1].getChips() != 980){
            throw std::logic_error("Incorrect loser stack");
        }

        std::cout << "Test 4 passed\n";
    }

    // TEST 5: All-in with unequal stacks
    {
        PokerGame game(1000, 10, 20);

        game.startHand();
        game.applyAction({ ActionType::Fold, 0 });

        // Player 0: 990
        // Player 1: 1010

        game.startHand();

        game.applyAction({ ActionType::Raise, 1000 });

        LegalActions actions = game.getLegalActions();

        if (actions.callAmount != 970){
            throw std::logic_error("Invalid short all-in call");
        }

        if (actions.canRaise){
            throw std::logic_error("Raise against all-in allowed");
        }

        game.applyAction({ ActionType::Call, 970 });

        validateFinishedHand(game, 2000);

        int chips0 = game.getState().players[0].getChips();
        int chips1 = game.getState().players[1].getChips();

        if (!((chips0 == 1980 && chips1 == 20) || (chips0 == 0 && chips1 == 2000) || (chips0 == 990 && chips1 == 1010))) {
            throw std::logic_error("Uncalled bet refund failed");
        }

        std::cout << "Test 5 passed\n";
    }

    // TEST 6: Big Blind cannot cover Small Blind
    {
        PokerGame game(15, 10, 20);

        game.startHand();
        game.applyAction({ ActionType::Fold, 0 });

        // Player 0: 5
        // Player 1: 25

        game.startHand();

        validateFinishedHand(game, 30);

        if (game.getState().communityCardCount != 5){
            throw std::logic_error("Automatic runout failed");
        }

        if (game.getState().players[1].getChips() < 20){
            throw std::logic_error("Uncalled blind was not refunded");
        }

        std::cout << "Test 6 passed\n";
    }

    std::cout << "ALL-IN TEST PASSED\n";
}