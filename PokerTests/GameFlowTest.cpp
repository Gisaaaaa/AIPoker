#include <iostream>
#include <stdexcept>
#include "PokerGame.h"
#include "Tests.h"

void gameFlowTest() {

    PokerGame game(1000, 10, 20);

    game.startHand();

    const GameState& state = game.getState();

    // PREFLOP

    if (state.stage != GameStage::Preflop){
        throw std::logic_error("Invalid initial stage");
    }

    if (state.dealerIndex != 0){
        throw std::logic_error("Invalid initial dealer");
    }

    if (state.currentPlayerIndex != 0){
        throw std::logic_error("Wrong preflop player");
    }

    if (state.getPot() != 30){
        throw std::logic_error("Invalid initial pot");
    }

    if (state.communityCardCount != 0){
        throw std::logic_error("Unexpected community cards");
    }

    game.applyAction({ ActionType::Call, 10 });

    if (state.stage != GameStage::Preflop){
        throw std::logic_error("Preflop ended too early");
    }

    if (state.currentPlayerIndex != 1){
        throw std::logic_error("Big Blind must act");
    }

    game.applyAction({ ActionType::Check, 0 });

    std::cout << "Preflop passed\n";

    // FLOP

    if (state.stage != GameStage::Flop){
        throw std::logic_error("Flop not reached");
    }

    if (state.communityCardCount != 3){
        throw std::logic_error("Invalid flop card count");
    }

    if (state.currentPlayerIndex != 1){
        throw std::logic_error("Wrong flop player");
    }

    if (state.getPot() != 40){
        throw std::logic_error("Invalid flop pot");
    }

    if (state.highestBet != 0){
        throw std::logic_error("Bet was not reset");
    }

    game.applyAction({ ActionType::Bet, 50 });
    game.applyAction({ ActionType::Call, 50 });

    std::cout << "Flop passed\n";

    // TURN

    if (state.stage != GameStage::Turn){
        throw std::logic_error("Turn not reached");
    }

    if (state.communityCardCount != 4){
        throw std::logic_error("Invalid turn card count");
    }

    if (state.currentPlayerIndex != 1){
        throw std::logic_error("Wrong turn player");
    }

    if (state.getPot() != 140){
        throw std::logic_error("Invalid turn pot");
    }

    game.applyAction({ ActionType::Check, 0 });
    game.applyAction({ ActionType::Check, 0 });

    std::cout << "Turn passed\n";

    // RIVER

    if (state.stage != GameStage::River){
        throw std::logic_error("River not reached");
    }

    if (state.communityCardCount != 5){
        throw std::logic_error("Invalid river card count");
    }

    if (state.currentPlayerIndex != 1){
        throw std::logic_error("Wrong river player");
    }

    if (state.getPot() != 140){
        throw std::logic_error("Invalid river pot");
    }

    game.applyAction({ ActionType::Check, 0 });
    game.applyAction({ ActionType::Check, 0 });

    std::cout << "River passed\n";

    // SHOWDOWN AND FINISHED HAND

    if (!game.isHandFinished()){
        throw std::logic_error("Hand not finished");
    }

    if (state.getPot() != 0){
        throw std::logic_error("Pot not cleared");
    }

    if (state.currentPlayerIndex != -1){
        throw std::logic_error("Player active after showdown");
    }

    if (state.players[0].getChips() + state.players[1].getChips() != 2000) {
        throw std::logic_error("Chip conservation violated");
    }

    std::cout << "Showdown passed\n";

    // NEXT HAND

    game.startHand();

    if (state.dealerIndex != 1){
        throw std::logic_error("Dealer did not change");
    }

    if (state.currentPlayerIndex != 1){
        throw std::logic_error("Wrong player in second hand");
    }

    if (state.communityCardCount != 0){
        throw std::logic_error("Community cards not reset");
    }

    if (state.getPot() != 30){
        throw std::logic_error("Invalid second hand pot");
    }

    std::cout << "Dealer rotation passed\n";

    std::cout << "GAME FLOW TEST PASSED\n";
}