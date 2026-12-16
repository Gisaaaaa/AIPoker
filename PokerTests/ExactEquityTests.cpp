
#include "ExactEquityTests.h"
#include "ExactEquityCalculator.h"
#include "MonteCarloEquityCalculator.h"
#include "EquityResult.h"
#include "Card.h"

#include <iostream>
#include <iomanip>
#include <array>
#include <span>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <cstdint>

namespace
{
    using Clock = std::chrono::steady_clock;
    using S = Suit;
    using R = Rank;


    // COMMON TEST DATA

    const std::array<Card, 2> sampleHoleCards
    {
        Card(S::Spades, R::Ace),
        Card(S::Spades, R::King)
    };

    const std::array<Card, 5> sampleBoard
    {
        Card(S::Hearts, R::Ace),
        Card(S::Clubs, R::Nine),
        Card(S::Diamonds, R::Four),
        Card(S::Clubs, R::Seven),
        Card(S::Hearts, R::Jack)
    };

    struct StageInfo
    {
        const char* name;
        std::size_t boardSize;
        std::uint64_t combinations;
        int repetitions;
    };

    constexpr std::array<StageInfo, 3> stages
    { {
        { "Flop",  3, 1'070'190, 3 },
        { "Turn",  4,    45'540, 50 },
        { "River", 5,       990, 1000 }
    } };


    // TEST UTILITIES

    void require(bool condition, const std::string& message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    template<typename Function>
    void expectException(
        const std::string& name,
        Function function)
    {
        try
        {
            function();
        }
        catch (const std::logic_error&)
        {
            std::cout << "[PASS] " << name << '\n';
            return;
        }

        throw std::runtime_error(
            "[FAIL] " + name + " - exception expected"
        );
    }

    bool sameResult(
        const EquityResult& first,
        const EquityResult& second)
    {
        return first.wins == second.wins &&
            first.losses == second.losses &&
            first.ties == second.ties;
    }

    void printResult(const EquityResult& result)
    {
        std::cout
            << std::fixed << std::setprecision(6)
            << "  Wins:         " << result.wins << '\n'
            << "  Losses:       " << result.losses << '\n'
            << "  Ties:         " << result.ties << '\n'
            << "  Combinations: " << result.getTotalSimulations() << '\n'
            << "  Equity:       " << result.getEquity() * 100.0 << "%\n";
    }

    void checkExact(
        const std::string& name,
        const std::array<Card, 2>& holeCards,
        std::span<const Card> board,
        const EquityResult& expected)
    {
        EquityResult result =
            ExactEquityCalculator::calculate(
                holeCards,
                board
            );

        double expectedEquity =
            (expected.wins + expected.ties * 0.5) /
            expected.getTotalSimulations();

        bool passed =
            sameResult(result, expected) &&
            std::isfinite(result.getEquity()) &&
            std::abs(result.getEquity() - expectedEquity) < 1e-12;

        std::cout
            << (passed ? "[PASS] " : "[FAIL] ")
            << name << '\n';

        printResult(result);

        std::cout
            << "  Expected wins:   " << expected.wins << '\n'
            << "  Expected losses: " << expected.losses << '\n'
            << "  Expected ties:   " << expected.ties << '\n'
            << "  Expected equity: "
            << expectedEquity * 100.0 << "%\n\n";

        require(passed, name + " failed");
    }
}


// RUN ALL TESTS

void ExactEquityTests::runAll()
{
    std::cout
        << "========================================\n"
        << "          EXACT EQUITY TESTS\n"
        << "========================================\n\n";

    testValidation();
    testAccuracy();
    testMonteCarloComparison();
    benchmark();

    std::cout
        << "\n========================================\n"
        << "          ALL TESTS PASSED\n"
        << "========================================\n";
}


// VALIDATION TESTS

void ExactEquityTests::testValidation()
{
    std::cout << "========== VALIDATION TESTS ==========\n\n";

    const auto& holeCards = sampleHoleCards;

    expectException("Unsupported preflop", [&]()
        {
            ExactEquityCalculator::calculate(holeCards, {});
        });

    expectException("Invalid board size - 1", [&]()
        {
            ExactEquityCalculator::calculate(
                holeCards,
                std::span<const Card>(sampleBoard.data(), 1)
            );
        });

    expectException("Invalid board size - 2", [&]()
        {
            ExactEquityCalculator::calculate(
                holeCards,
                std::span<const Card>(sampleBoard.data(), 2)
            );
        });

    expectException("Invalid board size - 6", [&]()
        {
            std::array<Card, 6> board
            {
                Card(S::Clubs, R::Two),
                Card(S::Clubs, R::Three),
                Card(S::Clubs, R::Four),
                Card(S::Clubs, R::Five),
                Card(S::Clubs, R::Six),
                Card(S::Clubs, R::Seven)
            };

            ExactEquityCalculator::calculate(holeCards, board);
        });

    expectException("Duplicate hole cards", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(S::Spades, R::Ace),
                Card(S::Spades, R::Ace)
            };

            ExactEquityCalculator::calculate(
                invalidHoleCards,
                sampleBoard
            );
        });

