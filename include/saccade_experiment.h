#pragma once

#include <vector>
#include <utility>
#include "experiment.h"
#include "target.h"
#include "foveation.h"
#include "foveaflex.h"
#include "gaze_predictor.h"
#include <deque>
#include "eyetracker.h"
#include <mutex>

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
    SaccadeExperiment(IEyeTracker *tracker, std::mutex& gaze_mutex, std::deque<glm::vec2>& gaze_history, std::vector<EyeSample>& raw_gaze_log, std::vector<FrameLog>& frame_logs, Target *target, const std::vector<float> &radii, const std::string subjectPath = "");

    void Update(float dt) override;
    int GetCurrentTrial() override;
    int GetTotalTrials() override;
    void NextTrial(int chosenConfig) override;
    void SaveResultsCsv() const override;
    bool ShouldDrawScene();
    bool ShouldDrawTarget();
    bool IsResponse() override;
    bool IsCompleted() override;
    bool IsStart() override;
    glm::vec2 getCurrentRadius();
    glm::vec2 getTrueGazePosition() override;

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
    std::unique_ptr<GazePredictor> gazePredictor;
    std::deque<glm::vec2> *gazeHistory;
    glm::vec2 trueGazePosition;

    bool isEyeTracking = false;
    IEyeTracker *m_tracker;
    std::mutex *gaze_mutex;

    //logging
    std::vector<FrameLog> frame_logs;
    std::vector<EyeSample> raw_gaze_log;

};