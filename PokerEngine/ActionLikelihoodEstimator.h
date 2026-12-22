#pragma once
#include "ActionRecord.h"
#include <array>

class ActionLikelihoodEstimator
{
private:

    static double sigmoid(double value);

public:

    static double estimateLikelihood(double strength, const ActionRecord& record);
};