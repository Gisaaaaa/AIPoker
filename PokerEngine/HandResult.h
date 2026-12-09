#pragma once
#include <array>
#include "HandValue.h"

struct HandResult
{
    bool valid = false;
    bool endedByFold = false;
    bool isSplitPot = false;

    int winnerIndex = -1;
    int pot = 0;

    std::array<int, 2> payouts{};
    std::array<HandValue, 2> handValues{};
};