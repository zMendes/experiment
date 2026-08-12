#include "gazepoint.h"
#include "constants.h"
#include "utils.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <iostream>
#include <fstream>

Gazepoint::Gazepoint(std::string subjectPath_)
    : subjectPath(subjectPath_)
{
    raw_gaze_log = std::vector<EyeSample>();
    samplesSinceLastUpdate_ = std::vector<EyeSample>();
}

Gazepoint::~Gazepoint()
{
    stop();
}

bool Gazepoint::connect()
{
    if (connected_)
        return true;

    asio::error_code ec;
    asio::ip::tcp::resolver resolver(io_);
    auto endpoints = resolver.resolve(HOST, std::to_string(PORT), ec);
    if (ec)
    {
        std::cerr << "Gazepoint resolve failed: " << ec.message() << "\n";
        return false;
    }

    asio::connect(socket_, endpoints, ec);
    if (ec)
    {
        std::cerr << "Gazepoint connect failed: " << ec.message() << "\n";
        return false;
    }

    if (!sendCommand("<SET ID=\"ENABLE_SEND_DATA\" STATE=\"1\" />\r\n"))
        return false;
    if (!sendCommand("<SET ID=\"ENABLE_SEND_POG_BEST\" STATE=\"1\" />\r\n"))
        return false;
    if (!sendCommand("<SET ID=\"ENABLE_SEND_TIME\" STATE=\"1\" />\r\n"))
        return false;

    sendCommand("<SET ID=\"SCREEN_SIZE\" X=\"0\" Y=\"0\" WIDTH=\"" +
                std::to_string(SCR_WIDTH) +
                "\" HEIGHT=\"" +
                std::to_string(SCR_HEIGHT) +
                "\" />\r\n");

    connected_ = true;
    return true;
}

void Gazepoint::start()
{
    if (!connected_ || running_)
        return;

    running_ = true;
    std::cout << " Starting Gazepoint listener thread..." << std::endl;
    listen_thread_ = std::thread(&Gazepoint::listen, this);
}

void Gazepoint::stop()
{
    std::cout << "Stopping Gazepoint ..." << std::endl;
    saveGazeDataToFile("raw_gaze.csv");

    running_ = false;

    if (socket_.is_open())
    {
        asio::error_code ec;
        socket_.shutdown(asio::ip::tcp::socket::shutdown_both, ec);
        socket_.close(ec);
    }

    if (listen_thread_.joinable())
        listen_thread_.join();

    connected_ = false;
}

void Gazepoint::update()
{
    // Intentionally empty: listen() runs in its own thread.
}

bool Gazepoint::sendCommand(const std::string &cmd)
{
    if (!socket_.is_open())
        return false;

    asio::error_code ec;
    asio::write(socket_, asio::buffer(cmd), ec);
    return !ec;
}

bool Gazepoint::getAttr(const std::string &s, const std::string &key, std::string &out)
{
    const std::string needle = key + "=\"";
    const std::size_t begin = s.find(needle);
    if (begin == std::string::npos)
        return false;

    const std::size_t start = begin + needle.size();
    const std::size_t end = s.find('"', start);
    if (end == std::string::npos)
        return false;

    out = s.substr(start, end - start);
    return true;
}

void Gazepoint::listen()
{
    asio::streambuf buf;

    while (running_ && socket_.is_open())
    {
        asio::error_code ec;
        asio::read_until(socket_, buf, "\r\n", ec);

        if (ec)
        {
            if (ec == asio::error::eof || ec == asio::error::operation_aborted)
                break;

            std::cerr << "Gazepoint read error: " << ec.message() << "\n";
            break;
        }

        std::istream is(&buf);
        std::string line;
        std::getline(is, line);

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        parseRecord(line);
    }
}

void Gazepoint::parseRecord(const std::string &rec)
{
    if (rec.find("<REC") == std::string::npos)
        return;

    std::string xStr, yStr, vStr, tStr;
    if (!getAttr(rec, "BPOGX", xStr) || !getAttr(rec, "BPOGY", yStr))
        return;

    getAttr(rec, "BPOGV", vStr);
    getAttr(rec, "TIME", tStr);

    int valid = 1;
    if (!vStr.empty())
        valid = std::atoi(vStr.c_str());

    if (valid == 0)
        return;

    float x = std::stof(xStr);
    float y = std::stof(yStr);

    const double gazepointTime = std::stod(tStr);
    const double receiveTime = glfwGetTime();
    if (!timeSynchronized_)
    {
        timeOffset_ = receiveTime - gazepointTime;
        timeSynchronized_ = true;
    }
    const double synchronizedTime = gazepointTime + timeOffset_;

    glm::vec2 normPos{x, 1.0f - y};
    glm::vec2 degPos = normToAngle(normPos);

    samplesSinceLastUpdate_.push_back({synchronizedTime, normPos, degPos, 1.0f, TrackerType::Gazepoint});

    raw_gaze_log.push_back({synchronizedTime, normPos, degPos, 1.0f, TrackerType::Gazepoint});
}

std::vector<EyeSample> Gazepoint::getSamplesSinceLastUpdate()
{
    std::cout << "On getSamplesSinceLastUpdate" << std::endl;
    std::vector<EyeSample> samples = samplesSinceLastUpdate_;
    std::cout << "Copying " << samples.size() << " samples since last update." << std::endl;
    samplesSinceLastUpdate_.clear();
    std::cout << "Returning " << samples.size() << " samples since last update." << std::endl;
    return samples;
}

void Gazepoint::saveGazeDataToFile(const std::string &filename)
{
    std::ofstream raw_gaze(subjectPath + "/" + filename);
    raw_gaze << "timestamp, norm_x, norm_y, deg_x, deg_y\n";
    for (const auto &sample : raw_gaze_log)
    {
        raw_gaze << sample.timestamp << "," << sample.screenNorm.x << "," << sample.screenNorm.y << ", " << sample.dva.x << "," << sample.dva.y << "\n";
    }
}