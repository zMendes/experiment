#pragma once

#include <vector>
#include <utility>
#include "experiment.h"
#include "foveation.h"
#include "foveaflex.h"
#include "gaze_pipeline.h"
#include "eyetracker.h"
#include "saccade_experiment.h"

class FreestyleExperiment : public IExperiment
{
public:
    FreestyleExperiment(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, std::vector<FrameLog> &frame_logs, Target *target, const std::vector<float> &radii, const std::string subjectPath = "");
    ~FreestyleExperiment();

    void Update(float dt) override;
    int GetCurrentTrial() const override;
    int GetTotalTrials() const override;
    void NextTrial(int chosenConfig) override;
    void SaveResultsCsv() const override;
    bool ShouldDrawScene() const;
    bool ShouldDrawTarget() const;
    bool IsResponse() const;
    bool IsCompleted() const;
    bool IsStart() const;
    glm::vec2 getCurrentRadius() const;
    glm::vec2 getTrueGazePosition() const;

private:
    std::string subjectPath;
    FoveaFlex *foveaflex;
    GazePipeline *gazePipeline;
    Target *m_target = nullptr;
    glm::vec2 predictedPosition = glm::vec2(0.0f, 0.0f);
    glm::vec2 lastPredictedGaze = glm::vec2(0.0f, 0.0f);

    ExperimentConfig *m_experimentConfig;
    bool m_isExperimentCompleted = false;


    IEyeTracker *m_tracker;

    // logging
    std::vector<FrameLog> frame_logs;
    std::vector<EyeSample> raw_gaze_log;
};