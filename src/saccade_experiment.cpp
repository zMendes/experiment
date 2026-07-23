#include "saccade_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

SaccadeExperiment::SaccadeExperiment(IEyeTracker *  tracker, std::mutex& gazeMutex, std::deque<glm::vec2>& gaze_history, std::vector<EyeSample>& raw_gaze_log, std::vector<FrameLog>& frame_logs, Target *target, const std::vector<float> &radii, const std::string subjectPath_)
    : m_tracker(tracker), gaze_mutex(&gazeMutex), gazeHistory(&gaze_history), raw_gaze_log(raw_gaze_log), frame_logs(frame_logs), m_target(target), subjectPath(subjectPath_)
{
    m_trialsPerPair = N_REPETITIONS_CLIP;
    std::vector<SaccadeType> saccadeTypes = {SaccadeType::SMALL, SaccadeType::MEDIUM, SaccadeType::LARGE};
    for (int i = 0; i < (int)radii.size(); i++)
    {
        for (int j = 0; j < (int)DROPOFF_PERCENTAGES.size(); j++)
        {
            for (SaccadeType saccadeType : saccadeTypes)
            {
                float r1 = radii[i];
                float dropoff = DROPOFF_PERCENTAGES[j];
                FoveationConfig a{FoveationMode::STATIC, r1, r1 * 2.0f, dropoff};
                ExperimentConfig config{a, saccadeType};
                for (int n = 0; n < m_trialsPerPair; n++)
                {
                    m_trials.push_back(config);
                }
            }
        }
    }
    MyRandom::Shuffle(m_trials);
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    m_target->setNextClipSaccadeType(m_trials[m_currentTrial].saccadeType);
    m_target->getTwoRandomPositions();
    m_phase = ExperimentPhase::START;
    foveaflex = new FoveaFlex(m_trials[0].foveationConfig);
    gazeHistory->clear();
    gazePredictor = std::unique_ptr<GazePredictor>(new GazePredictor(MODEL_PATH));
    if (m_tracker && m_tracker->connect())
    {
        m_tracker->start();
        isEyeTracking = true;
    }
    else
        std::cerr << "Failed to connect to eye tracker." << std::endl;
}

