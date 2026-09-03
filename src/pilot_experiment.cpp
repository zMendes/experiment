#include "pilot_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

Pilot::Pilot(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, std::vector<FrameLog> &frame_logs, Target *target, const std::string subjectPath_)
    : gazePipeline(gazePipeline), raw_gaze_log(raw_gaze_log), frame_logs(frame_logs), m_target(target), subjectPath(subjectPath_)
{
    m_trialsPerPair = N_REPETITIONS_CLIP;
    std::vector<SaccadeType> saccadeTypes = {SaccadeType::SMALL, SaccadeType::MEDIUM, SaccadeType::LARGE, SaccadeType::NONE};
    for (int i = 0; i < (int)RADII_PILOT_SACCADES.size(); i++)
    {
            for (SaccadeType saccadeType : saccadeTypes)
            {
                float r1 = RADII_PILOT_SACCADES[i];
                FoveationConfig a{FoveationMode::STATIC, r1, r1 * 2.0f, 0.0f};
                ExperimentConfig config{a, saccadeType};
                for (int n = 0; n < m_trialsPerPair; n++)
                {
                    m_trials.push_back(config);
                }
        }
    }
    for (int i = 0; i < (int)RADII_PILOT.size(); i++)
    {
        float r1 = RADII_PILOT[i];
        FoveationConfig a{FoveationMode::STATIC, r1, r1 * 2.0f, 0.0f};
        ExperimentConfig config{a, SaccadeType::NONE};
        for (int n = 0; n < m_trialsPerPair; n++)
        {
            m_trials.push_back(config);
        }
    }
    MyRandom::Shuffle(m_trials);
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    m_target->setNextClipSaccadeType(m_trials[m_currentTrial].saccadeType);
    m_target->getTwoRandomPositions();
    m_phase = ExperimentPhase::START;
}

void Pilot::Update(float dt)
{
    gazePipeline->update(dt);
    m_phaseTimer += dt;

    switch (m_phase)
    {
    case ExperimentPhase::NOT_FOVEATED:
    case (ExperimentPhase::FIXED):
        predictedPosition = gazePipeline->getPredictedGaze(dt);
        if ((m_phaseTimer > m_timeBlinking && !m_saccadeDone) || m_phaseTimer - m_saccadeTime > m_timeBlinking)
            m_target->setBlinking(false);
        if (m_showSaccadeDirTime < m_phaseTimer && m_phaseTimer < m_saccadeTime)
            m_target->setShowArrow(true);
        else
            m_target->setShowArrow(false);

        if (m_phaseTimer >= m_saccadeTime && !m_saccadeDone)
        {
            m_target->toNextPosition();
            m_saccadeDone = true;
            m_target->setBlinking(true);
        }

        if (m_phaseTimer >= m_clipTime)
        {
            m_previousPhase = m_phase;

            if (isSecondClip)
                m_phase = ExperimentPhase::RESPONSE;
            else
                m_phase = ExperimentPhase::PAUSE;
            m_phaseTimer = 0.0f;
        }
        break;

    case ExperimentPhase::PAUSE:
        if (m_phaseTimer >= m_pauseTime)
        {
            m_phaseTimer = 0.0f;
            m_saccadeDone = false;
            m_target->getTwoRandomPositions();
            if (m_previousPhase == ExperimentPhase::FIXED)
                m_phase = ExperimentPhase::NOT_FOVEATED;
            else
                m_phase = ExperimentPhase::FIXED;
            m_previousPhase = ExperimentPhase::PAUSE;
            isSecondClip = true;
            m_target->setBlinking(true);
        }

        break;

    case ExperimentPhase::RESPONSE:
        m_previousPhase = ExperimentPhase::RESPONSE;
        break;
    case ExperimentPhase::START:
        m_previousPhase = ExperimentPhase::START;
        break;
    default:
        break;
    }


    double timestamp = glfwGetTime();
    lastPredictedGaze = predictedPosition;
    glm::vec2 lastGaze = gazePipeline->getCurrentFilteredGaze();
    glm::vec2 lastRawGaze = gazePipeline->getCurrentRawGaze();
    frame_logs.push_back({timestamp, m_currentTrial, m_trials[m_currentTrial], m_phase, lastRawGaze, lastGaze, predictedPosition, m_target->getPositionNormalized(), getCurrentRadius(), 0.0f, 0.0f});
}

