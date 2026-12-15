
#include "MonteCarloTest.h"
#include "MonteCarloEquityCalculator.h"
#include "Card.h"

#include <iostream>
#include <iomanip>
#include <array>
#include <span>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <string>
#include <cstdint>

namespace
{
    using Clock = std::chrono::steady_clock;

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

    void checkEquity(
        MonteCarloEquityCalculator& calculator,
        const std::string& name,
        const std::array<Card, 2>& holeCards,
        std::span<const Card> board,
        std::uint64_t simulations,
        double expectedEquity,
        double tolerance)
    {
        EquityResult result = calculator.calculate(
            holeCards,
            board,
            simulations
        );

        double equity = result.getEquity();

        double error = std::abs(
            equity - expectedEquity
        );

        bool passed =
            result.getTotalSimulations() == simulations &&
            std::isfinite(equity) &&
            equity >= 0.0 &&
            equity <= 1.0 &&
            error <= tolerance;

        std::cout << std::fixed << std::setprecision(4);

        std::cout
            << (passed ? "[PASS] " : "[FAIL] ")
            << name << '\n';

        std::cout
            << "  Wins:       " << result.wins << '\n'
            << "  Losses:     " << result.losses << '\n'
            << "  Ties:       " << result.ties << '\n'
            << "  Equity:     " << equity * 100.0 << "%\n"
            << "  Expected:   "
            << expectedEquity * 100.0 << "%\n"
            << "  Error:      " << error * 100.0 << " pp\n"
            << '\n';

        require(passed, name + " failed");

        require(
            std::abs(
                result.getWinProbability() +
                result.getLossProbability() +
                result.getTieProbability() - 1.0
            ) < 1e-10,
            "Invalid probability sum"
        );
    }
}


void MonteCarloTest::runAll()
{
    std::cout
        << "========================================\n"
        << "       MONTE CARLO EQUITY TESTS\n"
        << "========================================\n\n";

    testValidation();
    testAccuracy();
    benchmark();

    std::cout
        << "\n========================================\n"
        << "          ALL TESTS PASSED\n"
        << "========================================\n";
}


// VALIDATION TESTS

void MonteCarloTest::testValidation()
{
    std::cout << "========== VALIDATION TESTS ==========\n\n";

    MonteCarloEquityCalculator calculator;

    std::array<Card, 2> holeCards
    {
        Card(Suit::Spades, Rank::Ace),
        Card(Suit::Hearts, Rank::Ace)
    };

    expectException("Zero simulations", [&]()
        {
            calculator.calculate(holeCards, {}, 0);
        });

    expectException("Invalid board size - 1", [&]()
        {
            std::array<Card, 1> board
            {
                Card(Suit::Clubs, Rank::Two)
            };

            calculator.calculate(holeCards, board, 100);
        });

    expectException("Invalid board size - 2", [&]()
        {
            std::array<Card, 2> board
            {
                Card(Suit::Clubs, Rank::Two),
                Card(Suit::Clubs, Rank::Three)
            };

            calculator.calculate(holeCards, board, 100);
        });

    expectException("Invalid board size - 6", [&]()
        {
            std::array<Card, 6> board
            {
                Card(Suit::Clubs, Rank::Two),
                Card(Suit::Clubs, Rank::Three),
                Card(Suit::Clubs, Rank::Four),
                Card(Suit::Clubs, Rank::Five),
                Card(Suit::Clubs, Rank::Six),
                Card(Suit::Clubs, Rank::Seven)
            };

            calculator.calculate(holeCards, board, 100);
        });

    expectException("Duplicate hole cards", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(Suit::Spades, Rank::Ace),
                Card(Suit::Spades, Rank::Ace)
            };

            calculator.calculate(invalidHoleCards, {}, 100);
        });

    expectException("Duplicate community cards", [&]()
        {
            std::array<Card, 3> board
            {
                Card(Suit::Clubs, Rank::Two),
                Card(Suit::Clubs, Rank::Two),
                Card(Suit::Clubs, Rank::King)
            };

            calculator.calculate(holeCards, board, 100);
        });

    expectException("Duplicate between hand and board", [&]()
        {
            std::array<Card, 3> board
            {
                Card(Suit::Spades, Rank::Ace),
                Card(Suit::Clubs, Rank::Two),
                Card(Suit::Clubs, Rank::King)
            };

            calculator.calculate(holeCards, board, 100);
        });

    expectException("Invalid suit", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(static_cast<Suit>(4), Rank::Ace),
                Card(Suit::Hearts, Rank::Ace)
            };

            calculator.calculate(invalidHoleCards, {}, 100);
        });

    expectException("Invalid rank", [&]()
        {
            std::array<Card, 2> invalidHoleCards
            {
                Card(Suit::Spades, static_cast<Rank>(15)),
                Card(Suit::Hearts, Rank::Ace)
            };

            calculator.calculate(invalidHoleCards, {}, 100);
        });

    std::cout << "\nAll validation tests passed.\n\n";
}


