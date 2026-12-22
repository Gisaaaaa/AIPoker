#pragma once

struct WeightedEquityResult
{
    double weightedWins = 0.0;
    double weightedLosses = 0.0;
    double weightedTies = 0.0;


    double getTotalWeight() const {
        return weightedWins + weightedLosses + weightedTies;
    }

    double getWinProbability() const {
        double total = getTotalWeight();

        if (total > 0)
            return weightedWins / total;
        return 0.0;
    }

    double getLossProbability() const {
        double total = getTotalWeight();

        if (total > 0)
            return weightedLosses / total;
        return 0.0;
    }

    double getTieProbability() const {
        double total = getTotalWeight();

        if(total > 0)
            return weightedTies / total;
        return 0.0;
    }

    double getEquity() const {
        double total = getTotalWeight();

        if(total > 0)
            return (weightedWins + weightedTies * 0.5) / total;
        return 0.0;
    }
};