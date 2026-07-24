#include "tracking_error_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"
#ifdef USE_PUPIL
#include "pupil.h"
#endif
#ifdef USE_BEAM
#include "beam.h"
#endif
#ifdef USE_TOBII
#include "tobii.h"
#endif

TrackingErrorExperiment::TrackingErrorExperiment(IEyeTracker *tracker, std::mutex &gazeMutex, std::deque<glm::vec2> &gaze_history, std::vector<EyeSample> &raw_gaze_log, Target *target, const std::string subjectPath_, const bool isFirstExperiment_)
    : m_tracker(tracker), gaze_mutex(&gazeMutex), gazeHistory(&gaze_history), raw_gaze_log(raw_gaze_log), m_target(target), subjectPath(subjectPath_), isFirstExperiment(isFirstExperiment_)
{
    float startX = SCR_WIDTH / 2.0f - TEXTURE_WIDTH / 2.0f;
    float startY = SCR_HEIGHT / 2.0f + TEXTURE_HEIGHT / 2.0f;
    float usableWidth = TEXTURE_WIDTH - 2.0f * padX;
    float usableHeight = TEXTURE_HEIGHT - 2.0f * padY;

    float stepX = usableWidth / (cols - 1);
    float stepY = usableHeight / (rows - 1);

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            float x = startX + padX + col * stepX;
            float y = startY - padY - row * stepY; // top to bottom
            m_targetPositions.push_back(glm::vec2(x, y));
        }
    }

    m_target->setBlinking(false);
    frame_logs = std::vector<ErrorFrameLog>();
    gazeHistory->clear();
    if (m_tracker && m_tracker->connect())
    {
        m_tracker->start();
    }
    else
        m_isCompleted = true;
}

void TrackingErrorExperiment::Update(float dt)
{
    if (m_isCompleted)
        return;
    m_tracker->update();
    m_targetTimer += dt;
    m_target->setPosition(m_targetPositions[m_currentPos]);
    // if m_targetTimer is inside gazeRange, record gaze position
    if (m_targetTimer >= gaze_range && m_targetTimer <= m_targetTime - gaze_range && m_isRunning)
    {
        frame_logs.push_back({glfwGetTime(), gazeHistory->empty() ? glm::vec2(0.0f, 0.0f) : gazeHistory->back(), m_targetPositions[m_currentPos]/glm::vec2(SCR_WIDTH, SCR_HEIGHT)});
    }

    if (m_targetTimer >= m_targetTime && m_isRunning)
    {
        m_isRunning = false;
        m_isWaitingResponse = true;
        m_currentPos++;
    }
    if (m_currentPos >= m_targets)
    {
        m_isCompleted = true;
        SaveResultsCsv();
    }
}

void TrackingErrorExperiment::NextTrial(int chosenConfig)
{
    m_isRunning = true;
    m_isWaitingResponse = false;
    m_targetTimer = 0.0f;
}

int TrackingErrorExperiment::GetCurrentTrial()
{
    return m_currentPos;
}

int TrackingErrorExperiment::GetTotalTrials()
{
    return 0;
}

bool TrackingErrorExperiment::IsResponse()
{
    return m_isWaitingResponse;
}
bool TrackingErrorExperiment::IsStart()
{
    return !m_isCompleted;
}
bool TrackingErrorExperiment::IsCompleted()
{
    return m_isCompleted;
}

glm::vec2 TrackingErrorExperiment::getTrueGazePosition()
{
    return gazeHistory->empty() ? glm::vec2(0.0f, 0.0f) : gazeHistory->back();
}

void TrackingErrorExperiment::SaveResultsCsv() const
{
    std::ofstream frame_log;
    if (isFirstExperiment)
        frame_log.open(subjectPath + "/tracking_error_log_init.csv");
    else
        frame_log.open(subjectPath + "/tracking_error_log_end.csv", std::ios::app);

    frame_log << "timestamp, target_x, target_y, gaze_x, gaze_y, \n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << normToAngle(log.targetPos).x << "," << normToAngle(log.targetPos).y << "," << log.gazePos.x << "," << log.gazePos.y << "\n";
    }
    frame_log.close();
}