void Pilot::NextTrial(int chosenConfig)
{
    if (m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START)
        return;

    if (m_phase == ExperimentPhase::RESPONSE)
    {
        if (firstClipMode == ExperimentPhase::FIXED)
            m_results.push_back(chosenConfig == 1 ? 1 : 0);
        else
            m_results.push_back(chosenConfig == 1 ? 0 : 1);
        m_currentTrial++;

        if (m_currentTrial >= static_cast<int>(m_trials.size()))
        {
            std::cout << "Experiment completed!\n";
            SaveResultsCsv();
            return;
        }
        m_phase = ExperimentPhase::START;
        return;
    }

    m_phaseTimer = 0.0f;
    m_saccadeDone = false;
    m_target->setNextClipSaccadeType(m_trials[m_currentTrial].saccadeType);
    m_target->getTwoRandomPositions();
    m_phase = MyRandom::RandomPhase(1,2);
    firstClipMode = m_phase;
    isSecondClip = false;
    m_target->setBlinking(true);
}

void Pilot::SaveResultsCsv() const
{
    std::ofstream results(subjectPath + "/results_pilot.csv");
    results << "trial, radius, saccade_type, chosen\n";
    for (size_t i = 0; i < m_results.size(); ++i)
    {
        results << i << "," << m_trials[i].foveationConfig.innerRadius << "," << saccadeTypeToString(m_trials[i].saccadeType) << "," << (m_results[i] == 0 ? "NOT_FOVEATED" : "FIXED") << "\n";
    }

    std::ofstream frame_log(subjectPath + "/frame_log_pilot.csv");
    frame_log << "timestamp, trial, radius, saccade_type, phase, target_x, target_y, raw_gaze_x, raw_gaze_y, pf_gaze_x, pf_gaze_y, predicted_x, predicted_y\n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << log.trial << "," << log.config.foveationConfig.innerRadius << "," << saccadeTypeToString(log.config.saccadeType) << "," << toString(log.phase) << "," << normToAngle(log.targetPos).x << "," << normToAngle(log.targetPos).y << "," << normToAngle(log.rawGazePos).x << "," << normToAngle(log.rawGazePos).y << "," << normToAngle(log.gazePos).x << "," << normToAngle(log.gazePos).y << "," << normToAngle(log.predictedPos).x << "," << normToAngle(log.predictedPos).y << "\n";
    }
}
int Pilot::GetCurrentTrial() const
{
    return m_currentTrial;
}

int Pilot::GetTotalTrials() const
{
    return static_cast<int>(m_trials.size());
}

bool Pilot::ShouldDrawScene() const
{
    return m_phase != ExperimentPhase::PAUSE && m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START;
}
bool Pilot::ShouldDrawTarget() const
{
    return m_phase != ExperimentPhase::RESPONSE;
}
bool Pilot::IsResponse() const
{
    return m_phase == ExperimentPhase::RESPONSE;
}
bool Pilot::IsStart() const
{
    return m_phase == ExperimentPhase::START;
}
bool Pilot::IsCompleted() const
{
    return m_currentTrial >= static_cast<int>(m_trials.size());
}

glm::vec2 Pilot::getCurrentRadius() const
{
    if (m_phase == ExperimentPhase::FIXED)
        return angleToNormRadius(m_trials[m_currentTrial].foveationConfig.innerRadius);
    else
        return glm::vec2(0.0f, 0.0f);
}

glm::vec2 Pilot::getTrueGazePosition() const
{
    return predictedPosition;
}
