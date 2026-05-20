#pragma once

#include <vector>
#include <utility>
#include "experiment.h"
#include "target.h"
#include "foveation.h"

class SaccadeExperiment : public IExperiment
{
public:
    SaccadeExperiment(Target *target, const std::vector<float> &radii);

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

    float m_clipTime = 4.0f;
    float m_pauseTime = 1.0f;
    float m_elapsedTime = 0.0f;
    float m_saccadeTime = 1.0f;
    bool m_saccadeDone = false;
    //bool isFirstTrial = true;

    ExperimentPhase m_previousPhase = ExperimentPhase::FIRST_CLIP;
    ExperimentPhase m_phase = ExperimentPhase::FIRST_CLIP;
    float m_phaseTimer = 0.0f;

    FoveationConfig m_configA;
    FoveationConfig m_configB;
};