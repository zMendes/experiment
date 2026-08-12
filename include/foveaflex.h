#pragma once

#include "foveation.h"
#include <glm/glm.hpp>
#include <algorithm>

class FoveaFlex
{
public:
    FoveaFlex(FoveationConfig config);

    void restart();
    void update(glm::vec2 gazePos, glm::vec2 predictedPos);
    float getCurrentRadius();
    float getCurrentError();
    float getDeltaError();
    void changeConfig(FoveationConfig newConfig);

private:
    float maxRadius;
    float percentageDecrease;
    float currentRadius;
    float currentError;
    float previousSmoothedRadius;
    float deltaError;
    float alpha;
    float beta;

    float error;
    float previousError;

    float maxGrowPerUpdate;
    float maxShrinkPerUpdate;

    void computeError(glm::vec2 gazePos, glm::vec2 predictedPos);
    void updateRadius();
};