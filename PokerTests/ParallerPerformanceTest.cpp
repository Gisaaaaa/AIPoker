#include <iostream>
#include <chrono>
#include <cstdint>
#include <thread>
#include <vector>
#include <exception>
#include <stdexcept>
#include "PokerGame.h"
#include "RandomAI.h"
#include "Tests.h"

namespace {

    struct SimulationResult {
        std::uint64_t hands = 0;
        std::uint64_t actions = 0;
        std::uint64_t games = 0;
        std::exception_ptr error;
    };

    void simulateHands(std::uint64_t targetHands, SimulationResult& result) {
        try {
            RandomAI ai0;
            RandomAI ai1;

            std::uint64_t handCount = 0;
            std::uint64_t actionCount = 0;
            std::uint64_t gameCount = 0;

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

            result.hands = handCount;
            result.actions = actionCount;
            result.games = gameCount;
        }
        catch (...) {
            result.error = std::current_exception();
        }
    }

    double runSimulation(std::uint64_t targetHands, unsigned int threadCount) {

        std::vector<SimulationResult> results(threadCount);
        std::vector<std::jthread> threads;

        threads.reserve(threadCount);

        std::uint64_t handsPerThread = targetHands / threadCount;

        std::uint64_t remainder = targetHands % threadCount;

        auto start = std::chrono::steady_clock::now();

        for (unsigned int i = 0; i < threadCount; i++) {

            std::uint64_t assignedHands = handsPerThread + (i < remainder ? 1 : 0);

            threads.emplace_back(
                [&, i, assignedHands]() {
                    simulateHands(assignedHands, results[i]);
                }
            );
        }

        for (auto& thread : threads) {
            thread.join();
        }

        auto end = std::chrono::steady_clock::now();

        std::uint64_t totalHands = 0;
        std::uint64_t totalActions = 0;
        std::uint64_t totalGames = 0;

        for (const auto& result : results) {

            if (result.error) {
                std::rethrow_exception(result.error);
            }

            totalHands += result.hands;
            totalActions += result.actions;
            totalGames += result.games;
        }

        if (totalHands != targetHands) {
            throw std::logic_error("Invalid total hand count");
        }

        double seconds = std::chrono::duration<double>(end - start).count();

        std::cout << "\nThreads: " << threadCount << '\n';
        std::cout << "Games started: " << totalGames << '\n';
        std::cout << "Hands: " << totalHands << '\n';
        std::cout << "Actions: " << totalActions << '\n';
        std::cout << "Time: " << seconds << " seconds\n";

        std::cout << "Hands per second: " << totalHands / seconds << '\n';

        std::cout << "Actions per second: " << totalActions / seconds << '\n';

        return seconds;
    }
}

void parallelPerformanceTest() {

    constexpr std::uint64_t targetHands = 100000000;

    unsigned int maxThreads = std::thread::hardware_concurrency();

    if (maxThreads == 0) {
        maxThreads = 1;
    }

    std::cout << "\n===== PARALLEL PERFORMANCE TEST =====\n";

    std::cout << "Logical processors: " << maxThreads << '\n';

    std::cout << "Hands per test: " << targetHands << '\n';

    std::vector<unsigned int> threadCounts;

    for (unsigned int count = 1; count <= maxThreads;) {

        threadCounts.push_back(count);

        if (count > maxThreads / 2)
            break;

        count *= 2;
    }

    if (threadCounts.back() != maxThreads) {
        threadCounts.push_back(maxThreads);
    }

    double singleThreadTime = 0;

    for (unsigned int count : threadCounts) {

        double seconds = runSimulation(targetHands, count);

        if (count == 1) {
            singleThreadTime = seconds;
        }

        double speedup = singleThreadTime / seconds;

        std::cout << "Speedup: " << speedup << "x\n";

        std::cout << "Parallel efficiency: " << 100.0 * speedup / count << "%\n";

        std::cout << "-------------------------\n";
    }

    std::cout << "\nPARALLEL PERFORMANCE TEST FINISHED\n";
}