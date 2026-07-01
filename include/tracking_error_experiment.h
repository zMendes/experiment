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


class TrackingErrorExperiment : public IExperiment
{
public:
    TrackingErrorExperiment(
        IEyeTracker* tracker,
        std::mutex& gazeMutex,
        std::vector<EyeSample>& rawGazeLog,
        std::vector<FrameLog>& frameLogs,
        Target* target);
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

private:
    int m_targets;
    std::vector<int> m_results;

    int m_currentTrial = 0;
    int m_trialsPerPair;

    float m_targetTime = 7.0f;
    std::deque<glm::vec2> gazeHistory;
    glm::vec2 trueGazePosition;
    
    Target *m_target = nullptr;
    IEyeTracker *m_tracker;
    std::mutex *gaze_mutex;

    //logging
    std::vector<FrameLog> frame_logs;
    std::vector<EyeSample> raw_gaze_log;


};