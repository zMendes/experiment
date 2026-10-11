#include "saccade_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

SaccadeExperiment::SaccadeExperiment(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, std::vector<FrameLog> &frame_logs, Target *target, const std::string subjectPath_)
    : gazePipeline(gazePipeline), raw_gaze_log(raw_gaze_log), frame_logs(frame_logs), m_target(target), subjectPath(subjectPath_)
{
    m_trialsPerPair = N_REPETITIONS_CLIP;
    std::vector<SaccadeType> saccadeTypes = {SaccadeType::SMALL, SaccadeType::LARGE};
    for (int i = 0; i < (int)RADII_FOVEAFLEX.size(); i++)
    {
        for (SaccadeType saccadeType : saccadeTypes)
        {
            for (int n = 0; n < m_trialsPerPair; n++)
            {
                float r1 = RADII_FOVEAFLEX[i].first;
                float outerRadius = r1 * 2;
                float r2 = RADII_FOVEAFLEX[i].second;
                FoveationConfig a{FoveationMode::ADAPTIVE, r1, outerRadius, r2};
                ExperimentConfig config{a, saccadeType};
                m_trials.push_back(config);
            }
        }
    }
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    for (float r : RADII_FIXED)
    {
        for (SaccadeType saccadeType : saccadeTypes)
        {
            FoveationConfig a{FoveationMode::STATIC, r, r, r};
            ExperimentConfig config{a, saccadeType};
            for (int n = 0; n < m_trialsPerPair; n++)
            {
                m_trials.push_back(config);
            }
        }
    }
    std::cout << "Generated " << m_trials.size() << " trials.\n";
    MyRandom::Shuffle(m_trials);
    m_target->setNextClipSaccadeType(m_trials[m_currentTrial].saccadeType);
    m_target->getTwoRandomPositions();
    m_phase = ExperimentPhase::START;
    foveaflex = new FoveaFlex(m_trials[0].foveationConfig);
}

