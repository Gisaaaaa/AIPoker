
#include "MonteCarloAITests.h"
#include "MonteCarloAI.h"
#include "RandomAI.h"
#include "PokerGame.h"
#include "PokerAI.h"

#include <iostream>
#include <iomanip>
#include <array>
#include <algorithm>
#include <chrono>
#include <thread>
#include <future>
#include <vector>
#include <stdexcept>
#include <string>
#include <cstdint>

namespace
{
    using Clock = std::chrono::steady_clock;

    constexpr int STARTING_CHIPS = 1000;
    constexpr int SMALL_BLIND = 10;
    constexpr int BIG_BLIND = 20;

    constexpr int MAX_HANDS_PER_GAME = 1000;
    constexpr int MAX_ACTIONS_PER_HAND = 10000;

    constexpr std::size_t MONTE_CARLO = 0;
    constexpr std::size_t RANDOM = 1;

    constexpr std::array<const char*, 5> actionNames
    {
        "Fold",
        "Check",
        "Call",
        "Bet",
        "Raise"
    };


    // ==================== TEST UTILITIES ====================

    void require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    std::size_t getActionIndex(ActionType type)
    {
        switch (type)
        {
        case ActionType::Fold:  return 0;
        case ActionType::Check: return 1;
        case ActionType::Call:  return 2;
        case ActionType::Bet:   return 3;
        case ActionType::Raise: return 4;

        default:
            throw std::runtime_error("Unknown action type");
        }
    }

    double percentage(
        std::uint64_t count,
        std::uint64_t total)
    {
        if (total == 0)
            return 0.0;

        return 100.0 * static_cast<double>(count) /
            static_cast<double>(total);
    }


    // ==================== DECISION STATISTICS ====================

    struct DecisionStats
    {
        std::array<std::uint64_t, 5> actionCounts{};

        std::uint64_t decisions = 0;

        double totalDecisionTimeMs = 0.0;
        double maxDecisionTimeMs = 0.0;

        void record(
            const Action& action,
            double milliseconds)
        {
            actionCounts[getActionIndex(action.type)]++;

            decisions++;
            totalDecisionTimeMs += milliseconds;

            maxDecisionTimeMs = (std::max)(
                maxDecisionTimeMs,
                milliseconds
                );
        }

        void merge(const DecisionStats& other)
        {
            for (std::size_t i = 0; i < actionCounts.size(); i++)
                actionCounts[i] += other.actionCounts[i];

            decisions += other.decisions;
            totalDecisionTimeMs += other.totalDecisionTimeMs;

            maxDecisionTimeMs = (std::max)(
                maxDecisionTimeMs,
                other.maxDecisionTimeMs
                );
        }

        double getAverageDecisionTime() const
        {
            if (decisions == 0)
                return 0.0;

            return totalDecisionTimeMs / decisions;
        }
    };


    // ==================== MATCH STATISTICS ====================

    struct MatchStats
    {
        std::uint64_t games = 0;

        std::uint64_t monteCarloGameWins = 0;
        std::uint64_t randomGameWins = 0;
        std::uint64_t unfinishedGames = 0;

        std::uint64_t hands = 0;

        std::uint64_t monteCarloHandWins = 0;
        std::uint64_t randomHandWins = 0;
        std::uint64_t splitHands = 0;

        std::uint64_t handsEndedByFold = 0;
        std::uint64_t handsEndedByShowdown = 0;

        std::uint64_t monteCarloWinsByFold = 0;
        std::uint64_t monteCarloWinsByShowdown = 0;

        std::int64_t monteCarloProfit = 0;

        std::uint64_t monteCarloStartsAsDealer = 0;
        std::uint64_t randomStartsAsDealer = 0;

        std::array<DecisionStats, 2> aiStats{};

        void merge(const MatchStats& other)
        {
            games += other.games;

            monteCarloGameWins += other.monteCarloGameWins;
            randomGameWins += other.randomGameWins;
            unfinishedGames += other.unfinishedGames;

            hands += other.hands;

            monteCarloHandWins += other.monteCarloHandWins;
            randomHandWins += other.randomHandWins;
            splitHands += other.splitHands;

            handsEndedByFold += other.handsEndedByFold;
            handsEndedByShowdown += other.handsEndedByShowdown;

            monteCarloWinsByFold += other.monteCarloWinsByFold;
            monteCarloWinsByShowdown +=
                other.monteCarloWinsByShowdown;

            monteCarloProfit += other.monteCarloProfit;

            monteCarloStartsAsDealer +=
                other.monteCarloStartsAsDealer;

            randomStartsAsDealer +=
                other.randomStartsAsDealer;

            for (std::size_t i = 0; i < aiStats.size(); i++)
                aiStats[i].merge(other.aiStats[i]);
        }

