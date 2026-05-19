#pragma once

#include <vector>
#include <utility>
#include "experiment.h"
#include "target.h"
#include "foveation.h"

class FixationExperiment : public IExperiment
{
public:
    FixationExperiment(Target *target, const std::vector<float> &radii);

    void Update(float dt) override;
    int GetCurrentTrial() override;
    int GetTotalTrials() override;
    void NextTrial(int chosenConfig) override;
    void SaveResultsCsv() const override;
    bool ShouldDrawScene() override;
    bool ShouldDrawTarget() override;
    bool IsResponse() override;
    bool IsCompleted() override;
    float getCurrentRadius() override;

private:
    Target *m_target = nullptr;
    std::vector<std::pair<FoveationConfig, FoveationConfig>> m_trials;
    std::vector<int> m_results;

    int m_currentTrial = 0;
    int m_trialsPerPair = 1;

    float m_clipTime = 2.0f;
    float m_pauseTime = 1.0f;
    float m_elapsedTime = 0.0f;

    ExperimentPhase m_phase = ExperimentPhase::FIRST_CLIP;
    float m_phaseTimer = 0.0f;

    FoveationConfig m_configA;
    FoveationConfig m_configB;
};