// ACCURACY TESTS

void MonteCarloTest::testAccuracy()
{
    std::cout << "========== ACCURACY TESTS ==========\n\n";

    MonteCarloEquityCalculator calculator;

    constexpr std::uint64_t simulations = 1'000'000;


    // TEST 1 - Unbeatable royal flush on flop

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Spades, Rank::Ace),
            Card(Suit::Spades, Rank::King)
        };

        std::array<Card, 3> board
        {
            Card(Suit::Spades, Rank::Queen),
            Card(Suit::Spades, Rank::Jack),
            Card(Suit::Spades, Rank::Ten)
        };

        checkEquity(
            calculator,
            "Unbeatable royal flush",
            holeCards,
            board,
            simulations,
            1.0,
            0.0
        );
    }


    // TEST 2 - Royal flush on the board

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Clubs, Rank::Two),
            Card(Suit::Diamonds, Rank::Three)
        };

        std::array<Card, 5> board
        {
            Card(Suit::Spades, Rank::Ace),
            Card(Suit::Spades, Rank::King),
            Card(Suit::Spades, Rank::Queen),
            Card(Suit::Spades, Rank::Jack),
            Card(Suit::Spades, Rank::Ten)
        };

        checkEquity(
            calculator,
            "Royal flush on board",
            holeCards,
            board,
            simulations,
            0.5,
            0.0
        );
    }


    // TEST 3 - Pocket aces preflop

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Spades, Rank::Ace),
            Card(Suit::Hearts, Rank::Ace)
        };

        checkEquity(
            calculator,
            "Pocket aces preflop",
            holeCards,
            {},
            simulations,
            0.852,
            0.01
        );
    }


    // TEST 4 - Pocket kings preflop

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Spades, Rank::King),
            Card(Suit::Hearts, Rank::King)
        };

        checkEquity(
            calculator,
            "Pocket kings preflop",
            holeCards,
            {},
            simulations,
            0.824,
            0.01
        );
    }


    // TEST 5 - Seven-deuce offsuit

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Spades, Rank::Seven),
            Card(Suit::Hearts, Rank::Two)
        };

        checkEquity(
            calculator,
            "Seven-deuce offsuit preflop",
            holeCards,
            {},
            simulations,
            0.346,
            0.01
        );
    }


    // TEST 6 - Exact mathematical result on turn

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Spades, Rank::King),
            Card(Suit::Hearts, Rank::Queen)
        };

        std::array<Card, 4> board
        {
            Card(Suit::Spades, Rank::Ace),
            Card(Suit::Hearts, Rank::Ace),
            Card(Suit::Diamonds, Rank::Ace),
            Card(Suit::Clubs, Rank::Ace)
        };

        double winProbability =
            (43.0 / 46.0) *
            (42.0 / 45.0) *
            (41.0 / 44.0);

        double expectedEquity =
            winProbability +
            (1.0 - winProbability) * 0.5;

        checkEquity(
            calculator,
            "Four aces on turn with king kicker",
            holeCards,
            board,
            simulations,
            expectedEquity,
            0.005
        );
    }


    // TEST 7 - Exact mathematical result on river

    {
        std::array<Card, 2> holeCards
        {
            Card(Suit::Clubs, Rank::Two),
            Card(Suit::Diamonds, Rank::Three)
        };

        std::array<Card, 5> board
        {
            Card(Suit::Spades, Rank::Ace),
            Card(Suit::Hearts, Rank::Ace),
            Card(Suit::Diamonds, Rank::Ace),
            Card(Suit::Clubs, Rank::Ace),
            Card(Suit::Spades, Rank::Four)
        };

        double expectedEquity = 18.0 / 990.0;

        checkEquity(
            calculator,
            "Four aces on river with weak kicker",
            holeCards,
            board,
            simulations,
            expectedEquity,
            0.002
        );
    }

    std::cout << "All accuracy tests passed.\n\n";
}


