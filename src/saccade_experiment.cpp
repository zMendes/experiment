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
        for (int j = i + 1; j < (int)radii.size(); j++)
        {
            float r1 = radii[i];
            float r2 = radii[j];
            FoveationConfig a{FoveationMode::STATIC, angleToNormRadius(r1), angleToNormRadius(std::max(10.0f, r1 * 2.0f))};
            FoveationConfig b{FoveationMode::STATIC, angleToNormRadius(r2), angleToNormRadius(std::max(10.0f, r2 * 2.0f))};
            for (int i = 0; i < m_trialsPerPair; i++)
            {
                m_trials.push_back({a, b});
            }
        }
    }
    MyRandom::Shuffle(m_trials);
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    m_target->SetToCenter();
}

void SaccadeExperiment::Update(float dt)
{
    m_phaseTimer += dt;
    switch (m_phase)
    {
    case ExperimentPhase::FIRST_CLIP:
        if (m_phaseTimer >= m_saccadeTime && !m_saccadeDone)
        {
            std::cout << "Saccade!\n";
            m_target->RandomizePosition();
            m_saccadeDone = true;
        }

        if (m_phaseTimer >= m_clipTime)
        {
            m_phase = ExperimentPhase::PAUSE;
            m_phaseTimer = 0.0f;
        }
        m_previousPhase = ExperimentPhase::FIRST_CLIP;
        break;

    case ExperimentPhase::PAUSE:
        if (m_phaseTimer >= m_pauseTime)
        {
            m_phase = ExperimentPhase::SECOND_CLIP;
            m_phaseTimer = 0.0f;
            m_phaseTimer = 0.0f;
            m_saccadeDone = false;
            m_target->SetToCenter();
        }
        m_previousPhase = ExperimentPhase::PAUSE;
        break;

    case ExperimentPhase::SECOND_CLIP:

        if (m_phaseTimer >= m_saccadeTime && !m_saccadeDone)
        {
            m_target->RandomizePosition();
            m_saccadeDone = true;
        }
        if (m_phaseTimer >= m_clipTime)
        {
            m_phase = ExperimentPhase::RESPONSE;
            m_phaseTimer = 0.0f;
        }
        m_previousPhase = ExperimentPhase::SECOND_CLIP;
        break;

    case ExperimentPhase::RESPONSE:
        m_previousPhase = ExperimentPhase::RESPONSE;
        break;
    }
    // m_target->SetToCenter();
}

void SaccadeExperiment::NextTrial(int chosenConfig)
{
    if (m_phase != ExperimentPhase::RESPONSE)
        return;

    m_results.push_back(chosenConfig);
    m_currentTrial++;

    if (m_currentTrial >= static_cast<int>(m_trials.size()))
    {
        std::cout << "Experiment completed!\n";
        SaveResultsCsv();
        return;
    }

    m_phase = ExperimentPhase::FIRST_CLIP;
    m_phaseTimer = 0.0f;
    // isFirstTrial = true;
    m_saccadeDone = false;
}

void SaccadeExperiment::SaveResultsCsv() const
{
    std::ofstream file("results.csv");
    file << "trial, radiusA, radiusB, chosen\n";
    for (size_t i = 0; i < m_results.size(); ++i)
    {
        file << i << "," << round(normRadiusToAngle(m_trials[i].first.innerRadius)) << "," << round(normRadiusToAngle(m_trials[i].second.innerRadius)) << "," << m_results[i] << "\n";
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

float SaccadeExperiment::getCurrentRadius()
{
    if (m_phase == ExperimentPhase::FIRST_CLIP)
        return m_trials[m_currentTrial].first.innerRadius;
    else if (m_phase == ExperimentPhase::SECOND_CLIP)
        return m_trials[m_currentTrial].second.innerRadius;
    else
        return 0.0f;
}