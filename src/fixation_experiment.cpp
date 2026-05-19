#include "fixation_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

FixationExperiment::FixationExperiment(Target *target, const std::vector<float> &radii)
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
    target->SetToCenter();
}

void FixationExperiment::Update(float dt)
{
    m_phaseTimer += dt;
    switch (m_phase)
    {
    case ExperimentPhase::FIRST_CLIP:

        if (m_phaseTimer >= m_clipTime)
        {
            m_phase = ExperimentPhase::PAUSE;
            m_phaseTimer = 0.0f;
        }
        break;

    case ExperimentPhase::PAUSE:
        if (m_phaseTimer >= m_pauseTime)
        {
            m_phase = ExperimentPhase::SECOND_CLIP;
            m_phaseTimer = 0.0f;
            m_phaseTimer = 0.0f;
        }
        break;

    case ExperimentPhase::SECOND_CLIP:

        if (m_phaseTimer >= m_clipTime)
        {
            m_phase = ExperimentPhase::RESPONSE;
            m_phaseTimer = 0.0f;
        }

        break;

    case ExperimentPhase::RESPONSE:
        break;
    }
}

void FixationExperiment::NextTrial(int chosenConfig)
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
}

void FixationExperiment::SaveResultsCsv() const
{
    std::ofstream file("results.csv");
    file << "trial, radiusA, radiusB, chosen\n";
    for (size_t i = 0; i < m_results.size(); ++i)
    {
        file << i << "," << round(normRadiusToAngle(m_trials[i].first.innerRadius)) << "," << round(normRadiusToAngle(m_trials[i].second.innerRadius)) << "," << m_results[i] << "\n";
    }
}
int FixationExperiment::GetCurrentTrial()
{
    return m_currentTrial;
}

int FixationExperiment::GetTotalTrials()
{
    return static_cast<int>(m_trials.size());
}

bool FixationExperiment::ShouldDrawScene()
{
    return m_phase != ExperimentPhase::PAUSE && m_phase != ExperimentPhase::RESPONSE;
}
bool FixationExperiment::ShouldDrawTarget()
{
    return m_phase != ExperimentPhase::RESPONSE;
}
bool FixationExperiment::IsResponse()
{
    return m_phase == ExperimentPhase::RESPONSE;
}
bool FixationExperiment::IsCompleted()
{
    return m_currentTrial >= static_cast<int>(m_trials.size());
}

float FixationExperiment::getCurrentRadius()
{
    if (m_phase == ExperimentPhase::FIRST_CLIP)
        return m_trials[m_currentTrial].first.innerRadius;
    else if (m_phase == ExperimentPhase::SECOND_CLIP)
        return m_trials[m_currentTrial].second.innerRadius;
    else
        return 0.0f;
}