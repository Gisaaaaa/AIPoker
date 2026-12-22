#include "MonteCarloAIMatchTests.h"
#include "MonteCarloAI.h"
#include "PokerAI.h"
#include "PokerGame.h"
#include "PokerMath.h"
#include "EquityCalculator.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <future>
#include <functional>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using U64 = std::uint64_t;
    using Clock = std::chrono::steady_clock;

    constexpr int STARTING_CHIPS = 1000;
    constexpr int SB = 10;
    constexpr int BB = 20;

    constexpr int GAMES = 1000;

    constexpr int MAX_HANDS = 10000;
    constexpr int MAX_ACTIONS = 10000;


    // ==================== MONTE CARLO AI V1 ====================

    class MonteCarloAI_V1 : public PokerAI
    {
        static constexpr U64 numberOfSimulations = 1000000;

        EquityCalculator calculator{ numberOfSimulations };


        static int calculateBetAmount(
            double equity,
            int pot,
            const LegalActions& legal)
        {
            double amount;

            if (equity < .75)
                amount = pot * .5;

            else if (equity < .9)
                amount = pot * .75;

            else
                amount = pot;


            return static_cast<int>(
                std::clamp(
                    amount,
                    double(legal.minBet),
                    double(legal.maxBet)
                )
                );
        }


        static int calculateRaiseAmount(
            double equity,
            int pot,
            const LegalActions& legal)
        {
            double fraction;

            if (equity < .8)
                fraction = .5;

            else if (equity < .9)
                fraction = .75;

            else
                fraction = 1.0;


            int potAfterCall = pot + legal.callAmount;

            int amount = static_cast<int>(
                legal.callAmount + potAfterCall * fraction
                );


            return std::clamp(
                amount,
                legal.minRaise,
                legal.maxRaise
            );
        }


    public:

        Action getAction(
            const PlayerObservation& obs,
            const LegalActions& legal) override
        {
            double equity = calculator.calculate(
                obs.holeCards,
                std::span<const Card>(
                    obs.communityCards.data(),
                    obs.communityCardCount
                )
            ).getEquity();


            if (legal.callAmount > 0)
            {
                if (legal.canRaise && equity >= .7)
                {
                    return {
                        ActionType::Raise,
                        calculateRaiseAmount(
                            equity, obs.pot, legal)
                    };
                }


                if (legal.canCall &&
                    PokerMath::calculateCallExpectedValue(
                        equity,
                        obs.pot,
                        legal.callAmount
                    ) >= 0)
                {
                    return {
                        ActionType::Call,
                        legal.callAmount
                    };
                }


                if (legal.canFold)
                    return { ActionType::Fold, 0 };
            }

            else
            {
                if (legal.canRaise && equity >= .7)
                {
                    return {
                        ActionType::Raise,
                        calculateRaiseAmount(
                            equity, obs.pot, legal)
                    };
                }


                if (legal.canBet && equity >= .6)
                {
                    return {
                        ActionType::Bet,
                        calculateBetAmount(
                            equity, obs.pot, legal)
                    };
                }


                if (legal.canCheck)
                    return { ActionType::Check, 0 };
            }


            throw std::logic_error(
                "V1: No supported legal action"
            );
        }
    };


    // ==================== UTILITIES ====================

    void require(bool ok, const std::string& message)
    {
        if (!ok)
            throw std::runtime_error(message);
    }


    double mean(double sum, U64 n)
    {
        return n ? sum / n : 0.0;
    }


    double percent(U64 n, U64 total)
    {
        return mean(100.0 * n, total);
    }


    // ==================== DECISION STATISTICS ====================

    struct DecisionStats
    {
        std::array<U64, 5> actions{};

        std::array<U64, 4> streetCount{};
        std::array<double, 4> streetTime{};

        std::array<double, 5> actionChips{};


        U64 count = 0;

        U64 allIns = 0;
        U64 aggressiveAllIns = 0;
        U64 effectiveAllIns = 0;

        double raiseExtra = 0;
        double aggressiveStackPercent = 0;

        double timeMs = 0;
        double maxMs = 0;


        void add(
            const Action& action,
            const PlayerObservation& obs,
            const LegalActions& legal,
            double ms)
        {
            const auto a =
                static_cast<std::size_t>(action.type);

            const auto s =
                static_cast<std::size_t>(obs.stage) - 1;


            require(
                a < actions.size() &&
                s < streetCount.size(),
                "Bad statistics index"
            );


            ++actions[a];
            actionChips[a] += action.amount;

            ++count;

            ++streetCount[s];
            streetTime[s] += ms;

            timeMs += ms;
            maxMs = (std::max)(maxMs, ms);


            bool allIn =
                action.amount > 0 &&
                action.amount == obs.chips;


            if (allIn)
                ++allIns;


            if (action.type == ActionType::Bet ||
                action.type == ActionType::Raise)
            {
                if (allIn)
                    ++aggressiveAllIns;


                int additional =
                    action.type == ActionType::Raise
                    ? action.amount - legal.callAmount
                    : action.amount;


                if (additional >= obs.opponentChips)
                    ++effectiveAllIns;


                aggressiveStackPercent +=
                    100.0 * action.amount / obs.chips;


                if (action.type == ActionType::Raise)
                    raiseExtra += additional;
            }
        }


        void merge(const DecisionStats& x)
        {
            for (std::size_t i = 0;
                i < actions.size(); ++i)
            {
                actions[i] += x.actions[i];
                actionChips[i] += x.actionChips[i];
            }


            for (std::size_t i = 0;
                i < streetCount.size(); ++i)
            {
                streetCount[i] += x.streetCount[i];
                streetTime[i] += x.streetTime[i];
            }


            count += x.count;

            allIns += x.allIns;
            aggressiveAllIns += x.aggressiveAllIns;
            effectiveAllIns += x.effectiveAllIns;

            raiseExtra += x.raiseExtra;

            aggressiveStackPercent +=
                x.aggressiveStackPercent;

            timeMs += x.timeMs;
            maxMs = (std::max)(maxMs, x.maxMs);
        }
    };


    // ==================== MATCH STATISTICS ====================

    struct Stats
    {
        U64 games = 0;
        U64 hands = 0;
        U64 splits = 0;
        U64 folds = 0;
        U64 showdowns = 0;


        // Index 0 = V1
        // Index 1 = V2

        std::array<U64, 2> wins{};
        std::array<U64, 2> handWins{};
        std::array<U64, 2> foldWins{};
        std::array<U64, 2> showdownWins{};

        std::array<U64, 2> firstDealer{};
        std::array<U64, 2> winsAsFirstDealer{};

        std::array<std::int64_t, 2> profit{};

        std::array<DecisionStats, 2> decisions{};


        void merge(const Stats& x)
        {
            games += x.games;
            hands += x.hands;
            splits += x.splits;
            folds += x.folds;
            showdowns += x.showdowns;


            for (int i = 0; i < 2; ++i)
            {
                wins[i] += x.wins[i];
                handWins[i] += x.handWins[i];
                foldWins[i] += x.foldWins[i];
                showdownWins[i] += x.showdownWins[i];

                firstDealer[i] += x.firstDealer[i];

                winsAsFirstDealer[i] +=
                    x.winsAsFirstDealer[i];

                profit[i] += x.profit[i];

                decisions[i].merge(x.decisions[i]);
            }
        }
    };


    // ==================== CHIP CONSERVATION ====================

    void checkChips(const PokerGame& game)
    {
        const auto& s = game.getState();


        require(
            s.players[0].getChips() >= 0 &&
            s.players[1].getChips() >= 0 &&
            s.getPot() >= 0,
            "Negative chips"
        );


        require(
            s.players[0].getChips() +
            s.players[1].getChips() +
            s.getPot() == 2 * STARTING_CHIPS,
            "Chip conservation"
        );
    }


    // ==================== BENCHMARK WORKER ====================

    Stats worker(
        int first,
        int step,
        int games,
        std::atomic<int>& completed,
        std::mutex& outputMutex)
    {
        Stats result;


        for (int g = first; g < games; g += step)
        {
            PokerGame game(STARTING_CHIPS, SB, BB);

            MonteCarloAI_V1 v1;
            MonteCarloAI v2;

            std::array<PokerAI*, 2> bots{
                &v1,
                &v2
            };


            // Alternate starting positions.

            const int v2Seat = g % 2;


            auto versionOf = [v2Seat](int seat)
                {
                    return seat == v2Seat ? 1 : 0;
                };


            int firstDealerVersion = -1;
            int hands = 0;


            while (!game.isGameOver())
            {
                require(
                    ++hands <= MAX_HANDS,
                    "Hand limit"
                );


                game.startHand();

                ++result.hands;

                checkChips(game);


                if (hands == 1)
                {
                    firstDealerVersion = versionOf(
                        game.getState().dealerIndex
                    );

                    ++result.firstDealer[firstDealerVersion];
                }


                int actions = 0;


                while (!game.isHandFinished())
                {
                    require(
                        ++actions <= MAX_ACTIONS,
                        "Action limit"
                    );


                    int seat =
                        game.getState().currentPlayerIndex;


                    require(
                        seat == 0 || seat == 1,
                        "Invalid current player"
                    );


                    int version = versionOf(seat);


                    auto obs =
                        game.getPlayerObservation(seat);

                    auto legal =
                        game.getLegalActions();


                    auto start = Clock::now();


                    Action action =
                        bots[version]->getAction(obs, legal);


                    double ms =
                        std::chrono::duration<
                        double,
                        std::milli
                        >(Clock::now() - start).count();


                    require(
                        game.isActionLegal(action),
                        "Illegal action by V" +
                        std::to_string(version + 1)
                    );


                    result.decisions[version].add(
                        action,
                        obs,
                        legal,
                        ms
                    );


                    game.applyAction(action);

                    checkChips(game);
                }


                // Hand results

                const auto& r = game.getLastHandResult();


                require(
                    r.valid &&
                    r.payouts[0] + r.payouts[1] == r.pot &&
                    game.getState().getPot() == 0,
                    "Pot payout"
                );


                if (r.endedByFold)
                    ++result.folds;
                else
                    ++result.showdowns;


                if (r.isSplitPot)
                {
                    require(
                        r.winnerIndex == -1 &&
                        !r.endedByFold &&
                        std::abs(
                            r.payouts[0] - r.payouts[1]
                        ) <= 1 &&
                        r.handValues[0] == r.handValues[1],
                        "Split pot"
                    );


                    ++result.splits;
                }

                else
                {
                    require(
                        r.winnerIndex == 0 ||
                        r.winnerIndex == 1,
                        "Invalid winner"
                    );


                    int winner = r.winnerIndex;


                    require(
                        r.payouts[winner] == r.pot &&
                        r.payouts[1 - winner] == 0,
                        "Winner payout"
                    );


                    int version = versionOf(winner);

                    ++result.handWins[version];


                    if (r.endedByFold)
                    {
                        require(
                            game.getState()
                            .players[1 - winner]
                            .isFolded(),
                            "Fold winner"
                        );


                        ++result.foldWins[version];
                    }

                    else
                    {
                        require(
                            r.handValues[winner] >
                            r.handValues[1 - winner],
                            "Showdown winner"
                        );


                        ++result.showdownWins[version];
                    }
                }
            }


            // Game results

            const int v2Chips =
                game.getState().players[v2Seat].getChips();


            require(
                v2Chips == 0 ||
                v2Chips == 2 * STARTING_CHIPS,
                "Final stack"
            );


            const int winningVersion =
                v2Chips > 0 ? 1 : 0;


            ++result.games;

            ++result.wins[winningVersion];


            if (winningVersion == firstDealerVersion)
            {
                ++result.winsAsFirstDealer[winningVersion];
            }


            result.profit[1] +=
                v2Chips - STARTING_CHIPS;

            result.profit[0] +=
                STARTING_CHIPS - v2Chips;


            // Progress

            int n = ++completed;


            if (n % 100 == 0 || n == games)
            {
                std::lock_guard<std::mutex> lock(
                    outputMutex
                );


                std::cout
                    << "Completed "
                    << n << " / " << games
                    << '\n'
                    << std::flush;
            }
        }

        return result;
    }


    // ==================== PRINT PLAYER STATISTICS ====================

    void printPlayer(const Stats& s, int i)
    {
        const auto& d = s.decisions[i];

        U64 aggressive =
            d.actions[3] + d.actions[4];


        const char* names[] = {
            "Fold",
            "Check",
            "Call",
            "Bet",
            "Raise"
        };


        const char* streets[] = {
            "Preflop",
            "Flop",
            "Turn",
            "River"
        };


        std::cout
            << "\n========================================\n"
            << "         MONTE CARLO AI V" << i + 1
            << "\n========================================\n";


        std::cout
            << "\n========== MATCH RESULTS ==========\n\n"

            << "Game wins: "
            << s.wins[i] << " ("
            << percent(s.wins[i], s.games)
            << "%)\n"

            << "Hand wins: "
            << s.handWins[i] << " ("
            << percent(s.handWins[i], s.hands)
            << "%)\n"

            << "Win by fold: "
            << s.foldWins[i] << '\n'

            << "Win at showdown: "
            << s.showdownWins[i] << '\n'

            << "Started as dealer: "
            << s.firstDealer[i] << '\n'

            << "Win rate when first dealer: "
            << percent(
                s.winsAsFirstDealer[i],
                s.firstDealer[i]
            )
            << "%\n"

            << "Net profit: "
            << s.profit[i] << " chips\n"

            << "BB/100: "
            << 100.0 * s.profit[i] /
            (BB * double(s.hands))
            << '\n';


        std::cout
            << "\n========== ACTION STATISTICS ==========\n\n";


        for (int a = 0; a < 5; ++a)
        {
            std::cout
                << names[a] << ": "
                << d.actions[a] << " ("
                << percent(d.actions[a], d.count)
                << "%)\n";
        }


        std::cout
            << "\n========== BET SIZING AND ALL-IN ==========\n\n"

            << "Average bet: "
            << mean(d.actionChips[3], d.actions[3])
            << " chips\n"

            << "Average raise contribution: "
            << mean(d.actionChips[4], d.actions[4])
            << " chips\n"

            << "Average raise above call: "
            << mean(d.raiseExtra, d.actions[4])
            << " chips\n"

            << "Average aggressive investment: "
            << mean(
                d.aggressiveStackPercent,
                aggressive
            )
            << "% of stack\n"

            << "All-in actions: "
            << d.allIns << '\n'

            << "Aggressive all-ins: "
            << d.aggressiveAllIns << " ("
            << percent(
                d.aggressiveAllIns,
                aggressive
            )
            << "% of bet/raise)\n"

            << "Aggression covering opponent: "
            << d.effectiveAllIns << " ("
            << percent(
                d.effectiveAllIns,
                aggressive
            )
            << "% of bet/raise)\n";


        std::cout
            << "\n========== PERFORMANCE ==========\n\n"

            << "Decisions: "
            << d.count << '\n'

            << "Average decision: "
            << mean(d.timeMs, d.count)
            << " ms\n"

            << "Maximum decision: "
            << d.maxMs << " ms\n";


        std::cout
            << "\n========== TIME BY STREET ==========\n\n";


        for (int sIdx = 0; sIdx < 4; ++sIdx)
        {
            std::cout
                << streets[sIdx] << ": "
                << d.streetCount[sIdx]
                << " decisions"

                << " | Average: "
                << mean(
                    d.streetTime[sIdx],
                    d.streetCount[sIdx]
                )
                << " ms\n";
        }
    }
}


