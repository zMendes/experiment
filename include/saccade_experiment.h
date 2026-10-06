#pragma once

#include <vector>
#include <utility>
#include "experiment.h"
#include "target.h"
#include "foveation.h"
#include "foveaflex.h"
#include "gaze_pipeline.h"
#include <deque>
#include "eyetracker.h"

struct ExperimentConfig
{
    FoveationConfig foveationConfig;
    SaccadeType saccadeType;
};

struct FrameLog
{
    double timestamp;
    int trial;
    ExperimentConfig config;
    ExperimentPhase phase;
    glm::vec2 rawGazePos;
    glm::vec2 gazePos;
    glm::vec2 predictedPos;
    glm::vec2 targetPos;
    glm::vec2 currentRadius;
    float currentError;
    float deltaError;
};

class SaccadeExperiment : public IExperiment
{
public:
    SaccadeExperiment(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, std::vector<FrameLog> &frame_logs, Target *target, const std::string subjectPath = "");

    void Update(float dt) override;
    int GetCurrentTrial() const;
    int GetTotalTrials() const;
    void NextTrial(int chosenConfig) override;
    void SaveResultsCsv() const override;
    bool ShouldDrawScene() const;
    bool ShouldDrawTarget() const;
    bool IsResponse() const;
    bool IsCompleted() const;
    bool IsStart() const;
    ExperimentPhase getPhase() const;
    glm::vec2 getCurrentRadius() const;
    glm::vec2 getTrueGazePosition() const;

private:
    std::string subjectPath;
    Target *m_target = nullptr;
    std::vector<ExperimentConfig> m_trials;
    std::vector<int> m_results;

    int m_currentTrial = 0;
    int m_trialsPerPair;

    float m_clipTime = 5.0f;
    float m_pauseTime = 1.0f;
    float m_elapsedTime = 0.0f;
    float m_saccadeTime = 2.5f;
    float m_showSaccadeDirTime = 1.8f;
    bool m_saccadeDone = false;
    bool isSecondClip = false;
    float m_timeBlinking = 1.0f;

    ExperimentPhase m_previousPhase = ExperimentPhase::START;
    ExperimentPhase m_phase;
    ExperimentPhase firstClipMode;
    float m_phaseTimer = 0.0f;

    FoveaFlex *foveaflex;
    GazePipeline *gazePipeline;
    glm::vec2 predictedPosition = glm::vec2(0.0f, 0.0f);
    glm::vec2 lastPredictedGaze = glm::vec2(0.0f, 0.0f);

    IEyeTracker *m_tracker;

    // logging
    std::vector<FrameLog> frame_logs;
    std::vector<EyeSample> raw_gaze_log;
};