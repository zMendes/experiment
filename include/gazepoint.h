#pragma once
//Needed for asio
#define ASIO_STANDALONE
#if defined(_WIN32)
    #ifndef _WIN32_WINNT
        #define _WIN32_WINNT 0x0601
    #endif
#endif
#include "asio/asio.hpp"

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <glm/glm.hpp>
#include "eyetracker.h"

class Gazepoint : public IEyeTracker {
public:
    Gazepoint(std::deque<glm::vec2>& gaze_history,
              std::vector<EyeSample>& raw,
              std::mutex& mutex);

    ~Gazepoint();

    bool connect() override;
    void start() override;
    void stop() override;
    void update() override; // no-op, streaming happens in thread
    std::vector<eyeSample> getSamplesSinceLastUpdate();

private:
    void listen();
    bool sendCommand(const std::string& cmd);
    void parseRecord(const std::string& rec);

    static bool getAttr(const std::string& s, const std::string& key, std::string& out);

private:
    const char *HOST = "127.0.0.1";
    unsigned short PORT = 4242;
    std::mutex& gaze_mutex_;
    std::deque<glm::vec2>& gaze_history;
    std::vector<EyeSample>& raw_gaze_log;

    asio::io_context io_;
    asio::ip::tcp::socket socket_{io_};

    std::thread listen_thread_;
    std::atomic<bool> running_{false};
    std::vector<eyeSample> samplesSinceLastUpdate_;
    bool connected_ = false;
};