// ==================== RUN BENCHMARK ====================

void MonteCarloAIMatchTests::runAll()
{
    int threads = (std::min)(
        GAMES,
        (std::max)(
            1,
            int(std::thread::hardware_concurrency())
            )
        );


    std::cout
        << "========================================\n"
        << "       MONTE CARLO AI V1 VS V2\n"
        << "========================================\n\n"

        << "Games: " << GAMES << '\n'
        << "Threads: " << threads << '\n'
        << "Starting chips: " << STARTING_CHIPS << '\n'
        << "Blinds: " << SB << "/" << BB << "\n\n";


    std::atomic<int> completed{ 0 };

    std::mutex outputMutex;

    std::vector<std::future<Stats>> jobs;


    auto start = Clock::now();


    for (int t = 0; t < threads; ++t)
    {
        jobs.push_back(
            std::async(
                std::launch::async,
                worker,
                t,
                threads,
                GAMES,
                std::ref(completed),
                std::ref(outputMutex)
            )
        );
    }


    Stats result;


    for (auto& job : jobs)
        result.merge(job.get());


    double seconds =
        std::chrono::duration<double>(
            Clock::now() - start
        ).count();


    // Final validation

    require(
        result.games == GAMES &&
        result.wins[0] + result.wins[1] == result.games,
        "Game count"
    );


    require(
        result.firstDealer[0] +
        result.firstDealer[1] == result.games,
        "Dealer count"
    );


    require(
        result.handWins[0] +
        result.handWins[1] +
        result.splits == result.hands,
        "Hand count"
    );


    require(
        result.folds +
        result.showdowns == result.hands,
        "Hand finish count"
    );


    require(
        result.profit[0] + result.profit[1] == 0,
        "Net profit"
    );


    // Print results

    std::cout
        << std::fixed
        << std::setprecision(3);


    printPlayer(result, 0);
    printPlayer(result, 1);


    U64 actions =
        result.decisions[0].count +
        result.decisions[1].count;


    std::cout
        << "\n========== SUMMARY ==========\n\n"

        << "Completed games: "
        << result.games << '\n'

        << "Total hands: "
        << result.hands << '\n'

        << "Split hands: "
        << result.splits << '\n'

        << "Hands ending with fold: "
        << result.folds << '\n'

        << "Showdowns: "
        << result.showdowns << '\n'

        << "Average hands/game: "
        << mean(double(result.hands), result.games)
        << '\n'

        << "Total actions: "
        << actions << '\n'

        << "Time: "
        << seconds << " seconds\n"

        << "Games/sec: "
        << result.games / seconds << '\n'

        << "\nIllegal actions: 0\n"
        << "Chip conservation: PASSED\n"
        << "Pot payouts: PASSED\n"

        << "\n========================================\n"
        << "       MATCH BENCHMARK PASSED\n"
        << "========================================\n";
}