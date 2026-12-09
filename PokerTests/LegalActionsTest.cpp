#include <iostream>
#include <stdexcept>
#include "PokerGame.h"
#include "Tests.h"

void legalActionsTest() {

    PokerGame game(1000, 10, 20);

    // Before starting the hand
    if (game.isActionLegal({ ActionType::Fold, 0 })) {
        throw std::logic_error("Action allowed before hand");
    }

    game.startHand();

    LegalActions actions = game.getLegalActions();

    if (!actions.canFold) {
        throw std::logic_error("Fold must be legal");
    }

    if (actions.canCheck) {
        throw std::logic_error("Check must be illegal");
    }

    if (!actions.canCall) {
        throw std::logic_error("Call must be legal");
    }

    if (actions.canBet) {
        throw std::logic_error("Bet must be illegal");
    }

    if (!actions.canRaise) {
        throw std::logic_error("Raise must be legal");
    }

    if (actions.callAmount != 10) {
        throw std::logic_error("Invalid call amount");
    }

    if (actions.minRaise != 30) {
        throw std::logic_error("Invalid minimum raise");
    }

    if (actions.maxRaise != 990) {
        throw std::logic_error("Invalid maximum raise");
    }

    // Illegal actions
    if (game.isActionLegal({ ActionType::Fold, 10 })) {
        throw std::logic_error("Fold with amount allowed");
    }

    if (game.isActionLegal({ ActionType::Check, 0 })) {
        throw std::logic_error("Illegal check allowed");
    }

    if (game.isActionLegal({ ActionType::Call, 9 })) {
        throw std::logic_error("Invalid call allowed");
    }

    if (game.isActionLegal({ ActionType::Call, 11 })) {
        throw std::logic_error("Excessive call allowed");
    }

    if (game.isActionLegal({ ActionType::Raise, 29 })) {
        throw std::logic_error("Small raise allowed");
    }

    if (game.isActionLegal({ ActionType::Raise, 991 })) {
        throw std::logic_error("Raise exceeds stack");
    }

    if (game.isActionLegal({ ActionType::Bet, -10 })) {
        throw std::logic_error("Negative amount allowed");
    }

    // Legal actions
    if (!game.isActionLegal({ ActionType::Call, 10 })) {
        throw std::logic_error("Valid call rejected");
    }

    if (!game.isActionLegal({ ActionType::Raise, 30 })) {
        throw std::logic_error("Minimum raise rejected");
    }

    if (!game.isActionLegal({ ActionType::Raise, 990 })) {
        throw std::logic_error("All-in raise rejected");
    }

    // Raise to 60
    game.applyAction({ ActionType::Raise, 50 });

    actions = game.getLegalActions();

    if (actions.callAmount != 40) {
        throw std::logic_error("Invalid call after raise");
    }

    if (actions.minRaise != 80) {
        throw std::logic_error("Invalid minimum re-raise");
    }

    if (actions.maxRaise != 980) {
        throw std::logic_error("Invalid maximum re-raise");
    }

    if (game.isActionLegal({ ActionType::Raise, 79 })) {
        throw std::logic_error("Small re-raise allowed");
    }

    if (!game.isActionLegal({ ActionType::Raise, 80 })) {
        throw std::logic_error("Valid re-raise rejected");
    }

    game.applyAction({ ActionType::Fold, 0 });

    if (!game.isHandFinished()) {
        throw std::logic_error("Hand was not finished");
    }

    actions = game.getLegalActions();

    if (actions.canFold || actions.canCheck || actions.canCall || actions.canBet || actions.canRaise) {
        throw std::logic_error("Actions available after hand");
    }

    std::cout << "LEGAL ACTIONS TEST PASSED\n";
}