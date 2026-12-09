#include <iostream>
#include <stdexcept>
#include <cstdint>
#include "PokerGame.h"
#include "RandomAI.h"
#include "Tests.h"

void stressTest() {

    constexpr int gameCount = 10000;
    constexpr int startingChips = 1000;
    constexpr int totalChips = startingChips * 2;

    constexpr int maxHandsPerGame = 10000;
    constexpr int maxActionsPerHand = 1000;

    std::uint64_t totalHands = 0;
    std::uint64_t totalActions = 0;

    int player0Wins = 0;
    int player1Wins = 0;

    int gameNumber = 0;
    int handNumber = 0;
    int actionNumber = 0;

    RandomAI ai0;
    RandomAI ai1;

    // Provera trenutnog stanja igre
    auto validateState = [&](const PokerGame& game) {

        const GameState& state = game.getState();

        int chips0 = state.players[0].getChips();
        int chips1 = state.players[1].getChips();
        int pot = state.getPot();

        // Provera negativnih vrednosti
        if (chips0 < 0 || chips1 < 0 || pot < 0) {
            throw std::logic_error("Negative chip count");
        }

        // Provera ocuvanja ukupnog broja zetona
        if (chips0 + chips1 + pot != totalChips) {
            throw std::logic_error("Chip conservation violated");
        }

        // Provera broja zajednickih karata
        if (state.communityCardCount < 0 || state.communityCardCount > 5) {
            throw std::logic_error("Invalid community card count");
        }

        if (game.isHandFinished()) {

            // Pot mora biti isplacen
            if (pot != 0) {
                throw std::logic_error("Pot is not empty");
            }

            // Nijedan igrac ne sme biti na potezu
            if (state.currentPlayerIndex != -1) {
                throw std::logic_error("Invalid finished hand state");
            }

            if (state.players[0].getTotalBet() != 0 || state.players[1].getTotalBet() != 0 || state.players[0].getCurrentBet() != 0 || state.players[1].getCurrentBet() != 0) {
                throw std::logic_error("Bets were not cleared");
            }
        }
        else {

            int index = state.currentPlayerIndex;

            // Provera indeksa igraca
            if (index < 0 || index >= 2) {
                throw std::logic_error("Invalid current player");
            }

            const Player& player = state.players[index];

            // Igrac na potezu mora moci da igra
            if (player.isFolded() || player.isAllIn() || player.getChips() <= 0) {
                throw std::logic_error("Current player cannot act");
            }
        }
        };

    std::cout << "\n===== STRESS TEST =====\n";
    std::cout << "Starting " << gameCount << " games...\n\n";

    try {

        for (gameNumber = 1; gameNumber <= gameCount; gameNumber++) {

            PokerGame game(startingChips, 10, 20);

            handNumber = 0;
            actionNumber = 0;

            while (!game.isGameOver()) {

                handNumber++;
                actionNumber = 0;

                if (handNumber > maxHandsPerGame) {
                    throw std::logic_error("Too many hands in game");
                }

                game.startHand();
                totalHands++;

                validateState(game);

                while (!game.isHandFinished()) {

                    actionNumber++;

                    if (actionNumber > maxActionsPerHand) {
                        throw std::logic_error("Too many actions in hand");
                    }

                    int playerIndex = game.getState().currentPlayerIndex;

                    PlayerObservation observation = game.getPlayerObservation(playerIndex);

                    LegalActions legalActions = game.getLegalActions();

                    PokerAI& ai = (playerIndex == 0) ? ai0 : ai1;

                    Action action = ai.getAction(observation, legalActions);

                    // Provera poteza koji je AI izabrao
                    if (!game.isActionLegal(action)) {
                        throw std::logic_error("AI generated illegal action");
                    }

                    game.applyAction(action);
                    totalActions++;

                    validateState(game);
                }
            }

            // Provera rezultata kompletne partije
            int chips0 = game.getState().players[0].getChips();
            int chips1 = game.getState().players[1].getChips();

            if (chips0 == totalChips && chips1 == 0) {
                player0Wins++;
            }
            else if (chips1 == totalChips && chips0 == 0) {
                player1Wins++;
            }
            else {
                throw std::logic_error("Invalid final game result");
            }

            // Ispis napretka na svakih 1000 partija
            if (gameNumber % 1000 == 0) {
                std::cout << "Games completed: " << gameNumber << "/" << gameCount << '\n';
            }
        }
    }
    catch (const std::exception& e) {

        std::cout << "\n===== STRESS TEST FAILED =====\n";
        std::cout << "Game: " << gameNumber << '\n';
        std::cout << "Hand: " << handNumber << '\n';
        std::cout << "Action: " << actionNumber << '\n';
        std::cout << "Error: " << e.what() << '\n';

        return;
    }

    std::cout << "\n===== RESULTS =====\n";

    std::cout << "Games played: " << gameCount << '\n';
    std::cout << "Total hands: " << totalHands << '\n';
    std::cout << "Total actions: " << totalActions << '\n';

    std::cout << "Player 0 wins: " << player0Wins << '\n';
    std::cout << "Player 1 wins: " << player1Wins << '\n';

    std::cout << "Player 0 win rate: " << 100.0 * player0Wins / gameCount << "%\n";

    std::cout << "Player 1 win rate: " << 100.0 * player1Wins / gameCount << "%\n";

    std::cout << "Average hands per game: " << static_cast<double>(totalHands) / gameCount << '\n';

    std::cout << "Errors: 0\n";

    std::cout << "\nSTRESS TEST PASSED\n";
}