#pragma once
#include "experiment.h"

class ReplayExperiment : public IExperiment
{
public:
    glm::vec2 radius{0}, gaze{0};
    ExperimentPhase phase = ExperimentPhase::NOT_FOVEATED;
    int trial = 0;
    bool referenceOnly = false;
    void Update(float) override {}
    bool ShouldDrawScene() const override { return true; }
    bool ShouldDrawTarget() const override { return true; }
    glm::vec2 getCurrentRadius() const override { return referenceOnly ? glm::vec2(0) : radius; }
    glm::vec2 getTrueGazePosition() const override { return gaze; }
    ExperimentPhase getPhase() const override { return phase; }
    int GetCurrentTrial() const override { return trial; }
};