        std::uint64_t getCompletedGames() const
        {
            return monteCarloGameWins + randomGameWins;
        }

        std::uint64_t getTotalActions() const
        {
            return aiStats[MONTE_CARLO].decisions +
                aiStats[RANDOM].decisions;
        }

        double getBBPer100() const
        {
            if (hands == 0)
                return 0.0;

            return static_cast<double>(monteCarloProfit) *
                100.0 /
                (static_cast<double>(hands) * BIG_BLIND);
        }
    };


    // ==================== ENGINE VALIDATION ====================

    void validateChips(const PokerGame& game)
    {
        const auto& state = game.getState();

        const int chips0 = state.players[0].getChips();
        const int chips1 = state.players[1].getChips();

        const int pot = state.getPot();

        require(chips0 >= 0, "Player 0 has negative chips");
        require(chips1 >= 0, "Player 1 has negative chips");
        require(pot >= 0, "Negative pot");

        const std::int64_t total =
            static_cast<std::int64_t>(chips0) +
            chips1 + pot;

        require(
            total == 2LL * STARTING_CHIPS,
            "Chip conservation violated"
        );
    }


    // ==================== SINGLE MATCH ====================

    MatchStats playMatch(std::uint64_t matchIndex)
    {
        MatchStats stats;

        PokerGame game(
            STARTING_CHIPS,
            SMALL_BLIND,
            BIG_BLIND
        );

        MonteCarloAI monteCarloAI;
        RandomAI randomAI;

        // Alternate AI seats.

        const int monteCarloIndex =
            static_cast<int>(matchIndex % 2);

        const int randomIndex = 1 - monteCarloIndex;

        std::array<PokerAI*, 2> players{};

        players[monteCarloIndex] = &monteCarloAI;
        players[randomIndex] = &randomAI;

        stats.games = 1;

        int handCount = 0;

        validateChips(game);

        while (!game.isGameOver() &&
            handCount < MAX_HANDS_PER_GAME)
        {
            game.startHand();

            if (handCount == 0)
            {
                if (game.getState().dealerIndex == monteCarloIndex)
                    stats.monteCarloStartsAsDealer++;
                else
                    stats.randomStartsAsDealer++;
            }

            validateChips(game);

            int actionCount = 0;

            while (!game.isHandFinished())
            {
                require(
                    actionCount < MAX_ACTIONS_PER_HAND,
                    "Maximum actions per hand exceeded"
                );

                const int playerIndex =
                    game.getState().currentPlayerIndex;

                require(
                    playerIndex == 0 || playerIndex == 1,
                    "Invalid current player index"
                );

                const std::size_t aiIndex =
                    playerIndex == monteCarloIndex ?
                    MONTE_CARLO : RANDOM;

                const char* aiName =
                    aiIndex == MONTE_CARLO ?
                    "MonteCarloAI" : "RandomAI";

                PlayerObservation observation =
                    game.getPlayerObservation(playerIndex);

                LegalActions legalActions =
                    game.getLegalActions();

                auto start = Clock::now();

                Action action = players[playerIndex]->getAction(
                    observation,
                    legalActions
                );

                auto end = Clock::now();

                double milliseconds =
                    std::chrono::duration<double, std::milli>(
                        end - start
                    ).count();


                // Verify every AI action.

                if (!game.isActionLegal(action))
                {
                    throw std::runtime_error(
                        std::string("Illegal action by ") +
                        aiName +
                        " | Match: " +
                        std::to_string(matchIndex + 1) +
                        " | Hand: " +
                        std::to_string(handCount + 1) +
                        " | Stage: " +
                        std::to_string(
                            static_cast<int>(observation.stage)) +
                        " | Action type: " +
                        std::to_string(
                            static_cast<int>(action.type)) +
                        " | Amount: " +
                        std::to_string(action.amount) +
                        " | Call amount: " +
                        std::to_string(legalActions.callAmount) +
                        " | Min bet: " +
                        std::to_string(legalActions.minBet) +
                        " | Max bet: " +
                        std::to_string(legalActions.maxBet) +
                        " | Min raise: " +
                        std::to_string(legalActions.minRaise) +
                        " | Max raise: " +
                        std::to_string(legalActions.maxRaise)
                    );
                }

                stats.aiStats[aiIndex].record(
                    action,
                    milliseconds
                );

                game.applyAction(action);

                validateChips(game);

                actionCount++;
            }


            // Record hand result.

            const auto& result = game.getLastHandResult();

            require(result.valid, "Invalid hand result");

            require(
                result.payouts[0] >= 0 &&
                result.payouts[1] >= 0,
                "Negative payout"
            );

            require(
                result.payouts[0] + result.payouts[1] ==
                result.pot,
                "Incorrect pot payout"
            );

            require(
                game.getState().getPot() == 0,
                "Pot is not empty after hand"
            );

            stats.hands++;
            handCount++;

            if (result.endedByFold)
                stats.handsEndedByFold++;
            else
                stats.handsEndedByShowdown++;

            if (result.isSplitPot)
            {
                stats.splitHands++;
            }
            else if (result.winnerIndex == monteCarloIndex)
            {
                stats.monteCarloHandWins++;

                if (result.endedByFold)
                    stats.monteCarloWinsByFold++;
                else
                    stats.monteCarloWinsByShowdown++;
            }
            else if (result.winnerIndex == randomIndex)
            {
                stats.randomHandWins++;
            }
            else
            {
                throw std::runtime_error("Invalid hand winner");
            }
        }


        // Record final match result.

        const auto& finalState = game.getState();

        int monteCarloChips =
            finalState.players[monteCarloIndex].getChips();

        int randomChips =
            finalState.players[randomIndex].getChips();

        if (game.isGameOver())
        {
            if (monteCarloChips > 0 && randomChips == 0)
                stats.monteCarloGameWins++;

            else if (randomChips > 0 && monteCarloChips == 0)
                stats.randomGameWins++;

            else
                throw std::runtime_error("Invalid match result");
        }
        else
        {
            stats.unfinishedGames++;
        }

        stats.monteCarloProfit =
            static_cast<std::int64_t>(monteCarloChips) -
            STARTING_CHIPS;

        validateChips(game);

        return stats;
    }


