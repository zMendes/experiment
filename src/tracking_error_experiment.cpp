#include "tracking_error_experiment.h"
#include <iostream>
#include <fstream>
#include "utils.h"
#include "my_random.h"
#include "constants.h"

TrackingErrorExperiment::TrackingErrorExperiment(GazePipeline *gazePipeline, std::vector<EyeSample> &raw_gaze_log, Target *target, const std::string subjectPath_, const bool isFirstExperiment_)
    : gazePipeline(gazePipeline), raw_gaze_log(raw_gaze_log), m_target(target), subjectPath(subjectPath_), isFirstExperiment(isFirstExperiment_)
{
    float startX = SCR_WIDTH / 2.0f - CONTENT_WIDTH / 2.0f;
    float startY = SCR_HEIGHT / 2.0f + CONTENT_HEIGHT / 2.0f;
    float usableWidth = CONTENT_WIDTH - 2.0f * padX;
    float usableHeight = CONTENT_HEIGHT - 2.0f * padY;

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
}

void TrackingErrorExperiment::Update(float dt)
{
    if (m_isCompleted)
        return;
    gazePipeline->update(dt);
    m_targetTimer += dt;
    m_target->setPosition(m_targetPositions[m_currentPos]);
    // if m_targetTimer is inside gazeRange, record gaze position
    if (m_targetTimer >= gaze_range && m_targetTimer <= m_targetTime - gaze_range && m_isRunning)
    {
        glm::vec2 trueGazePosition = getTrueGazePosition();
        m_targetGazePositions.push_back(trueGazePosition);
        potential_frame_logs.push_back({glfwGetTime(), trueGazePosition, gazePipeline->getCurrentRawGaze(), m_targetPositions[m_currentPos] / glm::vec2(SCR_WIDTH, SCR_HEIGHT)});
    }

    if (m_targetTimer >= m_targetTime && m_isRunning)
    {
        m_isWaitingResponse = true;
        m_isRunning = false;
        m_tries++;

        passedTargetErrorCheck = checkTargetErrorOk();
        if (!passedTargetErrorCheck && m_tries < MAX_TRIES)
        {
            potential_frame_logs.clear();
            return;
        }
        passedTargetErrorCheck = true;
        frame_logs.insert(frame_logs.end(), potential_frame_logs.begin(), potential_frame_logs.end());
        potential_frame_logs.clear();
        m_currentPos++;
        m_tries = 0;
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

int TrackingErrorExperiment::GetCurrentTrial() const
{
    return m_currentPos;
}

int TrackingErrorExperiment::GetTotalTrials() const
{
    return 0;
}

bool TrackingErrorExperiment::IsResponse() const
{
    return m_isWaitingResponse;
}
bool TrackingErrorExperiment::IsStart() const
{
    return !m_isCompleted;
}
bool TrackingErrorExperiment::IsCompleted() const
{
    return m_isCompleted;
}
bool TrackingErrorExperiment::ShouldTryAgain() const
{
    return !passedTargetErrorCheck;
}

glm::vec2 TrackingErrorExperiment::getTrueGazePosition() const
{
    return gazePipeline->getCurrentFilteredGaze();
}

bool TrackingErrorExperiment::ShouldDrawScene() const
{
    return true;
}

bool TrackingErrorExperiment::ShouldDrawTarget() const
{
    return true;
}

void TrackingErrorExperiment::SaveResultsCsv() const
{
    std::ofstream frame_log;
    if (isFirstExperiment)
        frame_log.open(subjectPath + "/tracking_error_log_init.csv");
    else
        frame_log.open(subjectPath + "/tracking_error_log_end.csv", std::ios::app);

    frame_log << "timestamp, target_x, target_y, raw_gaze_x, raw_gaze_y, pf_gaze_x, pf_gaze_y \n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << normToAngle(log.targetPos).x << "," << normToAngle(log.targetPos).y << "," << normToAngle(log.rawGazePos).x << "," << normToAngle(log.rawGazePos).y << "," << normToAngle(log.gazePos).x << "," << normToAngle(log.gazePos).y << "\n";
    }
    frame_log.close();
}

bool TrackingErrorExperiment::checkTargetErrorOk()
{
    if (m_targetGazePositions.empty())
        return false;
    glm::vec2 targetPos = normToAngle(m_targetPositions[m_currentPos] / glm::vec2(SCR_WIDTH, SCR_HEIGHT));
    float error_cum = 0.0f;
    for (auto &gaze : m_targetGazePositions)
    {
        float error = glm::length(normToAngle(gaze) - targetPos);
        error_cum += error;
    }
    float error_avg = error_cum / static_cast<float>(m_targetGazePositions.size());
    m_targetGazePositions.clear();
    return error_avg <= ACCEPTABLE_ERROR_DEG;
}