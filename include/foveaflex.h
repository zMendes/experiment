#pragma once

#include "foveation.h"
#include <glm/glm.hpp>

class FoveaFlex
{
public:
    FoveaFlex(FoveationConfig config);

    void restart();
    void update(glm::vec2 gazePos, glm::vec2 predictedPos);
    glm::vec2 getCurrentRadius();
    void changeConfig(FoveationConfig newConfig);

private:
    glm::vec2 maxRadius;
    float percentageDecrease;
    glm::vec2 currentRadius;
    float currentError;
    float deltaError;
    float alpha;
    float beta;

    void computeError(glm::vec2 gazePos, glm::vec2 predictedPos);
    void updateRadius();
};