void SaccadeExperiment::Update(float dt)
{
    if (m_tracker)
        m_tracker->update();
    m_phaseTimer += dt;
    glm::vec2 gazeSample = trueGazePosition;
    if (!isEyeTracking)
    {
        gazeSample = m_target->getPositionNormalized();
        gazeSample = normToAngle(gazeSample);
        gazeHistory->push_back(gazeSample);
    }
    trueGazePosition = gazeSample; // if there are less than 10 samples, use current

    switch (m_phase)
    {
    case ExperimentPhase::FOVEAFLEX:
    case (ExperimentPhase::FIXED):
        if (gazeHistory->size() > GAZE_HISTORY_SIZE)
            gazeHistory->pop_front();

        if (gazeHistory->size() == GAZE_HISTORY_SIZE)
            trueGazePosition = angleToNorm(gazePredictor->predict(*gazeHistory));
        if ((m_phaseTimer > m_timeBlinking && !m_saccadeDone) || m_phaseTimer - m_saccadeTime > m_timeBlinking)
            m_target->setBlinking(false);
        if (m_showSaccadeDirTime < m_phaseTimer && m_phaseTimer < m_saccadeTime)
            m_target->setShowArrow(true);
        else
            m_target->setShowArrow(false);
        if (m_phase == ExperimentPhase::FOVEAFLEX && gazeHistory->size() > 1 && isEyeTracking && m_tracker->hasNewSampleSinceLastUpdate())
            foveaflex->update(gazeHistory->back(), normToAngle(trueGazePosition));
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
            gazeHistory->clear();
            if (m_previousPhase == ExperimentPhase::FIXED)
                m_phase = ExperimentPhase::FOVEAFLEX;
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
    // get current timestamp
    double timestamp = glfwGetTime();
    glm::vec2 lastGaze = gazeHistory->empty() ? glm::vec2(0.0f) : gazeHistory->back();
    frame_logs.push_back({timestamp, m_currentTrial, m_trials[m_currentTrial], m_phase, angleToNorm(lastGaze), trueGazePosition, m_target->getPositionNormalized(), getCurrentRadius(), m_phase == ExperimentPhase::FOVEAFLEX ? foveaflex->getCurrentError() : 0.0f, m_phase == ExperimentPhase::FOVEAFLEX ? foveaflex->getDeltaError() : 0.0f});
}

void SaccadeExperiment::NextTrial(int chosenConfig)
{
    if (m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START)
        return;

    if (m_phase == ExperimentPhase::RESPONSE)
    {
        if (firstClipMode == ExperimentPhase::FIXED)
            m_results.push_back(chosenConfig == 1 ? 0 : 1);
        else
            m_results.push_back(chosenConfig == 1 ? 1 : 0);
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
    m_phase = MyRandom::RandomPhase();
    foveaflex->changeConfig(m_trials[m_currentTrial].foveationConfig);
    firstClipMode = m_phase;
    isSecondClip = false;
    gazeHistory->clear();
    m_target->setBlinking(true);

}

void SaccadeExperiment::SaveResultsCsv() const
{
    std::ofstream results(subjectPath + "/results.csv");
    results << "trial, radius, dropoff, saccade_type, chosen\n";
    for (size_t i = 0; i < m_results.size(); ++i)
    {
        results << i << "," << m_trials[i].foveationConfig.innerRadius << "," << round(m_trials[i].foveationConfig.minRadiusPercentage * 100.0f) << "," << (int) m_trials[i].saccadeType << "," <<(m_results[i] == 0 ? "FIXED" : "FOVEAFLEX") << "\n";
    }
    // if include pupil or beam, save gaze log
    if (isEyeTracking)
    {
        std::ofstream raw_gaze(subjectPath + "/gaze_log.csv");
        raw_gaze << "timestamp, confidence, norm_x, norm_y, deg_x, deg_y\n";
        for (const auto &sample : raw_gaze_log)
        {
            raw_gaze << sample.timestamp << "," << sample.confidence << "," << sample.screenNorm.x << "," << sample.screenNorm.y << ", " << sample.dva.x << "," << sample.dva.y << "\n";
        }
    }
    std::ofstream frame_log(subjectPath + "/frame_log.csv");
    frame_log << "timestamp, trial, radius, dropoff, saccade_type, phase, target_x, target_y, last_gaze_x, last_gaze_y, predicted_x, predicted_y, current_radius, error, delta_error\n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << log.trial << "," << log.config.foveationConfig.innerRadius << "," << round(log.config.foveationConfig.minRadiusPercentage * 100.0f) << "," << (int) log.config.saccadeType << "," << toString(log.phase) << "," << log.targetPos.x << "," << log.targetPos.y << "," << log.gazePos.x << "," << log.gazePos.y << "," << log.predictedPos.x << "," << log.predictedPos.y << "," << normRadiusToAngle(log.currentRadius) << "," << log.currentError << "," << log.deltaError << "\n";
    }
}
int SaccadeExperiment::GetCurrentTrial()
{
    return m_currentTrial;
}

int SaccadeExperiment::GetTotalTrials()
{
    return static_cast<int>(m_trials.size());
}

bool SaccadeExperiment::ShouldDrawScene()
{
    return m_phase != ExperimentPhase::PAUSE && m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START;
}
bool SaccadeExperiment::ShouldDrawTarget()
{
    return m_phase != ExperimentPhase::RESPONSE;
}
bool SaccadeExperiment::IsResponse()
{
    return m_phase == ExperimentPhase::RESPONSE;
}
bool SaccadeExperiment::IsStart()
{
    return m_phase == ExperimentPhase::START;
}
bool SaccadeExperiment::IsCompleted()
{
    return m_currentTrial >= static_cast<int>(m_trials.size());
}

glm::vec2 SaccadeExperiment::getCurrentRadius()
{
    if (m_phase == ExperimentPhase::FIXED)
        return angleToNormRadius(m_trials[m_currentTrial].foveationConfig.innerRadius);
    else if (m_phase == ExperimentPhase::FOVEAFLEX)
        return angleToNormRadius(foveaflex->getCurrentRadius());
    else
        return glm::vec2(0.0f, 0.0f);
}

glm::vec2 SaccadeExperiment::getTrueGazePosition()
{
    return trueGazePosition;
}

