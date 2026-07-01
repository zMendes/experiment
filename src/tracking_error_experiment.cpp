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

TrackingErrorExperiment::TrackingErrorExperiment(IEyeTracker *tracker, std::mutex& gazeMutex, std::vector<EyeSample>& raw_gaze_log, std::vector<FrameLog>& frame_logs, Target *target)
    : m_tracker(tracker), gaze_mutex(&gazeMutex), raw_gaze_log(raw_gaze_log), frame_logs(frame_logs), m_target(target)
{
    std::cout << "TrackingErrorExperiment initialized." << std::endl;
}

void TrackingErrorExperiment::Update(float dt)
{
}

void TrackingErrorExperiment::NextTrial(int chosenConfig)
{
}

int TrackingErrorExperiment::GetCurrentTrial()
{
    return m_currentTrial;
}

int TrackingErrorExperiment::GetTotalTrials()
{
    return 0;
}

bool TrackingErrorExperiment::IsResponse()
{
    return true;
}
bool TrackingErrorExperiment::IsStart()
{
    return false;
}
bool TrackingErrorExperiment::IsCompleted()
{
    return false;
}

glm::vec2 TrackingErrorExperiment::getTrueGazePosition()
{
    return trueGazePosition;
}

void TrackingErrorExperiment::SaveResultsCsv() const
{
    std::ofstream frame_log("tracking_error_frame_log.csv");
    frame_log << "timestamp, target_x, target_y, last_gaze_x, last_gaze_y, predicted_x, predicted_y, current_error\n";
    for (const auto &log : frame_logs)
    {
        frame_log << log.timestamp << "," << log.targetPos.x << "," << log.targetPos.y << "," << log.gazePos.x << "," << log.gazePos.y << "," << log.predictedPos.x << "," << log.predictedPos.y << "," << log.currentError << "\n";
    }
}