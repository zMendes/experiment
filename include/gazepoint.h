#pragma once
// Needed for asio
#define ASIO_STANDALONE
#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#endif
#include "asio/asio.hpp"

#include <atomic>
#include <deque>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <glm/glm.hpp>
#include "eyetracker.h"

class Gazepoint : public IEyeTracker
{
public:
    Gazepoint(std::string subjectPath_);

    ~Gazepoint();

    bool connect() override;
    void start() override;
    void stop() override;
    void update() override; // no-op, streaming happens in thread
    std::vector<EyeSample> getSamplesSinceLastUpdate() override;

private:
    void listen();
    bool sendCommand(const std::string &cmd);
    void parseRecord(const std::string &rec);
    void saveGazeDataToFile(const std::string &filename);

    static bool getAttr(const std::string &s, const std::string &key, std::string &out);

private:
    const char *HOST = "127.0.0.1";
    unsigned short PORT = 4242;
    struct RawRecord
    {
        double deviceTime, receiveTime;
        glm::vec2 screenNorm;
        int valid;
    };
    std::vector<RawRecord> all_gaze_records_;
    std::vector<EyeSample> raw_gaze_log;

    asio::io_context io_;
    asio::ip::tcp::socket socket_{io_};

    std::thread listen_thread_;
    std::atomic<bool> running_{false};
    std::mutex samplesMutex_;
    std::vector<EyeSample> samplesSinceLastUpdate_;
    bool connected_ = false;
    std::string subjectPath;

    double timeOffset_ = 0.0;
    bool timeSynchronized_ = false;
};