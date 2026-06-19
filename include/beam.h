#pragma once

#include "experiment.h"
#include "eyeware/beam_eye_tracker.h"
#include "eyetracker.h"

#include <deque>
#include <glm/glm.hpp>
#include <memory>
#include <mutex>
#include <vector>

class Beam : public IEyeTracker, public eyeware::beam_eye_tracker::TrackingListener {
public:
    Beam(std::deque<glm::vec2>& gaze_history,
         std::vector<EyeSample>& raw_gaze_log,
         std::mutex& mutex);

    bool connect() override;
    void start() override;
    void stop() override;
    ~Beam() override;

    void on_tracking_data_reception_status_changed(
        eyeware::beam_eye_tracker::TrackingDataReceptionStatus status) override;

    void on_tracking_state_set_update(
        const eyeware::beam_eye_tracker::TrackingStateSet& tracking_state_set,
        const eyeware::beam_eye_tracker::Timestamp timestamp) override;

private:
    static eyeware::beam_eye_tracker::ViewportGeometry makeViewportGeometry();

    std::mutex& gaze_mutex_;
    std::deque<glm::vec2>& gaze_history;
    std::vector<EyeSample>& raw_gaze_log;

    std::unique_ptr<eyeware::beam_eye_tracker::API> m_api_;
    eyeware::beam_eye_tracker::TRACKING_LISTENER_HANDLE m_listener_handle{
        eyeware::beam_eye_tracker::INVALID_TRACKING_LISTENER_HANDLE
    };
};