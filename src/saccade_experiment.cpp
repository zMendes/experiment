#include "saccade_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

SaccadeExperiment::SaccadeExperiment(Target *target, const std::vector<float> &radii)
    : m_target(target)
{
    for (int i = 0; i < (int)radii.size(); i++)
    {
        for (int j = 0; j < (int)DROPOFF_PERCENTAGES.size(); j++)
        {
            float r1 = radii[i];
            float dropoff = DROPOFF_PERCENTAGES[j];
            FoveationConfig a{FoveationMode::STATIC, angleToNormRadius(r1), angleToNormRadius(std::max(10.0f, r1 * 2.0f)), dropoff};
            for (int n = 0; n < m_trialsPerPair; n++)
            {
                m_trials.push_back(a);
            }
        }
    }
    MyRandom::Shuffle(m_trials);
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    m_target->getTwoRandomPositions();
    m_phase = MyRandom::RandomPhase();
    foveaflex = new FoveaFlex(m_trials[0]);
    gazePredictor = std::unique_ptr<GazePredictor>(new GazePredictor(MODEL_PATH));
    gazeHistory = std::deque<glm::vec2>();

    #ifdef INCLUDE_PUPIL
    pupil = std::make_unique<Pupil>(gazeHistory, raw_gaze_log, gaze_mutex);
        if (!pupil->connect())
            std::cout << "Pupil eye tracker failed to connect." << std::endl;
        else {
            isPupil = true;
            pupil->start();
        }
    #endif

}

void SaccadeExperiment::Update(float dt)
{
    m_phaseTimer += dt;
    glm::vec2 gazeSample;
    if (!isPupil)
    {
        gazeSample = m_target->getPositionNormalized();
        gazeSample = normToAngle(gazeSample);
        gazeHistory.push_back(gazeSample);
    }
    trueGazePosition = gazeSample; // if there are less than 10 samples, use current

    switch (m_phase)
    {
    case ExperimentPhase::FOVEAFLEX:
    case (ExperimentPhase::FIXED):
        if (gazeHistory.size() > GAZE_HISTORY_SIZE)
            gazeHistory.pop_front();

        if (gazeHistory.size() == GAZE_HISTORY_SIZE)
            //trueGazePosition = angleToNorm(gazePredictor->predict(gazeHistory));
            trueGazePosition = angleToNorm(gazeHistory.back());
        if (m_showSaccadeDirTime < m_phaseTimer && m_phaseTimer < m_saccadeTime)
            m_target->setShowArrow(true);
        else
            m_target->setShowArrow(false);
        if (m_phase == ExperimentPhase::FOVEAFLEX)
            foveaflex->update(m_target->getPositionNormalized(), trueGazePosition);
        if (m_phaseTimer >= m_saccadeTime && !m_saccadeDone)
        {
            m_target->toNextPosition();
            m_saccadeDone = true;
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
            gazeHistory.clear();
            if (m_previousPhase == ExperimentPhase::FIXED)
                m_phase = ExperimentPhase::FOVEAFLEX;
            else
                m_phase = ExperimentPhase::FIXED;
            m_previousPhase = ExperimentPhase::PAUSE;
            isSecondClip = true;
        }

        break;

    case ExperimentPhase::RESPONSE:
        m_previousPhase = ExperimentPhase::RESPONSE;
        break;
    default:
        break;
    }
}

void SaccadeExperiment::NextTrial(int chosenConfig)
{
    if (m_phase != ExperimentPhase::RESPONSE)
        return;

    if (firstClipMode == ExperimentPhase::FIXED)
        m_results.push_back(chosenConfig == 0 ? 0 : 1);
    else
        m_results.push_back(chosenConfig == 0 ? 1 : 0);

    m_currentTrial++;

    if (m_currentTrial >= static_cast<int>(m_trials.size()))
    {
        std::cout << "Experiment completed!\n";
        SaveResultsCsv();
        return;
    }

    m_phaseTimer = 0.0f;
    m_saccadeDone = false;
    m_target->getTwoRandomPositions();
    m_phase = MyRandom::RandomPhase();
    foveaflex->changeConfig(m_trials[m_currentTrial]);
    firstClipMode = m_phase;
    isSecondClip = false;
    gazeHistory.clear();
}

void SaccadeExperiment::SaveResultsCsv() const
{
    std::ofstream results("results.csv");
    results << "trial, radius, %dropoff, chosen\n";
    for (size_t i = 0; i < m_results.size(); ++i)
    {
        results << i << "," << round(normRadiusToAngle(m_trials[i].innerRadius)) << "," << round(m_trials[i].minRadiusPercentage * 100.0f) << "," << (m_results[i] == 0 ? "FIXED" : "FOVEAFLEX") << "\n";
    }
    std::ofstream file("gaze_log.csv");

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
    return m_phase != ExperimentPhase::PAUSE && m_phase != ExperimentPhase::RESPONSE;
}
bool SaccadeExperiment::ShouldDrawTarget()
{
    return m_phase != ExperimentPhase::RESPONSE;
}
bool SaccadeExperiment::IsResponse()
{
    return m_phase == ExperimentPhase::RESPONSE;
}
bool SaccadeExperiment::IsCompleted()
{
    return m_currentTrial >= static_cast<int>(m_trials.size());
}

glm::vec2 SaccadeExperiment::getCurrentRadius()
{
    if (m_phase == ExperimentPhase::FIXED)
        return m_trials[m_currentTrial].innerRadius;
    else if (m_phase == ExperimentPhase::FOVEAFLEX)
        return foveaflex->getCurrentRadius();
    else
        return glm::vec2(0.0f, 0.0f);
}

glm::vec2 SaccadeExperiment::getTrueGazePosition()
{
    return trueGazePosition;
}