    // ==================== WORKER ====================

    MatchStats runWorker(
        std::size_t workerIndex,
        std::size_t workerCount,
        std::uint64_t numberOfGames)
    {
        MatchStats total;

        for (
            std::uint64_t i = workerIndex;
            i < numberOfGames;
            i += workerCount)
        {
            try
            {
                total.merge(playMatch(i));
            }
            catch (const std::exception& ex)
            {
                throw std::runtime_error(
                    "Match " + std::to_string(i + 1) +
                    " failed: " + ex.what()
                );
            }
        }

        return total;
    }


    // ==================== PARALLEL EXECUTION ====================

    MatchStats runMatches(
        std::uint64_t numberOfGames,
        std::size_t numberOfThreads)
    {
        require(numberOfGames > 0, "Invalid game count");
        require(numberOfThreads > 0, "Invalid thread count");

        if (numberOfThreads > numberOfGames)
            numberOfThreads =
            static_cast<std::size_t>(numberOfGames);

        if (numberOfThreads == 1)
            return runWorker(0, 1, numberOfGames);

        std::vector<std::future<MatchStats>> workers;

        workers.reserve(numberOfThreads);

        for (std::size_t i = 0; i < numberOfThreads; i++)
        {
            workers.emplace_back(
                std::async(
                    std::launch::async,
                    runWorker,
                    i,
                    numberOfThreads,
                    numberOfGames
                )
            );
        }

        MatchStats total;

        for (auto& worker : workers)
            total.merge(worker.get());

        return total;
    }


    // ==================== ACTION STATISTICS OUTPUT ====================

    void printDecisionStats(
        const char* name,
        const DecisionStats& stats)
    {
        std::cout << "\n" << name << '\n';
        std::cout << std::string(42, '-') << '\n';

        for (std::size_t i = 0; i < actionNames.size(); i++)
        {
            std::cout
                << std::left
                << std::setw(10) << actionNames[i]
                << std::setw(12) << stats.actionCounts[i]
                << percentage(
                    stats.actionCounts[i],
                    stats.decisions
                )
                << "%\n";
        }

        std::cout
            << "\nTotal decisions:       "
            << stats.decisions << '\n'
            << "Average decision time: "
            << stats.getAverageDecisionTime() << " ms\n"
            << "Maximum decision time: "
            << stats.maxDecisionTimeMs << " ms\n";
    }


