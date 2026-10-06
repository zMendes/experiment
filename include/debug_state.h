#pragma once

#include <glm/glm.hpp>
#include "experiment.h"

struct DebugState
{
    glm::vec2 rawGaze{0.0f};
    glm::vec2 filteredGaze{0.0f};
    glm::vec2 trueGaze{0.0f};
    glm::vec2 target{0.0f};

    glm::vec2 radius{0.0f};

    float rawTargetErrorDva = 0.0f;
    float filteredTargetErrorDva = 0.0f;
    float radiusDva = 0.0f;

    int currentTrial = 0;
    int totalTrials = 0;

    bool isStart = false;
    bool isResponse = false;
    bool shouldDrawScene = false;

    ExperimentPhase phase = ExperimentPhase::START;
};