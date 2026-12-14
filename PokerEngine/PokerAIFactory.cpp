#include "pch.h"
#include "PokerAIFactory.h"
#include "RandomAI.h"
#include <stdexcept>

std::unique_ptr<PokerAI> PokerAIFactory::create(AIType type)
{
    switch (type)
    {
    case AIType::Random:
        return std::make_unique<RandomAI>();

    default:
        throw std::invalid_argument("Unknown AI type.");
    }
}