    // ==================== MATCH STATISTICS OUTPUT ====================

    void printMatchStats(
        const MatchStats& stats,
        double seconds,
        std::size_t threads)
    {
        const std::uint64_t completedGames =
            stats.getCompletedGames();

        std::cout << std::fixed << std::setprecision(4);

        std::cout
            << "\n========== MATCH RESULTS ==========\n\n"

            << "Threads:                 "
            << threads << '\n'

            << "Total games:             "
            << stats.games << '\n'

            << "Completed games:         "
            << completedGames << '\n'

            << "Unfinished games:        "
            << stats.unfinishedGames << '\n'

            << "Monte Carlo wins:        "
            << stats.monteCarloGameWins << '\n'

            << "Random AI wins:          "
            << stats.randomGameWins << '\n'

            << "Monte Carlo win rate:    "
            << percentage(
                stats.monteCarloGameWins,
                completedGames
            )
            << "%\n"

            << "Random AI win rate:      "
            << percentage(
                stats.randomGameWins,
                completedGames
            )
            << "%\n";


        std::cout
            << "\n========== HAND RESULTS ==========\n\n"

            << "Total hands:             "
            << stats.hands << '\n'

            << "Monte Carlo hand wins:   "
            << stats.monteCarloHandWins << '\n'

            << "Random AI hand wins:     "
            << stats.randomHandWins << '\n'

            << "Split hands:             "
            << stats.splitHands << '\n'

            << "Monte Carlo hand win %:  "
            << percentage(
                stats.monteCarloHandWins,
                stats.hands
            )
            << "%\n"

            << "Hands ended by fold:     "
            << stats.handsEndedByFold << '\n'

            << "Hands ended by showdown: "
            << stats.handsEndedByShowdown << '\n'

            << "MC wins by fold:         "
            << stats.monteCarloWinsByFold << '\n'

            << "MC wins by showdown:     "
            << stats.monteCarloWinsByShowdown << '\n';


        std::cout
            << "\n========== PROFIT ==========\n\n"

            << "Monte Carlo net chips:   "
            << stats.monteCarloProfit << '\n'

            << "Random AI net chips:     "
            << -stats.monteCarloProfit << '\n'

            << "Profit per game:         "
            << static_cast<double>(stats.monteCarloProfit) /
            stats.games
            << " chips\n"

            << "Monte Carlo BB/100:      "
            << stats.getBBPer100() << '\n';


        std::cout
            << "\n========== POSITION ==========\n\n"

            << "Monte Carlo first dealer: "
            << stats.monteCarloStartsAsDealer << '\n'

            << "Random AI first dealer:   "
            << stats.randomStartsAsDealer << '\n';


        std::cout
            << "\n========== ACTION STATISTICS ==========\n";

        printDecisionStats(
            "MonteCarloAI",
            stats.aiStats[MONTE_CARLO]
        );

        printDecisionStats(
            "RandomAI",
            stats.aiStats[RANDOM]
        );


        std::cout
            << "\n========== PERFORMANCE ==========\n\n"

            << "Total time:              "
            << seconds << " seconds\n"

            << "Games/sec:               "
            << stats.games / seconds << '\n'

            << "Hands/sec:               "
            << stats.hands / seconds << '\n'

            << "Actions/sec:             "
            << stats.getTotalActions() / seconds << '\n'

            << "Total actions:           "
            << stats.getTotalActions() << '\n'

            << "Illegal actions:         0\n"

            << "Chip conservation:       PASSED\n"

            << "Pot payout validation:   PASSED\n\n";
    }


    // ==================== BENCHMARK EXECUTION ====================

    void executeBenchmark(
        std::uint64_t games,
        std::size_t threads)
    {
        std::cout
            << "\n========================================\n"
            << "BENCHMARK: " << games << " games"
            << " | " << threads << " threads\n"
            << "========================================\n"
            << std::flush;

        auto start = Clock::now();

        MatchStats stats = runMatches(games, threads);

        auto end = Clock::now();

        double seconds =
            std::chrono::duration<double>(
                end - start
            ).count();

        require(
            stats.games == games,
            "Incorrect number of games"
        );

        require(
            stats.getCompletedGames() +
            stats.unfinishedGames == games,
            "Incorrect match statistics"
        );

        require(
            stats.monteCarloHandWins +
            stats.randomHandWins +
            stats.splitHands == stats.hands,
            "Incorrect hand statistics"
        );

        require(
            stats.handsEndedByFold +
            stats.handsEndedByShowdown == stats.hands,
            "Incorrect hand ending statistics"
        );

        require(
            stats.monteCarloStartsAsDealer +
            stats.randomStartsAsDealer == games,
            "Incorrect position statistics"
        );

        require(seconds > 0.0, "Invalid benchmark duration");

        printMatchStats(stats, seconds, threads);
    }


