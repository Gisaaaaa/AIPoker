#pragma once

#include <memory>
#include "PokerAI.h"
#include "AIType.h"

class PokerAIFactory
{
public:
    static std::unique_ptr<PokerAI> create(AIType type);
};