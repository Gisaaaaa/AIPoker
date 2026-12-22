#include "MonteCarloAIV2Tests.h"
#include "MonteCarloAI.h"
#include "RandomAI.h"
#include "PokerGame.h"
#include "PokerMath.h"
#include "OpponentModeling.h"
#include "OpponentHandRange.h"
#include "ActionLikelihoodEstimator.h"
#include "HandStrengthEstimator.h"
#include "EquityCalculator.h"
#include "EquityUtils.h"
#include "ExactEquityCalculator.h"
#include "HandEvaluator.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <future>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using Clock = std::chrono::steady_clock;
    using S = Suit;
    using R = Rank;
    using U64 = std::uint64_t;

    constexpr int STARTING_CHIPS = 1000;
    constexpr int SB = 10;
    constexpr int BB = 20;

    constexpr int MAX_HANDS = 10000;
    constexpr int MAX_ACTIONS = 10000;

    constexpr int LONG_BENCHMARK_GAMES = 1000;


    const std::array<Card, 2> hero{
        Card(S::Spades, R::Ace),
        Card(S::Hearts, R::King)
    };

    const std::array<Card, 5> board{
        Card(S::Clubs, R::Ace),
        Card(S::Diamonds, R::Seven),
        Card(S::Spades, R::Two),
        Card(S::Hearts, R::Jack),
        Card(S::Clubs, R::Three)
    };


    // ==================== UTILITIES ====================

    void require(bool ok, const std::string& message)
    {
        if (!ok)
            throw std::runtime_error(message);
    }


    void near(
        double actual,
        double expected,
        double tolerance,
        const std::string& message)
    {
        require(
            std::isfinite(actual) &&
            std::abs(actual - expected) <= tolerance,
            message +
            ": actual=" + std::to_string(actual) +
            ", expected=" + std::to_string(expected)
        );
    }


    void pass(const std::string& name)
    {
        std::cout << "[PASS] " << name << '\n';
    }


    bool sameAction(const Action& a, const Action& b)
    {
        return a.type == b.type && a.amount == b.amount;
    }


    std::size_t positiveHands(const OpponentHandRange& range)
    {
        std::size_t count = 0;

        for (const auto& hand : range.getHands())
        {
            if (hand.weight > 0.0)
                ++count;
        }

        return count;
    }


    ActionRecord facing(
        ActionType type,
        GameStage stage,
        int pot,
        int call)
    {
        ActionRecord record{};

        record.action = {
            type,
            type == ActionType::Fold ? 0 :
            type == ActionType::Raise ? 2 * call : call
        };

        record.playerIndex = 1;
        record.stage = stage;
        record.handNumber = 1;

        record.potBeforeAction = pot;
        record.effectivePotBeforeAction = pot;
        record.callAmount = call;

        record.legalActions.canFold = true;
        record.legalActions.canCall = true;
        record.legalActions.canRaise = true;

        record.legalActions.callAmount = call;
        record.legalActions.minRaise = 2 * call;
        record.legalActions.maxRaise = 1000;

        return record;
    }


    // ==================== POKER MATH ====================

    void testMath()
    {
        near(
            PokerMath::calculatePotOdds(100, 50),
            1.0 / 3,
            1e-12,
            "Pot odds"
        );

        near(
            PokerMath::calculateCallExpectedValue(.5, 100, 50),
            25,
            1e-12,
            "Call EV"
        );

        near(
            PokerMath::calculateBetExpectedValue(.6, .3, 100, 50),
            79,
            1e-12,
            "Bet EV"
        );

        near(
            PokerMath::calculateRaiseExpectedValue(
                .6, .3, 100, 100, 50),
            65,
            1e-12,
            "Raise EV"
        );

        near(
            PokerMath::calculateCheckExpectedValue(.375, 100),
            37.5,
            1e-12,
            "Check EV"
        );

        require(
            PokerMath::calculateEffectivePot(
                500, 100, 300, 50) == 350,
            "Uncalled bet"
        );

        near(
            PokerMath::calculateCallExpectedValue(.25, 350, 50),
            50,
            1e-12,
            "Short all-in EV"
        );

        pass("Pot odds, EV and effective pot");
    }


    // ==================== OPPONENT MODEL ====================

    void testModel()
    {
        OpponentModeling model;

        constexpr double prior = .3;

        near(
            model.estimateFoldProbability(
                prior, GameStage::Flop, .25),
            prior,
            1e-12,
            "Prior"
        );

        auto fold = facing(
            ActionType::Fold, GameStage::Flop, 300, 100);

        auto call = facing(
            ActionType::Call, GameStage::Flop, 300, 100);


        for (int i = 0; i < 80; ++i)
            model.recordAction(fold);

        for (int i = 0; i < 20; ++i)
            model.recordAction(call);


        const double expected =
            (80.0 + 10.0 * prior) / 110.0;

        near(
            model.estimateFoldProbability(
                prior, GameStage::Flop, .25),
            expected,
            1e-12,
            "Local fold frequency"
        );


        const double left =
            model.estimateCategoryFoldProbability(prior, 1, 2);

        const double right =
            model.estimateCategoryFoldProbability(prior, 1, 3);


        near(
            model.estimateFoldProbability(
                prior, GameStage::Flop, .30),
            .5 * (left + right),
            1e-12,
            "Interpolation"
        );


        ActionRecord check{};

        check.action = { ActionType::Check, 0 };
        check.stage = GameStage::Flop;

        model.recordAction(check);


        near(
            model.estimateFoldProbability(
                prior, GameStage::Flop, .25),
            expected,
            1e-12,
            "Check is not facing bet"
        );


        model.reset();

        near(
            model.estimateFoldProbability(
                prior, GameStage::Flop, .25),
            prior,
            1e-12,
            "Reset model"
        );

        pass("Opponent learning, interpolation and reset");
    }


    // ==================== ACTION LIKELIHOOD ====================

    double likelihood(
        ActionRecord record,
        ActionType type,
        double strength)
    {
        record.action.type = type;

        return ActionLikelihoodEstimator::estimateLikelihood(
            strength, record);
    }


    void testLikelihood()
    {
        auto record = facing(
            ActionType::Call, GameStage::Flop, 300, 100);


        for (double strength : { 0.0, .25, .5, .75, 1.0 })
        {
            double f = likelihood(record, ActionType::Fold, strength);
            double c = likelihood(record, ActionType::Call, strength);
            double r = likelihood(record, ActionType::Raise, strength);

            require(
                f > 0 && c > 0 && r > 0,
                "Positive legal likelihoods"
            );

            near(
                f + c + r,
                1,
                1e-12,
                "Facing bet probability sum"
            );
        }


        require(
            likelihood(record, ActionType::Fold, .1) >
            likelihood(record, ActionType::Fold, .9),
            "Weak hand folds more"
        );

        require(
            likelihood(record, ActionType::Raise, .9) >
            likelihood(record, ActionType::Raise, .1),
            "Strong hand raises more"
        );


        record.legalActions.canRaise = false;

        near(
            likelihood(record, ActionType::Fold, .5) +
            likelihood(record, ActionType::Call, .5),
            1,
            1e-12,
            "No raise probability sum"
        );


        record = {};
        record.stage = GameStage::Flop;

        record.legalActions.canCheck = true;
        record.legalActions.canBet = true;


        for (double strength : { 0.0, .5, 1.0 })
        {
            near(
                likelihood(record, ActionType::Check, strength) +
                likelihood(record, ActionType::Bet, strength),
                1,
                1e-12,
                "Check/bet probability sum"
            );
        }


        require(
            likelihood(record, ActionType::Bet, .9) >
            likelihood(record, ActionType::Bet, .1),
            "Strong hand bets more"
        );

        pass("Action likelihoods");
    }


    // ==================== RANGE AND EQUITY ====================

    void testRangeAndEquity()
    {
        HandStrengthEstimator estimator;
        OpponentHandRange range;

        require(
            positiveHands(range) == 1326,
            "Initial range"
        );


        range.removeKnownCards(hero);

        require(
            positiveHands(range) == 1225,
            "Preflop blockers"
        );


        EquityCalculator calculator(1'000'000);

        auto preflop = calculator.calculateProfile(
            hero, {}, range);

        auto uniformMC = calculator.calculate(hero, {});


        near(
            preflop.getEquity(),
            uniformMC.getEquity(),
            .004,
            "Preflop profile"
        );

        near(
            preflop.totalWeight,
            1225,
            1e-12,
            "Preflop weight"
        );


        auto preRaise = facing(
            ActionType::Raise, GameStage::Preflop, 300, 100);

        range.updateWeights(preRaise, {}, estimator);


        auto weightedPre = calculator.calculateProfile(
            hero, {}, range);

        auto samplePre = calculator.calculate(
            hero, {}, range);


        near(
            weightedPre.getEquity(),
            samplePre.getEquity(),
            .006,
            "Nonuniform preflop profile"
        );

        near(
            weightedPre.totalWeight,
            1,
            1e-12,
            "Preflop normalized weights"
        );


        range.reset();
        range.removeKnownCards(hero);

        pass("Preflop profile - uniform and weighted");


        // Flop, Turn, River

        for (int n = 3; n <= 5; ++n)
        {
            std::span<const Card> street(board.data(), n);

            range.removeKnownCards(street);


            const int remaining = 50 - n;

            const U64 combos =
                U64(remaining) * (remaining - 1) / 2;


            require(
                positiveHands(range) == combos,
                "Postflop blockers"
            );


            EquityProfile profile{};

            auto exact = ExactEquityCalculator::calculate(
                hero, street, range, &profile);

            auto uniform = ExactEquityCalculator::calculate(
                hero, street);


            near(
                profile.getEquity(),
                uniform.getEquity(),
                1e-12,
                "Uniform profile"
            );

            near(
                exact.getEquity(),
                profile.getEquity(),
                1e-12,
                "Exact weighted profile"
            );

            near(
                profile.totalWeight,
                double(combos),
                1e-12,
                "Profile total weight"
            );


            const U64 expectedCount =
                n == 3 ? 1070190 :
                n == 4 ? 45540 : 990;


            require(
                uniform.getTotalSimulations() == expectedCount,
                "Combination count"
            );


            for (std::size_t i = 0;
                i < profile.weights.size(); ++i)
            {
                const auto& hand = range.getHands()[i];

                near(
                    profile.weights[i],
                    hand.weight,
                    1e-12,
                    "Profile weight/index"
                );


                if (profile.weights[i] > 0.0)
                {
                    require(
                        profile.handEquities[i] >= 0 &&
                        profile.handEquities[i] <= 1,
                        "Hand equity bounds"
                    );


                    if (n == 5)
                    {
                        auto values =
                            HandEvaluator::evaluateHeadsUp(
                                board, hero, hand.cards);

                        double expected =
                            values[0] > values[1] ? 1.0 :
                            values[0] < values[1] ? 0.0 : .5;


                        near(
                            profile.handEquities[i],
                            expected,
                            1e-12,
                            "River hand equity"
                        );
                    }
                }
            }

            pass("Exact profile - board cards " + std::to_string(n));
        }


        // Bayesian update

        const auto& strengths =
            range.getStrengths(board, estimator);

        double meanBefore = 0;

        for (std::size_t i = 0; i < strengths.size(); ++i)
        {
            meanBefore +=
                range.getHands()[i].weight * strengths[i];
        }

        meanBefore /= range.getTotalWeight();


        auto raise = facing(
            ActionType::Raise, GameStage::River, 300, 100);

        range.updateWeights(raise, board, estimator);


        near(
            range.getTotalWeight(),
            1,
            1e-12,
            "Normalized range"
        );


        double meanAfter = 0;

        for (std::size_t i = 0; i < strengths.size(); ++i)
        {
            meanAfter +=
                range.getHands()[i].weight * strengths[i];
        }


        require(
            meanAfter > meanBefore,
            "Raise strengthens range"
        );

        require(
            positiveHands(range) == 990,
            "Blocked cards stay blocked"
        );


        auto weighted = calculator.calculate(
            hero, board, range);

        auto profile = calculator.calculateProfile(
            hero, board, range);


        near(
            profile.getEquity(),
            weighted.getEquity(),
            1e-12,
            "Nonuniform profile"
        );


        auto sampled = MonteCarloEquityCalculator().calculate(
            hero, board, 300000, range);

        near(
            sampled.getEquity(),
            weighted.getEquity(),
            .006,
            "Weighted Monte Carlo vs exact"
        );


        std::cout
            << "Uniform opponent strength: " << meanBefore
            << " | After raise: " << meanAfter << '\n';


        range.reset();

        require(
            positiveHands(range) == 1326,
            "Range reset"
        );

        near(
            range.getTotalWeight(),
            1326,
            1e-12,
            "Reset weights"
        );

        pass("Bayesian range update, weighted equity and reset");
    }


    // ==================== CONDITIONAL EV REFERENCE ====================

    Action referenceRiver(
        const PlayerObservation& obs,
        const LegalActions& legal,
        bool conditional)
    {
        OpponentHandRange range;
        HandStrengthEstimator estimator;
        OpponentModeling model;

        range.removeKnownCards(obs.holeCards);
        range.removeKnownCards(obs.communityCards);


        for (const auto& record : obs.actionHistory)
        {
            if (record.playerIndex == obs.playerIndex)
                continue;

            model.recordAction(record);


            if (record.handNumber == obs.handNumber)
            {
                int n =
                    record.stage == GameStage::Preflop ? 0 :
                    record.stage == GameStage::Flop ? 3 :
                    record.stage == GameStage::Turn ? 4 : 5;


                range.updateWeights(
                    record,
                    std::span<const Card>(
                        obs.communityCards.data(), n),
                    estimator
                );
            }
        }


        EquityProfile profile{};

        ExactEquityCalculator::calculate(
            obs.holeCards,
            obs.communityCards,
            range,
            &profile
        );


        double equity = profile.getEquity();

        const auto& strengths =
            range.getStrengths(obs.communityCards, estimator);


        double bestEV =
            -std::numeric_limits<double>::infinity();

        Action best{};


        auto consider = [&](ActionType type, int amount, double ev)
            {
                if (ev > bestEV)
                {
                    bestEV = ev;
                    best = { type, amount };
                }
            };


        if (legal.canCheck)
            consider(ActionType::Check, 0, equity * obs.pot);

        if (legal.canFold)
            consider(ActionType::Fold, 0, 0);


        if (legal.canCall)
        {
            const int unmatched =
                obs.opponentCurrentBet -
                obs.currentBet -
                legal.callAmount;


            consider(
                ActionType::Call,
                legal.callAmount,
                equity * (
                    obs.pot - unmatched + legal.callAmount
                    ) - legal.callAmount
            );
        }


        auto aggressive = [&](
            ActionType type,
            int minimum,
            int maximum,
            int call)
            {
                const int end = (std::max)(
                    minimum,
                    (std::min)(maximum, call + obs.opponentChips)
                    );


                for (int amount = minimum; amount <= end; ++amount)
                {
                    const int oppCall = (std::min)(
                        amount - call,
                        obs.opponentChips
                        );

                    const int invested = call + oppCall;

                    const double finalPot =
                        obs.pot + invested + oppCall;

                    const double odds =
                        oppCall / finalPot;


                    const double f =
                        model.estimateFoldProbability(
                            .1 + .8 * odds,
                            obs.stage,
                            odds
                        );


                    std::array<double, 1326> q{};

                    double meanFold = 0;


                    for (std::size_t i = 0; i < q.size(); ++i)
                    {
                        if (profile.weights[i] == 0)
                            continue;


                        q[i] = 1.0 /
                            (1.0 + std::exp(
                                (strengths[i] - odds) / .08
                            ));

                        meanFold +=
                            profile.weights[i] * q[i] /
                            profile.totalWeight;
                    }


                    double ev = 0;


                    for (std::size_t i = 0; i < q.size(); ++i)
                    {
                        if (profile.weights[i] == 0)
                            continue;


                        double fi = f;


                        if (conditional)
                        {
                            fi = f <= meanFold
                                ? q[i] * f / meanFold
                                : q[i] +
                                (1.0 - q[i]) *
                                (f - meanFold) /
                                (1.0 - meanFold);
                        }


                        ev +=
                            profile.weights[i] /
                            profile.totalWeight *
                            (
                                fi * obs.pot +
                                (1.0 - fi) *
                                (
                                    profile.handEquities[i] *
                                    finalPot - invested
                                    )
                                );
                    }


                    constexpr double aggressionPenalty = 0.10;

                    double adjustedEV = ev - aggressionPenalty * oppCall;

                    consider(type, amount, adjustedEV);
                }
            };


        if (legal.canBet)
        {
            aggressive(
                ActionType::Bet,
                legal.minBet,
                legal.maxBet,
                0
            );
        }

        if (legal.canRaise)
        {
            aggressive(
                ActionType::Raise,
                legal.minRaise,
                legal.maxRaise,
                legal.callAmount
            );
        }

        return best;
    }


    // ==================== AI ACTION TESTS ====================

    void testActions()
    {
        PlayerObservation obs{};

        obs.playerIndex = 0;
        obs.handNumber = 1;
        obs.stage = GameStage::River;
        obs.communityCardCount = 5;

        obs.communityCards = {
            Card(S::Clubs, R::Ace),
            Card(S::Diamonds, R::King),
            Card(S::Spades, R::Nine),
            Card(S::Hearts, R::Five),
            Card(S::Clubs, R::Two)
        };

        obs.pot = 100;
        obs.chips = obs.opponentChips = 100;


        LegalActions legal{};

        legal.canCheck = true;
        legal.canFold = true;
        legal.canBet = true;

        legal.minBet = 20;
        legal.maxBet = 100;


        bool differenceFound = false;


        for (auto rank : {
            R::Queen,
            R::Jack,
            R::Ten,
            R::Nine,
            R::Eight,
            R::Four
            })
        {
            obs.holeCards = {
                Card(S::Diamonds, R::Nine),
                Card(S::Spades, rank)
            };


            if (rank == R::Nine)
                obs.holeCards[1] = Card(S::Clubs, R::Nine);


            MonteCarloAI ai;

            auto expected = referenceRiver(obs, legal, true);
            auto actual = ai.getAction(obs, legal);


            require(
                sameAction(actual, expected),
                "Conditional EV best bet/check"
            );


            auto naive = referenceRiver(obs, legal, false);

            if (!sameAction(expected, naive))
                differenceFound = true;
        }


        require(
            differenceFound,
            "Conditional equity must change at least one decision"
        );

        pass("Conditional equity changes decision; direct EV reference matches");


        // History and raise

        obs.holeCards = {
            Card(S::Diamonds, R::Nine),
            Card(S::Spades, R::Queen)
        };

        obs.pot = 160;
        obs.opponentCurrentBet = 60;
        obs.opponentChips = 50;
        obs.chips = 120;


        legal = {};

        legal.canFold = true;
        legal.canCall = true;
        legal.canRaise = true;

        legal.callAmount = 60;
        legal.minRaise = legal.maxRaise = 120;


        std::array<ActionRecord, 1> history{ {
            facing(
                ActionType::Raise,
                GameStage::River,
                100,
                30
            )
        } };

        obs.actionHistory = history;


        MonteCarloAI ai;

        auto expected = referenceRiver(obs, legal, true);


        require(
            sameAction(ai.getAction(obs, legal), expected),
            "Raise EV with history"
        );

        require(
            sameAction(ai.getAction(obs, legal), expected),
            "Repeated decision with unchanged history"
        );


        ai.reset();

        require(
            sameAction(ai.getAction(obs, legal), expected),
            "AI reset reprocesses history"
        );


        // Short all-in bet with royal flush

        obs = {};

        obs.handNumber = 1;
        obs.stage = GameStage::River;
        obs.communityCardCount = 5;

        obs.communityCards = {
            Card(S::Hearts, R::Ten),
            Card(S::Hearts, R::Jack),
            Card(S::Hearts, R::Queen),
            Card(S::Clubs, R::Two),
            Card(S::Diamonds, R::Three)
        };

        obs.holeCards = {
            Card(S::Hearts, R::King),
            Card(S::Hearts, R::Ace)
        };

        obs.pot = 100;
        obs.chips = 5;
        obs.opponentChips = 100;


        legal = {};

        legal.canCheck = true;
        legal.canFold = true;
        legal.canBet = true;

        legal.minBet = legal.maxBet = 5;


        ai.reset();

        require(
            sameAction(
                ai.getAction(obs, legal),
                Action{ ActionType::Bet, 5 }
            ),
            "Short all-in bet"
        );


        // Short all-in raise

        obs.opponentCurrentBet = 20;
        obs.pot = 120;
        obs.chips = 25;


        legal = {};

        legal.canFold = true;
        legal.canCall = true;
        legal.canRaise = true;

        legal.callAmount = 20;
        legal.minRaise = legal.maxRaise = 25;


        require(
            sameAction(
                ai.getAction(obs, legal),
                Action{ ActionType::Raise, 25 }
            ),
            "Short all-in raise"
        );


        // Short all-in call

        obs.opponentCurrentBet = 100;
        obs.opponentChips = 0;
        obs.chips = 5;
        obs.pot = 200;


        legal = {};

        legal.canCall = true;
        legal.canFold = true;

        legal.callAmount = 5;


        require(
            sameAction(
                ai.getAction(obs, legal),
                Action{ ActionType::Call, 5 }
            ),
            "Short all-in call"
        );


        // New hand and weak hand facing all-in

        obs.communityCards = {
            Card(S::Clubs, R::Ace),
            Card(S::Diamonds, R::Ace),
            Card(S::Hearts, R::Ace),
            Card(S::Spades, R::Ace),
            Card(S::Clubs, R::Two)
        };

        obs.holeCards = {
            Card(S::Diamonds, R::Two),
            Card(S::Hearts, R::Three)
        };

        obs.handNumber++;
        obs.chips = 100;

        legal.callAmount = 100;


        require(
            sameAction(
                ai.getAction(obs, legal),
                Action{ ActionType::Fold, 0 }
            ),
            "Weak hand faces all-in"
        );

        pass("History, reset, new hand and all-in decisions");
    }


    // ==================== DECISION STATISTICS ====================

    struct DecisionStats
    {
        std::array<U64, 5> actions{};

        U64 count = 0;

        double ms = 0;
        double maxMs = 0;


        void add(Action action, double elapsed)
        {
            ++actions[static_cast<std::size_t>(action.type)];
            ++count;

            ms += elapsed;
            maxMs = (std::max)(maxMs, elapsed);
        }


        void merge(const DecisionStats& other)
        {
            for (std::size_t i = 0; i < actions.size(); ++i)
                actions[i] += other.actions[i];

            count += other.count;
            ms += other.ms;

            maxMs = (std::max)(maxMs, other.maxMs);
        }
    };


    // ==================== MATCH STATISTICS ====================

    struct Stats
    {
        U64 games = 0;
        U64 wins = 0;

        U64 hands = 0;
        U64 handWins = 0;
        U64 handLosses = 0;
        U64 splits = 0;

        U64 folds = 0;
        U64 showdowns = 0;

        U64 firstDealer = 0;

        std::int64_t profit = 0;

        std::array<DecisionStats, 2> ai{};
        std::array<DecisionStats, 4> stages{};


        void merge(const Stats& s)
        {
            games += s.games;
            wins += s.wins;

            hands += s.hands;
            handWins += s.handWins;
            handLosses += s.handLosses;
            splits += s.splits;

            folds += s.folds;
            showdowns += s.showdowns;

            firstDealer += s.firstDealer;
            profit += s.profit;


            for (int i = 0; i < 2; ++i)
                ai[i].merge(s.ai[i]);

            for (int i = 0; i < 4; ++i)
                stages[i].merge(s.stages[i]);
        }
    };


    void checkChips(const PokerGame& game)
    {
        const auto& s = game.getState();


        require(
            s.players[0].getChips() >= 0 &&
            s.players[1].getChips() >= 0 &&
            s.getPot() >= 0,
            "Negative chips or pot"
        );


        require(
            s.players[0].getChips() +
            s.players[1].getChips() +
            s.getPot() == 2 * STARTING_CHIPS,
            "Chip conservation"
        );
    }


    // ==================== BENCHMARK WORKER ====================

    Stats worker(int first, int step, int games)
    {
        Stats stats;


        for (int g = first; g < games; g += step)
        {
            PokerGame game(STARTING_CHIPS, SB, BB);

            MonteCarloAI mc;
            RandomAI random;

            const int mcIndex = g % 2;

            int handCount = 0;


            while (!game.isGameOver())
            {
                require(
                    ++handCount <= MAX_HANDS,
                    "Game hand limit"
                );


                game.startHand();


                if (handCount == 1 &&
                    game.getState().dealerIndex == mcIndex)
                {
                    ++stats.firstDealer;
                }


                ++stats.hands;

                checkChips(game);

                int actionCount = 0;


                while (!game.isHandFinished())
                {
                    require(
                        ++actionCount <= MAX_ACTIONS,
                        "Hand action limit"
                    );


                    const int index =
                        game.getState().currentPlayerIndex;

                    const bool isMC = index == mcIndex;


                    auto observation =
                        game.getPlayerObservation(index);

                    auto legal =
                        game.getLegalActions();


                    auto start = Clock::now();


                    Action action = isMC
                        ? mc.getAction(observation, legal)
                        : random.getAction(observation, legal);


                    double ms = std::chrono::duration<
                        double,
                        std::milli
                    >(Clock::now() - start).count();


                    require(
                        game.isActionLegal(action),
                        "Illegal AI action"
                    );


                    stats.ai[isMC ? 0 : 1].add(action, ms);


                    if (isMC)
                    {
                        stats.stages[
                            static_cast<std::size_t>(
                                observation.stage
                                ) - 1
                        ].add(action, ms);
                    }


                    game.applyAction(action);

                    checkChips(game);
                }


                const auto& r = game.getLastHandResult();


                require(
                    r.valid &&
                    r.payouts[0] + r.payouts[1] == r.pot &&
                    game.getState().getPot() == 0,
                    "Pot payout"
                );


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

                    ++stats.splits;
                }
                else
                {
                    require(
                        r.winnerIndex == 0 ||
                        r.winnerIndex == 1,
                        "Invalid winner"
                    );

                    const int winner = r.winnerIndex;


                    require(
                        r.payouts[winner] == r.pot &&
                        r.payouts[1 - winner] == 0,
                        "Winner payout"
                    );


                    if (r.endedByFold)
                    {
                        require(
                            game.getState()
                            .players[1 - winner]
                            .isFolded(),
                            "Fold winner"
                        );
                    }
                    else
                    {
                        require(
                            r.handValues[winner] >
                            r.handValues[1 - winner],
                            "Showdown winner"
                        );
                    }


                    if (winner == mcIndex)
                        ++stats.handWins;
                    else
                        ++stats.handLosses;
                }


                if (r.endedByFold)
                    ++stats.folds;
                else
                    ++stats.showdowns;
            }


            const int chips =
                game.getState().players[mcIndex].getChips();


            require(
                chips == 0 || chips == 2 * STARTING_CHIPS,
                "Game over stack"
            );


            ++stats.games;

            if (chips > 0)
                ++stats.wins;

            stats.profit += chips - STARTING_CHIPS;
        }

        return stats;
    }


    // ==================== BENCHMARK ====================

    double percent(U64 n, U64 d)
    {
        return d ? 100.0 * n / d : 0.0;
    }


    void benchmark(int games, int threads)
    {
        threads = (std::min)(
            games,
            (std::max)(1, threads)
            );


        std::cout
            << "\n========================================\n"
            << "BENCHMARK: " << games
            << " GAMES | " << threads << " THREADS\n"
            << "========================================\n"
            << std::flush;


        auto start = Clock::now();

        std::vector<std::future<Stats>> jobs;


        for (int t = 0; t < threads; ++t)
        {
            jobs.push_back(
                std::async(
                    std::launch::async,
                    worker,
                    t,
                    threads,
                    games
                )
            );
        }


        Stats s;

        for (auto& job : jobs)
            s.merge(job.get());


        double seconds =
            std::chrono::duration<double>(
                Clock::now() - start
            ).count();


        require(
            s.games == U64(games),
            "Completed games"
        );

        require(
            s.hands ==
            s.handWins + s.handLosses + s.splits,
            "Hand count"
        );

        require(
            s.hands == s.folds + s.showdowns,
            "Finish count"
        );


        std::cout << std::fixed << std::setprecision(3);


        std::cout
            << "\n========== MATCH RESULTS ==========\n\n"
            << "Completed games: " << s.games << '\n'

            << "MC wins: " << s.wins
            << " (" << percent(s.wins, s.games) << "%)\n"

            << "Random wins: " << s.games - s.wins
            << " (" << percent(s.games - s.wins, s.games)
            << "%)\n";


        std::cout
            << "\n========== HAND RESULTS ==========\n\n"

            << "Total hands: " << s.hands << '\n'
            << "MC hand wins: " << s.handWins << '\n'
            << "Random hand wins: " << s.handLosses << '\n'
            << "Splits: " << s.splits << '\n'

            << "MC hand win rate: "
            << percent(s.handWins, s.hands) << "%\n"

            << "Folds: " << s.folds << '\n'
            << "Showdowns: " << s.showdowns << '\n'

            << "MC first dealer: "
            << s.firstDealer << '\n';


        std::cout
            << "\n========== PROFIT ==========\n\n"

            << "MC profit: " << s.profit << " chips\n"

            << "Profit per game: "
            << double(s.profit) / s.games << '\n'

            << "MC BB/100: "
            << 100.0 * s.profit / (BB * double(s.hands))
            << '\n';


        const char* actionNames[] = {
            "Fold",
            "Check",
            "Call",
            "Bet",
            "Raise"
        };


        std::cout
            << "\n========== ACTION STATISTICS ==========\n";


        for (int i = 0; i < 2; ++i)
        {
            auto& d = s.ai[i];


            std::cout
                << "\n"
                << (i == 0 ? "MonteCarloAI V2" : "RandomAI")
                << "\n-----------------------------------\n";


            for (int a = 0; a < 5; ++a)
            {
                std::cout
                    << actionNames[a] << ": "
                    << d.actions[a] << " ("
                    << percent(d.actions[a], d.count)
                    << "%)\n";
            }


            std::cout
                << "\nDecisions: " << d.count

                << "\nAverage decision time: "
                << (d.count ? d.ms / d.count : 0)
                << " ms"

                << "\nMaximum decision time: "
                << d.maxMs << " ms\n";
        }


        const char* stageNames[] = {
            "Preflop",
            "Flop",
            "Turn",
            "River"
        };


        std::cout
            << "\n========== MC TIME BY STREET ==========\n\n";


        for (int i = 0; i < 4; ++i)
        {
            auto& d = s.stages[i];


            std::cout
                << stageNames[i]
                << ": " << d.count << " decisions"

                << " | Avg ms: "
                << (d.count ? d.ms / d.count : 0)

                << " | Max ms: "
                << d.maxMs << '\n';
        }


        U64 totalActions =
            s.ai[0].count + s.ai[1].count;


        std::cout
            << "\n========== PERFORMANCE ==========\n\n"

            << "Total time: " << seconds << " seconds\n"
            << "Games/sec: " << s.games / seconds << '\n'
            << "Hands/sec: " << s.hands / seconds << '\n'
            << "Actions/sec: " << totalActions / seconds << '\n'
            << "Total actions: " << totalActions << '\n'

            << "\nIllegal actions: 0\n"
            << "Chip conservation: PASSED\n"
            << "Pot payouts: PASSED\n";
    }
}


// ==================== RUN ALL ====================

void MonteCarloAIV2Tests::runAll()
{
    std::cout
        << "========================================\n"
        << "         MONTE CARLO AI V2 TESTS\n"
        << "========================================\n\n";


    testMath();
    testModel();
    testLikelihood();
    testRangeAndEquity();
    testActions();


    std::cout
        << "\nALL FUNCTIONAL TESTS PASSED\n";


    int threads = (std::max)(
        1,
        int(std::thread::hardware_concurrency())
        );


    std::cout
        << "\nHardware threads: " << threads << '\n';


    benchmark(10, 1);

    benchmark(100, threads);


    if (LONG_BENCHMARK_GAMES > 0)
        benchmark(LONG_BENCHMARK_GAMES, threads);


    std::cout
        << "\n========================================\n"
        << "          ALL V2 TESTS PASSED\n"
        << "========================================\n";
}