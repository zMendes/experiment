#include "foveaflex.h"
#include <iostream>
#include "utils.h"
FoveaFlex ::FoveaFlex(FoveationConfig config)
{
    maxRadius = config.innerRadius;
    percentageDecrease = config.minRadiusPercentage;
    currentRadius = maxRadius;
    currentError = 0.0f;
    alpha = 0.1f;
    beta = 0.3f;
}

void FoveaFlex::update(glm::vec2 gazePos, glm::vec2 predictedPos)
{
    computeError(gazePos, predictedPos);
    updateRadius();
}

void FoveaFlex::updateRadius()
{
    float errorFactor = alpha * currentError + beta * deltaError;
    currentRadius = maxRadius + errorFactor;
    currentRadius = std::max(std::min(currentRadius, maxRadius), maxRadius * (1 - percentageDecrease));
}

float FoveaFlex::getCurrentRadius()
{
    return currentRadius;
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