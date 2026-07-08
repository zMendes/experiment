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
#include "saccade_experiment.h"
#include <mutex>

struct ErrorFrameLog
{
    double timestamp;
    glm::vec2 gazePos;
    glm::vec2 targetPos;
};



class TrackingErrorExperiment : public IExperiment
{
public:
    TrackingErrorExperiment(
        IEyeTracker* tracker,
        std::mutex& gazeMutex,
        std::deque<glm::vec2>& gazeHistory,
        std::vector<EyeSample>& rawGazeLog,
        Target* target,
        const std::string subjectPath = "",
        const bool isFirstExperiment_ = true
    );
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
    glm::vec2 getTrueGazePosition() override;
    bool IsFirstTarget() const { return m_currentPos == 0; }

private:
    std::string subjectPath;
    bool isFirstExperiment;
    const int rows = 3;
    const int cols = 3;
    const int m_targets = rows * cols;
    const float padX = 80.0f;
    const float padY = 80.0f; 
    std::vector<glm::vec2> m_targetPositions;
    std::vector<int> m_results;

    int m_currentPos = 0;
    int m_trialsPerPair;

    float m_targetTime = 2.0f;
    float m_targetTimer = 0.0f;
    float gaze_range = 0.50f;
    std::deque<glm::vec2> *gazeHistory;
    glm::vec2 trueGazePosition;
    
    Target *m_target = nullptr;
    IEyeTracker *m_tracker;
    std::mutex *gaze_mutex;

    bool m_isCompleted = false;
    bool m_isRunning = false;
    bool m_isWaitingResponse = true;

    //logging
    std::vector<ErrorFrameLog> frame_logs;
    std::vector<EyeSample> raw_gaze_log;


};