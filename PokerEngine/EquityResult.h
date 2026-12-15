#pragma once
#include <cstdint>

struct EquityResult
{
	std::uint64_t wins = 0;
	std::uint64_t losses = 0;
	std::uint64_t ties = 0;



	std::uint64_t getTotalSimulations() const
	{
		return wins + losses + ties;
	}

	double getWinProbability() const
	{
		std::uint64_t total = getTotalSimulations();

		if(total == 0)
			return 0.0;

		return wins / (total * 1.0);
	}

	double getLossProbability() const
	{
		std::uint64_t total = getTotalSimulations();

		if(total == 0)
			return 0.0;

		return losses / (total * 1.0);
	}

	double getTieProbability() const
	{
		std::uint64_t total = getTotalSimulations();

		if(total == 0)
			return 0.0;

		return ties / (total * 1.0);
	}

	double getEquity() const
	{
		std::uint64_t total = getTotalSimulations();

		if(total == 0)
			return 0.0;

		return (wins + ties * 0.5) / total;
	}
};