    // ==================== INDIVIDUAL ACTION TEST ====================

    void checkAction(
        MonteCarloAI& ai,
        const std::string& name,
        const PlayerObservation& observation,
        const LegalActions& legalActions,
        ActionType expectedType,
        int expectedAmount)
    {
        Action result = ai.getAction(
            observation,
            legalActions
        );

        require(
            result.type == expectedType,
            name + " - Incorrect action type"
        );

        require(
            result.amount == expectedAmount,
            name + " - Incorrect action amount"
        );

        std::cout
            << "[PASS] " << name
            << " | "
            << actionNames[getActionIndex(result.type)]
            << " | Amount: " << result.amount
            << '\n';
    }
}


// ==================== RUN ALL TESTS ====================

void MonteCarloAITests::runAll()
{
    std::cout
        << "========================================\n"
        << "          MONTE CARLO AI TESTS\n"
        << "========================================\n\n";

    testActions();
    benchmark();

    std::cout
        << "\n========================================\n"
        << "           ALL TESTS PASSED\n"
        << "========================================\n";
}


// ==================== INDIVIDUAL ACTION TESTS ====================

void MonteCarloAITests::testActions()
{
    std::cout
        << "========== ACTION TESTS ==========\n\n";

    MonteCarloAI ai;

    using S = Suit;
    using R = Rank;


    // Royal flush using hero's hole cards.
    // Equity = 100%.

    PlayerObservation strongHand{};

    strongHand.stage = GameStage::River;
    strongHand.communityCardCount = 5;

    strongHand.holeCards =
    {
        Card(S::Spades, R::Ace),
        Card(S::Spades, R::King)
    };

    strongHand.communityCards =
    {
        Card(S::Spades, R::Queen),
        Card(S::Spades, R::Jack),
        Card(S::Spades, R::Ten),
        Card(S::Diamonds, R::Two),
        Card(S::Clubs, R::Three)
    };

    strongHand.pot = 300;
    strongHand.chips = 1000;
    strongHand.opponentChips = 1000;


    // Royal flush on board.
    // Equity = 50%.

    PlayerObservation tiedHand = strongHand;

    tiedHand.holeCards =
    {
        Card(S::Clubs, R::Two),
        Card(S::Diamonds, R::Three)
    };

    tiedHand.communityCards =
    {
        Card(S::Spades, R::Ace),
        Card(S::Spades, R::King),
        Card(S::Spades, R::Queen),
        Card(S::Spades, R::Jack),
        Card(S::Spades, R::Ten)
    };


    // Four aces on board, weak kicker.
    // Equity = approximately 1.8182%.

    PlayerObservation weakHand = tiedHand;

    weakHand.communityCards =
    {
        Card(S::Spades, R::Ace),
        Card(S::Hearts, R::Ace),
        Card(S::Diamonds, R::Ace),
        Card(S::Clubs, R::Ace),
        Card(S::Spades, R::Four)
    };


    // TEST 1 - Check

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canBet = true;
        legal.canFold = true;
        legal.minBet = 20;
        legal.maxBet = 1000;

        checkAction(
            ai,
            "Check with 50% equity",
            tiedHand,
            legal,
            ActionType::Check,
            0
        );
    }


    // TEST 2 - Fold

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.callAmount = 100;

        checkAction(
            ai,
            "Fold with weak hand",
            weakHand,
            legal,
            ActionType::Fold,
            0
        );
    }


    // TEST 3 - Call

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.callAmount = 100;

        checkAction(
            ai,
            "Call with positive EV",
            tiedHand,
            legal,
            ActionType::Call,
            100
        );
    }


    // TEST 4 - Bet

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canBet = true;
        legal.canFold = true;

        legal.minBet = 20;
        legal.maxBet = 1000;

        checkAction(
            ai,
            "Bet with royal flush",
            strongHand,
            legal,
            ActionType::Bet,
            300
        );
    }


    // TEST 5 - Raise

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.canRaise = true;

        legal.callAmount = 100;
        legal.minRaise = 200;
        legal.maxRaise = 1000;

        checkAction(
            ai,
            "Raise with royal flush",
            strongHand,
            legal,
            ActionType::Raise,
            500
        );
    }


    // TEST 6 - Maximum bet

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canBet = true;
        legal.canFold = true;

        legal.minBet = 20;
        legal.maxBet = 80;

        checkAction(
            ai,
            "Maximum bet limit",
            strongHand,
            legal,
            ActionType::Bet,
            80
        );
    }


    // TEST 7 - Minimum bet

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canBet = true;
        legal.canFold = true;

        legal.minBet = 400;
        legal.maxBet = 1000;

        checkAction(
            ai,
            "Minimum bet limit",
            strongHand,
            legal,
            ActionType::Bet,
            400
        );
    }


    // TEST 8 - Maximum raise

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.canRaise = true;

        legal.callAmount = 100;
        legal.minRaise = 200;
        legal.maxRaise = 350;

        checkAction(
            ai,
            "Maximum raise limit",
            strongHand,
            legal,
            ActionType::Raise,
            350
        );
    }


    // TEST 9 - Minimum raise

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.canRaise = true;

        legal.callAmount = 100;
        legal.minRaise = 600;
        legal.maxRaise = 1000;

        checkAction(
            ai,
            "Minimum raise limit",
            strongHand,
            legal,
            ActionType::Raise,
            600
        );
    }


    // TEST 10 - Check when bet is unavailable

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canFold = true;

        checkAction(
            ai,
            "Check when bet is unavailable",
            strongHand,
            legal,
            ActionType::Check,
            0
        );
    }


    // TEST 11 - Call when raise is unavailable

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;

        legal.callAmount = 100;

        checkAction(
            ai,
            "Call when raise is unavailable",
            strongHand,
            legal,
            ActionType::Call,
            100
        );
    }


    // TEST 12 - Short all-in bet

    {
        LegalActions legal{};

        legal.canCheck = true;
        legal.canBet = true;
        legal.canFold = true;

        legal.minBet = 5;
        legal.maxBet = 5;

        checkAction(
            ai,
            "Short all-in bet",
            strongHand,
            legal,
            ActionType::Bet,
            5
        );
    }


    // TEST 13 - Short all-in raise

    {
        LegalActions legal{};

        legal.canCall = true;
        legal.canFold = true;
        legal.canRaise = true;

        legal.callAmount = 100;
        legal.minRaise = 120;
        legal.maxRaise = 120;

        checkAction(
            ai,
            "Short all-in raise",
            strongHand,
            legal,
            ActionType::Raise,
            120
        );
    }


    // TEST 14 - Raise without facing a bet

    {
        PlayerObservation preflop = strongHand;

        preflop.stage = GameStage::Preflop;
        preflop.communityCardCount = 0;
        preflop.pot = 40;

        preflop.holeCards =
        {
            Card(S::Spades, R::Ace),
            Card(S::Hearts, R::Ace)
        };

        LegalActions legal{};

        legal.canCheck = true;
        legal.canFold = true;
        legal.canRaise = true;

        legal.callAmount = 0;
        legal.minRaise = 20;
        legal.maxRaise = 1000;

        Action action = ai.getAction(preflop, legal);

        require(
            action.type == ActionType::Raise &&
            action.amount >= legal.minRaise &&
            action.amount <= legal.maxRaise,
            "Preflop big blind raise failed"
        );

        std::cout
            << "[PASS] Preflop big blind raise"
            << " | Amount: " << action.amount << '\n';
    }

    std::cout << "\nAll action tests passed.\n";
}


// ==================== BENCHMARK ====================

void MonteCarloAITests::benchmark()
{
    const std::size_t hardwareThreads =
        (std::max)(
            1u,
            std::thread::hardware_concurrency()
            );

    // Limit initial parallel test to eight threads.

    const std::size_t parallelThreads =
        (std::min)(
            hardwareThreads,
            std::size_t{ 8 }
            );

    std::cout
        << "\nHardware threads: "
        << hardwareThreads << '\n';


    // Phase 1 - Single-thread stability test.

    executeBenchmark(10, 1);


    // Phase 2 - Parallel benchmark.

    executeBenchmark(1000, 32);


    // Phase 3 - Larger statistical analysis.
    // Uncomment after the initial tests pass.

    // executeBenchmark(1000, parallelThreads);
    // executeBenchmark(10000, parallelThreads);
}
