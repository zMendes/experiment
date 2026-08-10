#include "foveaflex.h"
#include <iostream>
#include "utils.h"
#include "constants.h"

FoveaFlex::FoveaFlex(FoveationConfig config)
{
    maxRadius = config.innerRadius;
    percentageDecrease = config.minRadiusPercentage;
    currentRadius = maxRadius;
    previousSmoothedRadius = maxRadius;
    currentError = 0.0f;
    alpha = ALPHA;
    beta = BETA;
    gammaGrow = 1.0f; // not sure if Ill keep this
    gammaShrink = GAMMA_SHRINK;
}

void FoveaFlex::update(glm::vec2 gazePos, glm::vec2 predictedPos)
{
    computeError(gazePos, predictedPos);
    updateRadius();
}

void FoveaFlex::updateRadius()
{
    float baseRadius = maxRadius * (1.0f - percentageDecrease);
    float error = alpha * currentError + beta * deltaError;

    float rawRadius = baseRadius + alpha * currentError + beta * deltaError;

    // smoothing
    float gamma = (rawRadius > previousSmoothedRadius) ? gammaGrow : gammaShrink;
    currentRadius = gamma * rawRadius + (1.0f - gamma) * previousSmoothedRadius;

    currentRadius = glm::clamp(
        currentRadius,
        maxRadius * (1.0f - percentageDecrease),
        maxRadius * (1.0f + percentageDecrease));
    previousSmoothedRadius = currentRadius;
}
float FoveaFlex::getCurrentRadius()
{
    std::cout << "Current radius: " << currentRadius << std::endl;
    return currentRadius;
}

float FoveaFlex::getCurrentError()
{
    return currentError;
}

float FoveaFlex::getDeltaError()
{
    return deltaError;
}

void FoveaFlex::computeError(glm::vec2 gazePos, glm::vec2 predictedPos)
{
    float newError = glm::distance(gazePos, predictedPos);
    deltaError = newError - currentError;
    currentError = newError;
}

void FoveaFlex::restart()
{
    currentRadius = maxRadius;
    currentError = 0.0f;
    deltaError = 0.0f;
    previousSmoothedRadius = maxRadius;
}

void FoveaFlex::changeConfig(FoveationConfig newConfig)
{
    maxRadius = newConfig.innerRadius;
    percentageDecrease = newConfig.minRadiusPercentage;
    restart();
}