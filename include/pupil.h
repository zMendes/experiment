#pragma once
#include <thread>
#include <mutex>
#include <atomic>
#include <deque>
#include <glm/glm.hpp>
#include <string>
#include <zmq.hpp>
#include "eyetracker.h"


class Pupil : public IEyeTracker {
public:
    Pupil(std::deque<glm::vec2>& gaze_history, std::vector<EyeSample>& raw, std::mutex& mutex,
          const std::string& host = "localhost", int request_port = 50020);

    ~Pupil();

private:
    void listen();

    zmq::context_t ctx_;
    std::string sub_port_;
    std::mutex& gaze_mutex_;
    std::string request_address_;
    std::string subscriber_address_;
    std::atomic<bool> should_run_;
    std::thread listen_thread_;
    std::deque<glm::vec2>& gaze_history;
    std::vector<EyeSample>& raw_gaze_log;
};
