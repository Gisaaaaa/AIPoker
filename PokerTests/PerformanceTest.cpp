#include <iostream>
#include <chrono>
#include <cstdint>
#include "PokerGame.h"
#include "RandomAI.h"
#include "Tests.h"

void performanceTest() {

    constexpr std::uint64_t targetHands = 300 * 1000000;

    std::uint64_t handCount = 0;
    std::uint64_t actionCount = 0;
    std::uint64_t gameCount = 0;

    RandomAI ai0;
    RandomAI ai1;

    std::cout << "Starting performance test...\n";

    auto start = std::chrono::steady_clock::now();

    while (handCount < targetHands) {

        PokerGame game(1000, 10, 20);
        gameCount++;

        while (!game.isGameOver() && handCount < targetHands) {

            game.startHand();

            while (!game.isHandFinished()) {

                int playerIndex = game.getState().currentPlayerIndex;

                PlayerObservation observation = game.getPlayerObservation(playerIndex);

                LegalActions legalActions = game.getLegalActions();

                PokerAI& ai = (playerIndex == 0) ? ai0 : ai1;

                Action action = ai.getAction(observation, legalActions);

                game.applyAction(action);

                actionCount++;
            }

            handCount++;
        }
    }

    auto end = std::chrono::steady_clock::now();

    double seconds =
        std::chrono::duration<double>(end - start).count();

    std::cout << "\n===== PERFORMANCE RESULTS =====\n";

    std::cout << "Games started: " << gameCount << '\n';
    std::cout << "Hands: " << handCount << '\n';
    std::cout << "Actions: " << actionCount << '\n';
    std::cout << "Time: " << seconds << " seconds\n";

    std::cout << "Hands per second: " << handCount / seconds << '\n';

    std::cout << "Actions per second: " << actionCount / seconds << '\n';

    std::cout << "Microseconds per hand: " << seconds * 1000000.0 / handCount << '\n';
}