    expectException("Duplicate community cards", [&]()
        {
            std::array<Card, 3> board
            {
                Card(S::Clubs, R::Two),
                Card(S::Clubs, R::Two),
                Card(S::Clubs, R::King)
            };

            ExactEquityCalculator::calculate(holeCards, board);
        });

    expectException("Duplicate between hand and board", [&]()
        {
            std::array<Card, 3> board
            {
                Card(S::Spades, R::Ace),
                Card(S::Clubs, R::Two),
                Card(S::Clubs, R::King)
            };

            ExactEquityCalculator::calculate(holeCards, board);
        });

    expectException("Invalid suit", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(static_cast<Suit>(4), R::Ace),
                Card(S::Spades, R::King)
            };

            ExactEquityCalculator::calculate(
                invalidHoleCards,
                sampleBoard
            );
        });

    expectException("Invalid rank", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(S::Spades, static_cast<Rank>(15)),
                Card(S::Spades, R::King)
            };

            ExactEquityCalculator::calculate(
                invalidHoleCards,
                sampleBoard
            );
        });

    std::cout << "\nAll validation tests passed.\n\n";
}


// ACCURACY TESTS

void ExactEquityTests::testAccuracy()
{
    std::cout << "========== ACCURACY TESTS ==========\n\n";


    // TEST 1 - Unbeatable royal flush on flop

    {
        std::array<Card, 2> holeCards
        {
            Card(S::Spades, R::Ace),
            Card(S::Spades, R::King)
        };

        std::array<Card, 3> board
        {
            Card(S::Spades, R::Queen),
            Card(S::Spades, R::Jack),
            Card(S::Spades, R::Ten)
        };

        checkExact(
            "Unbeatable royal flush on flop",
            holeCards,
            board,
            EquityResult{ 1'070'190, 0, 0 }
        );
    }


    // TEST 2 - Royal flush on board

    {
        std::array<Card, 2> holeCards
        {
            Card(S::Clubs, R::Two),
            Card(S::Diamonds, R::Three)
        };

        std::array<Card, 5> board
        {
            Card(S::Spades, R::Ace),
            Card(S::Spades, R::King),
            Card(S::Spades, R::Queen),
            Card(S::Spades, R::Jack),
            Card(S::Spades, R::Ten)
        };

        checkExact(
            "Royal flush on board",
            holeCards,
            board,
            EquityResult{ 0, 0, 990 }
        );
    }


    // TEST 3 - Four aces on turn, king kicker

    {
        std::array<Card, 2> holeCards
        {
            Card(S::Spades, R::King),
            Card(S::Hearts, R::Queen)
        };

        std::array<Card, 4> board
        {
            Card(S::Spades, R::Ace),
            Card(S::Hearts, R::Ace),
            Card(S::Diamonds, R::Ace),
            Card(S::Clubs, R::Ace)
        };

        checkExact(
            "Four aces on turn with king kicker",
            holeCards,
            board,
            EquityResult{ 37'023, 0, 8'517 }
        );
    }


    // TEST 4 - Four aces on river, weak kicker

    {
        std::array<Card, 2> holeCards
        {
            Card(S::Clubs, R::Two),
            Card(S::Diamonds, R::Three)
        };

        std::array<Card, 5> board
        {
            Card(S::Spades, R::Ace),
            Card(S::Hearts, R::Ace),
            Card(S::Diamonds, R::Ace),
            Card(S::Clubs, R::Ace),
            Card(S::Spades, R::Four)
        };

        checkExact(
            "Four aces on river with weak kicker",
            holeCards,
            board,
            EquityResult{ 0, 954, 36 }
        );
    }


    // TEST 5 - All three outcomes are possible

    {
        std::array<Card, 2> holeCards
        {
            Card(S::Spades, R::Queen),
            Card(S::Clubs, R::Two)
        };

        std::array<Card, 5> board
        {
            Card(S::Spades, R::Ace),
            Card(S::Hearts, R::Ace),
            Card(S::Diamonds, R::Ace),
            Card(S::Clubs, R::Ace),
            Card(S::Spades, R::Four)
        };

        checkExact(
            "Four aces on river with queen kicker",
            holeCards,
            board,
            EquityResult{ 703, 170, 117 }
        );
    }


    // TEST 6 - Check total combinations

    for (const auto& stage : stages)
    {
        std::span<const Card> board(
            sampleBoard.data(),
            stage.boardSize
        );

        EquityResult result =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                board
            );

        require(
            result.getTotalSimulations() == stage.combinations,
            std::string(stage.name) + " - incorrect combination count"
        );

        std::cout
            << "[PASS] " << stage.name
            << " combination count: "
            << result.getTotalSimulations()
            << '\n';
    }


    // TEST 7 - Deterministic result

    {
        EquityResult first =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                sampleBoard
            );

        EquityResult second =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                sampleBoard
            );

        require(
            sameResult(first, second),
            "Exact calculation is not deterministic"
        );

        std::cout << "[PASS] Deterministic result\n";
    }


    // TEST 8 - Card order independence

    for (const auto& stage : stages)
    {
        auto reversedHoleCards = sampleHoleCards;
        auto reversedBoard = sampleBoard;

        std::reverse(
            reversedHoleCards.begin(),
            reversedHoleCards.end()
        );

        std::reverse(
            reversedBoard.begin(),
            reversedBoard.begin() + stage.boardSize
        );

        EquityResult original =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                std::span<const Card>(
                    sampleBoard.data(),
                    stage.boardSize
                )
            );

        EquityResult reversed =
            ExactEquityCalculator::calculate(
                reversedHoleCards,
                std::span<const Card>(
                    reversedBoard.data(),
                    stage.boardSize
                )
            );

        require(
            sameResult(original, reversed),
            std::string(stage.name) + " - card order affects result"
        );

        std::cout
            << "[PASS] " << stage.name
            << " card order independence\n";
    }

    std::cout << "\nAll accuracy tests passed.\n\n";
}


