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
        float r1 = radii[i];
        FoveationConfig a{FoveationMode::STATIC, angleToNormRadius(r1), angleToNormRadius(std::max(10.0f, r1 * 2.0f))};
        FoveationConfig b{FoveationMode::NO, 0.0f, 0.0f};
        for (int i = 0; i < m_trialsPerPair; i++)
        {
            if (MyRandom::Int(0, 1) == 0)
                m_trials.push_back({a, b});
            else
                m_trials.push_back({b, a});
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

    const FoveationConfig *config = nullptr;

    if (m_phase == ExperimentPhase::FIRST_CLIP)
        config = &m_trials[m_currentTrial].first;
    else if (m_phase == ExperimentPhase::SECOND_CLIP)
        config = &m_trials[m_currentTrial].second;

    if (!config)
        return 0.0f;

    return (config->mode == FoveationMode::NO) ? -1.0f : config->innerRadius;
}