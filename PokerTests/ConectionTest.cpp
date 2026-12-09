#include <iostream>
#include "PokerGame.h"
#include "RandomAI.h"
#include "Tests.h"

void connectionTest() {
    PokerGame game(1000, 10, 20);
    RandomAI ai;

    game.startHand();

    std::cout << "Pot: " << game.getState().getPot() << '\n';
    std::cout << "PokerEngine works!\n";
}