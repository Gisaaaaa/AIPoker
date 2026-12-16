#include "pch.h"
#include "PokerAIFactory.h"
#include "RandomAI.h"
#include "MonteCarloAI.h"
#include <stdexcept>

std::unique_ptr<PokerAI> PokerAIFactory::create(AIType type)
{
    switch (type)
    {
    case AIType::RandomAI:
        return std::make_unique<RandomAI>();

    case AIType::MonteCarloAI:
        return std::make_unique<MonteCarloAI>();

    default:
        throw std::invalid_argument("Unknown AI type.");
    }
}