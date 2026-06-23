#include "foveaflex.h"
#include <iostream>
#include "utils.h"
FoveaFlex::FoveaFlex(FoveationConfig config)
{
    maxRadius = config.innerRadius;
    percentageDecrease = config.minRadiusPercentage;
    currentRadius = maxRadius;
    currentError = 0.0f;
    alpha = 1.5f;
    beta = 1.0f;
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

    currentRadius = baseRadius + error;
    currentRadius = glm::clamp(
        currentRadius,
        maxRadius * (1.0f - percentageDecrease),
        maxRadius);
}
float FoveaFlex::getCurrentRadius()
{
    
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
}

void FoveaFlex::changeConfig(FoveationConfig newConfig)
{
    maxRadius = newConfig.innerRadius;
    percentageDecrease = newConfig.minRadiusPercentage;
    restart();
}