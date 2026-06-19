#include "beam.h"
#include "constants.h"
#include "utils.h"

#include <iostream>

using namespace eyeware::beam_eye_tracker;

Beam::Beam(std::deque<glm::vec2>& gaze_history,
           std::vector<EyeSample>& raw_gaze_log,
           std::mutex& mutex)
    : gaze_mutex_(mutex),
      gaze_history(gaze_history),
      raw_gaze_log(raw_gaze_log)
{
}

Beam::~Beam()
{
    stop();
}

ViewportGeometry Beam::makeViewportGeometry()
{
    Point point_00{0, SCR_HEIGHT - 1};   // bottom-left
    Point point_11{SCR_WIDTH - 1, 0};     // top-right
    return {point_00, point_11};
}

bool Beam::connect()
{
    try {
        m_api_ = std::make_unique<API>("FovDots", makeViewportGeometry());

        m_api_->attempt_starting_the_beam_eye_tracker();
        m_api_->update_viewport_geometry(makeViewportGeometry());

        const Version v = m_api_->get_version();
        std::cout << "Connected to Beam SDK version "
                  << v.major << "." << v.minor << "."
                  << v.patch << "." << v.build << std::endl;

        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "Failed to connect to Beam: " << e.what() << std::endl;
        return false;
    }
}

void Beam::start()
{
    if (!m_api_) {
        std::cerr << "Beam::start() called before connect()." << std::endl;
        return;
    }

    if (m_listener_handle != INVALID_TRACKING_LISTENER_HANDLE) {
        return;
    }

    m_listener_handle = m_api_->start_receiving_tracking_data_on_listener(this);
}

void Beam::stop()
{
    if (!m_api_) {
        return;
    }

    if (m_listener_handle != INVALID_TRACKING_LISTENER_HANDLE) {
        m_api_->stop_receiving_tracking_data_on_listener(m_listener_handle);
        m_listener_handle = INVALID_TRACKING_LISTENER_HANDLE;
    }
}

void Beam::on_tracking_data_reception_status_changed(TrackingDataReceptionStatus status)
{
    std::cout << "Beam tracking status changed: " << static_cast<int>(status) << std::endl;
}

void Beam::on_tracking_state_set_update(const TrackingStateSet& tracking_state_set,
                                        const Timestamp timestamp)
{
    const UserState& user_state = tracking_state_set.user_state();

    if (user_state.timestamp_in_seconds == NULL_DATA_TIMESTAMP) {
        return;
    }

    const auto& gaze = user_state.viewport_gaze;

    glm::vec2 screen_norm(
        static_cast<float>(gaze.normalized_point_of_regard.x),
        static_cast<float>(gaze.normalized_point_of_regard.y)
    );

    glm::vec2 deg = normToAngle(screen_norm);

    std::lock_guard<std::mutex> lock(gaze_mutex_);

    raw_gaze_log.push_back({
        static_cast<double>(user_state.timestamp_in_seconds),
        screen_norm,
        deg,
        static_cast<float>(gaze.confidence),
        TrackerType::Beam
    });

    gaze_history.push_back(deg);
    if (gaze_history.size() > 10) {
        gaze_history.pop_front();
    }
}