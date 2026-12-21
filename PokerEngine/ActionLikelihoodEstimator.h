#pragma once
#include "ActionRecord.h"
#include <array>

class ActionLikelihoodEstimator
{
public:

	static double sigmoid(double value);

private:

	double estimateLikelihood(double strength, const ActionRecord& record);
};