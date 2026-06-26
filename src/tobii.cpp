#include "tobii.h"
#include "utils.h"
#include "constants.h"
#include <glm/glm.hpp>
#include <mutex>
#include <GLFW/glfw3.h>
#include <iostream>

Tobii::Tobii(std::deque<glm::vec2> &shared_history, std::vector<EyeSample> &shared_gaze_log, std::mutex &shared_mutex) : gaze_mutex_(shared_mutex), gaze_history(shared_history), raw_gaze_log(shared_gaze_log)
{
}

Tobii::~Tobii()
{
    stop();
}

bool Tobii::connect()
{
    api = TobiiGameIntegration::GetApi("Gaze Sample");
    if (!api) {
        std::cerr << "Failed to initialize Tobii Game Integration API." << std::endl;
        return false;
    }
    streamsProvider = api->GetStreamsProvider();
    return true; // Placeholder until Tobii integration is implemented
}

void Tobii::start()
{
    api->GetTrackerController()->TrackRectangle({ 0,0,(int)SCR_WIDTH, (int) SCR_HEIGHT });
}

void Tobii::stop()
{
}

void Tobii::update()
{
    api->Update();
    const TobiiGameIntegration::GazePoint* gazePoints = nullptr;
    int count = streamsProvider->GetGazePoints(gazePoints);
    if (gazePoints != nullptr) {
        for (int i = 0; i < count; ++i) {
            const TobiiGameIntegration::GazePoint& point = gazePoints[i];
            //points from tobii are -1 to 1, convert to 0 to 1
            glm::vec2 normPos = { (point.X + 1.0f) / 2.0f, (point.Y + 1.0f) / 2.0f };
            glm::vec2 deg = normToAngle(normPos);
            std::lock_guard<std::mutex> lock(gaze_mutex_);
            gaze_history.push_back(deg);
            raw_gaze_log.push_back({glfwGetTime(), normPos, deg, 1.0, TrackerType::Tobii});
            if (gaze_history.size() > GAZE_HISTORY_SIZE)
                gaze_history.pop_front();
        }
    }
    gotNewSampleSinceLastUpdate = count > 0;

}

bool Tobii::hasNewSampleSinceLastUpdate()
{
    bool result = gotNewSampleSinceLastUpdate;
    gotNewSampleSinceLastUpdate = false;
    return result;
}