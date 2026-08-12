#include "foveaflex.h"
#include <algorithm>
#include <cmath>
#include "constants.h"
#include "utils.h"

FoveaFlex::FoveaFlex(FoveationConfig config)
{
    maxRadius = config.innerRadius;
    percentageDecrease = config.minRadiusPercentage;
    currentRadius = maxRadius;
    previousSmoothedRadius = maxRadius;
    currentError = 0.0f;
    deltaError = 0.0f;
    error = 0.0f;
    previousError = 0.0f;
    alpha = ALPHA;
    beta = BETA;

    maxGrowPerUpdate = 4.0f;
    maxShrinkPerUpdate = 0.20f;
}

void FoveaFlex::update(glm::vec2 gazePos, glm::vec2 predictedPos)
{
    computeError(gazePos, predictedPos);
    updateRadius();
}
void FoveaFlex::computeError(
    glm::vec2 gazePos,
    glm::vec2 predictedPos)
{
    const float newError = glm::distance(gazePos, predictedPos);
    currentError = newError;
    constexpr float FAST_ERROR_ALPHA = 0.35f;
    error =
        FAST_ERROR_ALPHA * newError +
        (1.0f - FAST_ERROR_ALPHA) * error;

    deltaError = error - previousError;
    previousError = error;
}

void FoveaFlex::updateRadius()
{
    const float minRadius = maxRadius * (1.0f - percentageDecrease);
    const float maxAllowedRadius = maxRadius * (1.0f + percentageDecrease);
    const float baseRadius = minRadius;
    const float positiveTrend = std::max(0.0f, deltaError);
    const float targetRadius = glm::clamp(baseRadius + alpha * error + beta * positiveTrend,
                                          minRadius,
                                          maxAllowedRadius);

    const float radiusDifference = targetRadius - currentRadius;

    if (radiusDifference > 0.0f)
    {
        const float amount = std::min(radiusDifference, maxGrowPerUpdate);
        currentRadius += amount;
    }
    else
    {
        const float amount =
            std::min(-radiusDifference, maxShrinkPerUpdate);

        currentRadius -= amount;
    }
    currentRadius = glm::clamp(currentRadius, minRadius, maxAllowedRadius);
    previousSmoothedRadius = currentRadius;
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

void FoveaFlex::restart()
{
    currentRadius = maxRadius;
    previousSmoothedRadius = maxRadius;
    currentError = 0.0f;
    deltaError = 0.0f;
    error = 0.0f;
    previousError = 0.0f;
}

void FoveaFlex::changeConfig(FoveationConfig newConfig)
{
    maxRadius = newConfig.innerRadius;
    percentageDecrease = newConfig.minRadiusPercentage;
    restart();
}