void SaccadeExperiment::Update(float dt)
{
    if (m_currentTrial >= static_cast<int>(m_trials.size()))
        return;

    gazePipeline->update(dt);
    m_phaseTimer += dt;

    switch (m_phase)
    {
    case ExperimentPhase::FOVEAFLEX:
    case (ExperimentPhase::FIXED):
    case (ExperimentPhase::NOT_FOVEATED):
    {
        static constexpr float PREDICTION_HORIZON_SECONDS = 0.1f;
        predictedPosition = gazePipeline->getPredictedGaze(PREDICTION_HORIZON_SECONDS);
        if ((m_phaseTimer > m_timeBlinking && !m_saccadeDone) || m_phaseTimer - m_saccadeTime > m_timeBlinking)
            m_target->setBlinking(false);
        if (m_showSaccadeDirTime < m_phaseTimer && m_phaseTimer < m_saccadeTime)
            m_target->setShowArrow(true);
        else
            m_target->setShowArrow(false);
        if (m_phase == ExperimentPhase::FOVEAFLEX && gazePipeline->hasNewSampleSinceLastUpdate())
            foveaflex->update(normToAngle(gazePipeline->getCurrentFilteredGaze()), normToAngle(lastPredictedGaze));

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
            m_target->getNextForSecondClip();
            if (m_previousPhase == ExperimentPhase::FIXED || m_previousPhase == ExperimentPhase::FOVEAFLEX)
                m_phase = ExperimentPhase::NOT_FOVEATED;
            else if (m_trials[m_currentTrial].foveationConfig.mode == FoveationMode::STATIC)
                m_phase = ExperimentPhase::FIXED;
            else if (m_trials[m_currentTrial].foveationConfig.mode == FoveationMode::ADAPTIVE)
                m_phase = ExperimentPhase::FOVEAFLEX;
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
        frame_logs.push_back({timestamp, m_currentTrial, m_trials[m_currentTrial], m_phase, lastRawGaze, lastGaze, predictedPosition, m_target->getPositionNormalized(), getCurrentRadius(), m_phase == ExperimentPhase::FOVEAFLEX ? foveaflex->getCurrentError() : 0.0f, m_phase == ExperimentPhase::FOVEAFLEX ? foveaflex->getDeltaError() : 0.0f});
    }

    void SaccadeExperiment::NextTrial(int chosenConfig)
    {
        if (m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START)
            return;

        if (m_phase == ExperimentPhase::RESPONSE)
        {
            bool foveatedWasFirst = firstClipMode == ExperimentPhase::FIXED || firstClipMode == ExperimentPhase::FOVEAFLEX;
            bool choseFirst = chosenConfig == 1;
            bool correct = choseFirst == foveatedWasFirst;

            m_results.push_back(correct ? 1 : 0);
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
        float random_f = MyRandom::Float(0.0f, 1.0f);
        if (random_f < 0.5f)
            m_phase = ExperimentPhase::NOT_FOVEATED;
        else
        {
            if (m_trials[m_currentTrial].foveationConfig.mode == FoveationMode::STATIC)
                m_phase = ExperimentPhase::FIXED;
            else if (m_trials[m_currentTrial].foveationConfig.mode == FoveationMode::ADAPTIVE)
                m_phase = ExperimentPhase::FOVEAFLEX;
        }
        foveaflex->changeConfig(m_trials[m_currentTrial].foveationConfig);
        firstClipMode = m_phase;
        isSecondClip = false;
        m_target->setBlinking(true);
    }

    void SaccadeExperiment::SaveResultsCsv() const
    {
        std::ofstream results(subjectPath + "/results.csv");
        results << "trial,mode,radius,saccade_type,chosen\n";
        for (size_t i = 0; i < m_results.size(); ++i)
        {
            results << i << "," << toString(m_trials[i].foveationConfig.mode) << "," << m_trials[i].foveationConfig.innerRadius << "," << saccadeTypeToString(m_trials[i].saccadeType) << "," << (m_results[i] == 0 ? "NOT_FOVEATED" : "FOVEATED") << "\n";
        }

        std::ofstream frame_log(subjectPath + "/frame_log.csv");
        frame_log << "timestamp,trial,mode,phase,radius,saccade_type,target_x,target_y,raw_gaze_x,raw_gaze_y,pf_gaze_x,pf_gaze_y,predicted_x,predicted_y,current_radius,error,delta_error\n";
        for (const auto &log : frame_logs)
        {
            frame_log << log.timestamp << "," << log.trial << "," << toString(log.config.foveationConfig.mode) << "," << toString(log.phase) << "," << log.config.foveationConfig.innerRadius << "," << saccadeTypeToString(log.config.saccadeType) << "," << normToAngle(log.targetPos).x << "," << normToAngle(log.targetPos).y << "," << normToAngle(log.rawGazePos).x << "," << normToAngle(log.rawGazePos).y << "," << normToAngle(log.gazePos).x << "," << normToAngle(log.gazePos).y << "," << normToAngle(log.predictedPos).x << "," << normToAngle(log.predictedPos).y << "," << normRadiusToAngle(log.currentRadius) << "," << log.currentError << "," << log.deltaError << "\n";
        }
    }
    int SaccadeExperiment::GetCurrentTrial() const
    {
        return m_currentTrial;
    }

    int SaccadeExperiment::GetTotalTrials() const
    {
        return static_cast<int>(m_trials.size());
    }

    bool SaccadeExperiment::ShouldDrawScene() const
    {
        return m_phase != ExperimentPhase::PAUSE && m_phase != ExperimentPhase::RESPONSE && m_phase != ExperimentPhase::START;
    }
    bool SaccadeExperiment::ShouldDrawTarget() const
    {
        return m_phase != ExperimentPhase::RESPONSE;
    }
    bool SaccadeExperiment::IsResponse() const
    {
        return m_phase == ExperimentPhase::RESPONSE;
    }
    bool SaccadeExperiment::IsStart() const
    {
        return m_phase == ExperimentPhase::START;
    }
    bool SaccadeExperiment::IsCompleted() const
    {
        return m_currentTrial >= static_cast<int>(m_trials.size());
    }

    glm::vec2 SaccadeExperiment::getCurrentRadius() const
    {
        if (m_phase == ExperimentPhase::FIXED)
            return angleToNormRadius(m_trials[m_currentTrial].foveationConfig.innerRadius);
        else if (m_phase == ExperimentPhase::FOVEAFLEX)
            return angleToNormRadius(foveaflex->getCurrentRadius());
        else
            return glm::vec2(0.0f, 0.0f);
    }

    glm::vec2 SaccadeExperiment::getTrueGazePosition() const
    {
        return predictedPosition;
    }

    ExperimentPhase SaccadeExperiment::getPhase() const
    {
        return m_phase;
    }