// EXACT VS MONTE CARLO

void ExactEquityTests::testMonteCarloComparison()
{
    std::cout << "========== MONTE CARLO COMPARISON ==========\n\n";

    MonteCarloEquityCalculator monteCarlo;

    constexpr std::uint64_t simulations = 1'000'000;
    constexpr double tolerance = 0.003;

    for (const auto& stage : stages)
    {
        std::span<const Card> board(
            sampleBoard.data(),
            stage.boardSize
        );

        EquityResult exact =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                board
            );

        EquityResult estimated =
            monteCarlo.calculate(
                sampleHoleCards,
                board,
                simulations
            );

        double equityError = std::abs(
            exact.getEquity() - estimated.getEquity()
        );

        double winError = std::abs(
            exact.getWinProbability() -
            estimated.getWinProbability()
        );

        double lossError = std::abs(
            exact.getLossProbability() -
            estimated.getLossProbability()
        );

        double tieError = std::abs(
            exact.getTieProbability() -
            estimated.getTieProbability()
        );

        bool passed =
            exact.getTotalSimulations() == stage.combinations &&
            estimated.getTotalSimulations() == simulations &&
            equityError <= tolerance &&
            winError <= tolerance &&
            lossError <= tolerance &&
            tieError <= tolerance;

        std::cout
            << (passed ? "[PASS] " : "[FAIL] ")
            << stage.name << '\n';

        std::cout
            << std::fixed << std::setprecision(6)
            << "  Exact equity:       "
            << exact.getEquity() * 100.0 << "%\n"
            << "  Monte Carlo equity: "
            << estimated.getEquity() * 100.0 << "%\n"
            << "  Equity error:       "
            << equityError * 100.0 << " pp\n"
            << "  Win error:          "
            << winError * 100.0 << " pp\n"
            << "  Loss error:         "
            << lossError * 100.0 << " pp\n"
            << "  Tie error:          "
            << tieError * 100.0 << " pp\n\n";

        require(
            passed,
            std::string(stage.name) + " Monte Carlo comparison failed"
        );
    }

    std::cout << "All comparison tests passed.\n\n";
}


