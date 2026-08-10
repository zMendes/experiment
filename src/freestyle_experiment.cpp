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
}

void FreestyleExperiment::Update(float dt)
{
    if (gazePipeline->shouldExperimentStop())
    {
        m_isExperimentCompleted = true;
        return;
    }
    std::cout << "Begin FreestyleExperiment update" << std::endl;
    gazePipeline->update(dt);
    std::cout << "(SACCADE) gazePipeline updated" << std::endl;

    predictedPosition = gazePipeline->getPredictedGaze(dt);
    foveaflex->update(normToAngle(gazePipeline->getLastGaze()), normToAngle(lastPredictedGaze));

    double timestamp = glfwGetTime();
    lastPredictedGaze = predictedPosition;
    glm::vec2 lastGaze = gazePipeline->getLastGaze();

    frame_logs.push_back({timestamp, 0, *m_experimentConfig, ExperimentPhase::FOVEAFLEX, lastGaze, predictedPosition, m_target->getPositionNormalized(), getCurrentRadius(), foveaflex->getCurrentError(), foveaflex->getDeltaError()});

    std::cout << "End of FreestyleExperiment update" << std::endl;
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
    frame_log << "timestamp, trial, radius, dropoff, saccade_type, phase, target_x, target_y, last_gaze_x, last_gaze_y, predicted_x, predicted_y, current_radius, error, delta_error\n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << log.trial << "," << log.config.foveationConfig.innerRadius << "," << round(log.config.foveationConfig.minRadiusPercentage * 100.0f) << "," << (int)log.config.saccadeType << "," << toString(log.phase) << "," << 0.0f << "," << 0.0f << "," << log.gazePos.x << "," << log.gazePos.y << "," << log.predictedPos.x << "," << log.predictedPos.y << "," << normRadiusToAngle(log.currentRadius) << "," << log.currentError << "," << log.deltaError << "\n";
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
    return false;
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
