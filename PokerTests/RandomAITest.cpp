#include <iostream>
#include "PokerGame.h"
#include "RandomAI.h"

void randomAITest() {
    PokerGame game(1000, 10, 20);

    RandomAI ai0;
    RandomAI ai1;

    int handCount = 0;
    int actionCount = 0;

    while (!game.isGameOver()) {

        game.startHand();
        handCount++;

        while (!game.isHandFinished()) {

            int playerIndex = game.getState().currentPlayerIndex;

            PlayerObservation observation =
                game.getPlayerObservation(playerIndex);

            LegalActions legalActions = game.getLegalActions();

            PokerAI& ai = (playerIndex == 0) ? ai0 : ai1;

            Action action = ai.getAction(observation, legalActions);

            game.applyAction(action);
            actionCount++;
        }

        std::cout << "Hand " << handCount << '\n';

        std::cout << "Player 0: "
            << game.getState().players[0].getChips() << '\n';

        std::cout << "Player 1: "
            << game.getState().players[1].getChips() << '\n';

        std::cout << "--------------------\n";
    }

    std::cout << "Game finished!\n";
    std::cout << "Total hands: " << handCount << '\n';
    std::cout << "Total actions: " << actionCount << '\n';
}