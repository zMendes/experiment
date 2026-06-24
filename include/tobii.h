#pragma once
#include <thread>
#include <mutex>
#include <deque>
#include <vector>
#include <glm/glm.hpp>
#include "eyetracker.h"
#include <tobii/tobii_gameintegration.h>


class Tobii : public IEyeTracker {
public:
    Tobii(std::deque<glm::vec2>& gaze_history, std::vector<EyeSample>& raw, std::mutex& mutex);

    ~Tobii();
    bool connect() override;
    void start() override;
    void stop() override;
    void update() override;
    bool hasNewSampleSinceLastUpdate() override;

private:
    void listen();

    std::mutex& gaze_mutex_;
    std::deque<glm::vec2>& gaze_history;
    std::vector<EyeSample>& raw_gaze_log;

    TobiiGameIntegration::ITobiiGameIntegrationApi* api;
    TobiiGameIntegration::IStreamsProvider* streamsProvider;

    bool gotNewSampleSinceLastUpdate = false;

};
