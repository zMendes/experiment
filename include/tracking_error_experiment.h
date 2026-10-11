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
#include "saccade_experiment.h"

struct ErrorFrameLog
{
    double timestamp;
    glm::vec2 gazePos;
    glm::vec2 rawGazePos;
    glm::vec2 targetPos;
};

class TrackingErrorExperiment : public IExperiment
{
public:
    TrackingErrorExperiment(
        GazePipeline *gazePipeline,
        std::vector<EyeSample> &rawGazeLog,
        Target *target,
        const std::string subjectPath = "",
        const bool isFirstExperiment_ = true);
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
    glm::vec2 getTrueGazePosition() const;
    bool IsFirstTarget() const { return m_currentPos == 0; }
    bool ShouldTryAgain() const;
    bool ShouldTextGoUp() const { return m_currentPos >= 6; }
    bool checkTargetErrorOk();

private:
    std::string subjectPath;
    bool isFirstExperiment;
    const int rows = 3;
    const int cols = 3;
    const int m_targets = rows * cols;
    const float padX = 90.0f;
    const float padY = 90.0f;
    std::vector<glm::vec2> m_targetPositions;
    std::vector<int> m_results;
    std::vector<glm::vec2> m_targetGazePositions;

    int m_currentPos = 0;
    int m_trialsPerPair;

    float m_targetTime = 2.0f;
    float m_targetTimer = 0.0f;
    float gaze_range = 0.50f;
    float ACCEPTABLE_ERROR_DEG = 2.5f;
    int MAX_TRIES = 3;
    int m_tries = 0;
    bool passedTargetErrorCheck = true;
    glm::vec2 trueGazePosition;

    Target *m_target = nullptr;
    GazePipeline *gazePipeline;

    bool m_isCompleted = false;
    bool m_isRunning = false;
    bool m_isWaitingResponse = true;

    // logging
    std::vector<ErrorFrameLog> frame_logs;
    std::vector<ErrorFrameLog> potential_frame_logs;

    std::vector<EyeSample> raw_gaze_log;
};