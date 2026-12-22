#pragma once
#include "ActionRecord.h"
#include <array>

class ActionLikelihoodEstimator
{
public:

	static double sigmoid(double value);

private:

	static double estimateLikelihood(double strength, const ActionRecord& record);
};