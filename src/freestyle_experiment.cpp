#include "freestyle_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

FreestyleExperiment::FreestyleExperiment(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, std::vector<FrameLog> &frame_logs, Target *target, const std::vector<float> &radii, const std::string subjectPath_)
    : gazePipeline(gazePipeline), raw_gaze_log(raw_gaze_log), frame_logs(frame_logs), m_target(target), subjectPath(subjectPath_)
{
    m_experimentConfig = new ExperimentConfig{FoveationMode::ADAPTIVE, RADII_VECTOR[0], RADII_VECTOR[0] * 2.0f, DROPOFF_PERCENTAGES[0], SaccadeType::NONE};
    foveaflex = new FoveaFlex(m_experimentConfig->foveationConfig);
    target->setBlinking(false);
    target->setTwoPositions(
        m_targetPositions[0],
        m_targetPositions[1]);
}

void FreestyleExperiment::Update(float dt)
{
    if (gazePipeline->shouldExperimentStop() || m_currentTargetIndex >= m_targetPositions.size())
    {
        m_isExperimentCompleted = true;
        return;
    }

    gazePipeline->update(dt);

    const glm::vec2 currentGaze =
        gazePipeline->getCurrentFilteredGaze();

    if (hasPreviousPrediction)
    {
        foveaflex->update(
            normToAngle(currentGaze),
            normToAngle(lastPredictedGaze));
    }

    // Predict where gaze will be when the next frame becomes visible.
    constexpr float predictionLatency = 1.0f / 60.0f;
    predictedPosition =
        gazePipeline->getPredictedGaze(predictionLatency);

    lastPredictedGaze = predictedPosition;
    hasPreviousPrediction = true;

    // Target timing
    m_elapsedTime += dt;

    if (m_elapsedTime >= m_saccadeTime)
    {
        m_target->setTwoPositions(
            m_targetPositions[m_currentTargetIndex],
            m_targetPositions[(m_currentTargetIndex + 1) % m_targetPositions.size()]);

        m_elapsedTime = 0.0f;
        m_currentTargetIndex += 1;
    }
    else if (m_elapsedTime >= m_showSaccadeDirTime)
        m_target->setShowArrow(true);
    else
        m_target->setShowArrow(false);

    const double timestamp = glfwGetTime();
    glm::vec2 lastRawGaze = gazePipeline->getCurrentRawGaze();
    frame_logs.push_back({timestamp, 0, *m_experimentConfig, ExperimentPhase::FOVEAFLEX, lastRawGaze, currentGaze,
                          predictedPosition, m_target->getPositionNormalized(), getCurrentRadius(),
                          foveaflex->getCurrentError(), foveaflex->getDeltaError()});
}
FreestyleExperiment::~FreestyleExperiment()
{
    SaveResultsCsv();
    gazePipeline->stop();
    delete foveaflex;
    delete m_experimentConfig;
}

void FreestyleExperiment::NextTrial(int chosenConfig)
{
}

void FreestyleExperiment::SaveResultsCsv() const
{
    std::cout << "Saving results to " << subjectPath + "/frame_log.csv" << std::endl;
    std::ofstream frame_log(subjectPath + "/frame_log.csv");
    frame_log << "timestamp, trial, radius, dropoff, saccade_type, phase, target_x, target_y, raw_gaze_x, raw_gaze_y, current_gaze_pf_x, current_gaze_pf_y, predicted_pf_x, predicted_pf_y, current_radius, error, delta_error\n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << log.trial << "," << log.config.foveationConfig.innerRadius << "," << round(log.config.foveationConfig.minRadiusPercentage * 100.0f) << "," << (int)log.config.saccadeType << "," << toString(log.phase) << "," << log.targetPos.x << "," << log.targetPos.y << "," << log.rawGazePos.x << "," << log.rawGazePos.y << "," << log.gazePos.x << "," << log.gazePos.y << " ," << log.predictedPos.x << "," << log.predictedPos.y << "," << normRadiusToAngle(log.currentRadius) << "," << log.currentError << "," << log.deltaError << "\n";
    }
    frame_log.close();
}
int FreestyleExperiment::GetCurrentTrial() const
{
    return 0;
}

int FreestyleExperiment::GetTotalTrials() const
{
    return 0;
}

bool FreestyleExperiment::ShouldDrawScene() const
{
    return true;
}
bool FreestyleExperiment::ShouldDrawTarget() const
{
    return true;
}
bool FreestyleExperiment::IsResponse() const
{
    return false;
}
bool FreestyleExperiment::IsStart() const
{
    return false;
}
bool FreestyleExperiment::IsCompleted() const
{
    return m_isExperimentCompleted;
}

glm::vec2 FreestyleExperiment::getCurrentRadius() const
{
    std::cout << "Current radius: " << std::endl;
    return angleToNormRadius(foveaflex->getCurrentRadius());
}

glm::vec2 FreestyleExperiment::getTrueGazePosition() const
{
    return predictedPosition;
}