// PERFORMANCE BENCHMARK

void ExactEquityTests::benchmark()
{
    std::cout << "========== PERFORMANCE BENCHMARK ==========\n\n";

    constexpr std::size_t trials = 5;

    for (const auto& stage : stages)
    {
        std::span<const Card> board(
            sampleBoard.data(),
            stage.boardSize
        );

        // Warm-up and reference result

        EquityResult reference =
            ExactEquityCalculator::calculate(
                sampleHoleCards,
                board
            );

        std::array<double, trials> measurements{};

        std::cout
            << "------------ "
            << stage.name
            << " ------------\n\n";

        for (std::size_t trial = 0; trial < trials; trial++)
        {
            EquityResult accumulated;

            auto start = Clock::now();

            for (int i = 0; i < stage.repetitions; i++)
            {
                EquityResult result =
                    ExactEquityCalculator::calculate(
                        sampleHoleCards,
                        board
                    );

                accumulated.wins += result.wins;
                accumulated.losses += result.losses;
                accumulated.ties += result.ties;
            }

            auto end = Clock::now();

            require(
                accumulated.wins ==
                reference.wins * stage.repetitions &&
                accumulated.losses ==
                reference.losses * stage.repetitions &&
                accumulated.ties ==
                reference.ties * stage.repetitions,
                "Inconsistent benchmark results"
            );

            double seconds =
                std::chrono::duration<double>(
                    end - start
                ).count();

            measurements[trial] =
                seconds / stage.repetitions;

            std::cout
                << std::fixed << std::setprecision(6)
                << "  Trial " << trial + 1 << ": "
                << measurements[trial] * 1000.0
                << " ms/calculation\n";
        }

        std::sort(
            measurements.begin(),
            measurements.end()
        );

        double median = measurements[trials / 2];

        require(median > 0.0, "Invalid benchmark duration");

        double milliseconds = median * 1000.0;

        double combinationsPerSecond =
            stage.combinations / median;

        double nanosecondsPerCombination =
            median * 1'000'000'000.0 /
            stage.combinations;

        double calculationsPerSecond = 1.0 / median;

        std::cout
            << "\n  RESULTS\n"
            << "  -------------------------------\n";

        printResult(reference);

        std::cout
            << "  Repetitions:       "
            << stage.repetitions << '\n'
            << "  Trials:            "
            << trials << '\n'
            << "  Median time:       "
            << milliseconds << " ms\n"
            << "  Best time:         "
            << measurements.front() * 1000.0 << " ms\n"
            << "  Worst time:        "
            << measurements.back() * 1000.0 << " ms\n"
            << "  Combinations/sec:  "
            << std::setprecision(0)
            << combinationsPerSecond << '\n'
            << "  ns/combination:    "
            << std::setprecision(2)
            << nanosecondsPerCombination << '\n'
            << "  Calculations/sec:  "
            << calculationsPerSecond << '\n'
            << "\n\n";
    }
}