// PERFORMANCE BENCHMARK

void MonteCarloTest::benchmark()
{
    std::cout << "========== PERFORMANCE BENCHMARK ==========\n\n";

    MonteCarloEquityCalculator calculator;

    std::array<Card, 2> holeCards
    {
        Card(Suit::Spades, Rank::Ace),
        Card(Suit::Spades, Rank::King)
    };

    std::array<Card, 5> board
    {
        Card(Suit::Hearts, Rank::Ace),
        Card(Suit::Clubs, Rank::Nine),
        Card(Suit::Diamonds, Rank::Four),
        Card(Suit::Clubs, Rank::Seven),
        Card(Suit::Hearts, Rank::Jack)
    };

    constexpr std::array<std::uint64_t, 6> simulationCounts
    {
        1'000,
        10'000,
        100'000,
        1'000'000,
        10'000'000,
        100'000'000
    };

    constexpr std::array<int, 4> boardSizes
    {
        0, 3, 4, 5
    };

    constexpr std::array<const char*, 4> stageNames
    {
        "Preflop",
        "Flop",
        "Turn",
        "River"
    };

    // Set to false to skip the largest benchmark.

    constexpr bool include100Million = true;

    for (std::size_t stage = 0;
        stage < boardSizes.size();
        stage++)
    {
        std::span<const Card> communityCards(
            board.data(),
            boardSizes[stage]
        );

        std::cout
            << "\n------------ "
            << stageNames[stage]
            << " ------------\n\n";

        // Warm-up

        calculator.calculate(
            holeCards,
            communityCards,
            100'000
        );

        std::cout
            << std::left
            << std::setw(16) << "Simulations"
            << std::setw(16) << "Time (ms)"
            << std::setw(22) << "Simulations/sec"
            << std::setw(14) << "ns/simulation"
            << "Equity\n";

        std::cout << std::string(80, '-') << '\n';

        for (std::uint64_t count : simulationCounts)
        {
            if (!include100Million && count == 100'000'000)
                continue;

            auto start = Clock::now();

            EquityResult result = calculator.calculate(
                holeCards,
                communityCards,
                count
            );

            auto end = Clock::now();

            double seconds =
                std::chrono::duration<double>(
                    end - start
                ).count();

            double milliseconds = seconds * 1000.0;

            double simulationsPerSecond =
                count / seconds;

            double nanosecondsPerSimulation =
                seconds * 1'000'000'000.0 / count;

            require(
                result.getTotalSimulations() == count,
                "Incorrect simulation count"
            );

            std::cout
                << std::fixed
                << std::left
                << std::setw(16) << count
                << std::setw(16) << std::setprecision(3)
                << milliseconds
                << std::setw(22) << std::setprecision(0)
                << simulationsPerSecond
                << std::setw(14) << std::setprecision(2)
                << nanosecondsPerSimulation
                << std::setprecision(4)
                << result.getEquity() * 100.0
                << "%\n";
        }

        std::cout << std::flush;
    }
}
