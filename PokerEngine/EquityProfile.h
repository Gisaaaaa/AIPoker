#pragma once
#include <array>
#include <cstddef>

struct EquityProfile
{
    std::array<double, 1326> weights{};
    std::array<double, 1326> handEquities{};

    double totalWeight = 0.0;

    double getEquity() const {
        if (totalWeight <= 0.0)
            return 0.0;

        double sum = 0.0;

        for (std::size_t i = 0; i < weights.size(); i++) {
            sum += weights[i] * handEquities[i];
        }

        return sum / totalWeight;
    }
};