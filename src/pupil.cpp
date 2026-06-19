#include "pupil.h"
#include "utils.h"
#include <msgpack.hpp>
#include <iostream>
#include <vector>
#include <map>
#include <thread>
#include <chrono>
#include <glm/glm.hpp>
#include <mutex>
#include <GLFW/glfw3.h>

Pupil::Pupil(std::deque<glm::vec2> &shared_history, std::vector<EyeSample> &shared_gaze_log, std::mutex &shared_mutex, const std::string &host, int request_port) : ctx_(1), sub_port_(""), gaze_mutex_(shared_mutex), request_address_("tcp://" + host + ":" + std::to_string(request_port)), subscriber_address_(""), should_run_(false), gaze_history(shared_history), raw_gaze_log(shared_gaze_log)
{
}

Pupil::~Pupil()
{
    stop();
}

bool Pupil::connect()
{
    std::cout << "Connecting pupil..." << std::endl;
    try
    {
        zmq::socket_t req_socket(ctx_, zmq::socket_type::req);
        req_socket.set(zmq::sockopt::rcvtimeo, 5000);
        req_socket.connect(request_address_);
        std::cout << "Connected..." << std::endl;

        // Sync clocks
        double timestamp = glfwGetTime();
        std::string cmd = "T " + std::to_string(timestamp);
        zmq::message_t sync_msg(cmd.c_str(), cmd.size());
        req_socket.send(sync_msg, zmq::send_flags::none);
        zmq::message_t sync_reply;
        req_socket.recv(sync_reply, zmq::recv_flags::none);
        std::cout << "Clock sync complete." << std::endl;

        // Send request for subscription port
        zmq::message_t request("SUB_PORT", 8);
        req_socket.send(request, zmq::send_flags::none);
        std::cout << "Sending subscription port request..." << std::endl;

        zmq::message_t reply;
        req_socket.recv(reply, zmq::recv_flags::none);
        std::cout << "Reply received..." << std::endl;

        if (reply.size() == 0)
        {
            return false;
        }

        sub_port_ = std::string(static_cast<char *>(reply.data()), reply.size());
        subscriber_address_ = "tcp://localhost:" + sub_port_;

        std::cout << "Connected to Pupil. SUB_PORT: " << sub_port_ << std::endl;
        return true;
    }
    catch (const zmq::error_t &e)
    {
        std::cerr << "Failed to connect to Pupil: " << e.what() << std::endl;
        return false;
    }
}

void Pupil::start()
{
    should_run_ = true;
    listen_thread_ = std::thread(&Pupil::listen, this);
}

void Pupil::stop()
{
    should_run_ = false;
    if (listen_thread_.joinable())
    {
        listen_thread_.join();
    }
}

void Pupil::listen()
{
    try
    {
        zmq::socket_t sub_socket(ctx_, zmq::socket_type::sub);
        sub_socket.connect(subscriber_address_);
        sub_socket.set(zmq::sockopt::subscribe, "gaze.");

        size_t samplesThisSecond = 0;
        auto lastPrint = std::chrono::steady_clock::now();
        while (should_run_)
        {
            zmq::message_t topic_msg;
            zmq::message_t payload_msg;

            sub_socket.recv(topic_msg, zmq::recv_flags::none);
            sub_socket.recv(payload_msg, zmq::recv_flags::none);

            msgpack::object_handle oh = msgpack::unpack(static_cast<const char *>(payload_msg.data()), payload_msg.size());
            msgpack::object obj = oh.get();

            std::map<std::string, msgpack::object> msg;
            obj.convert(msg);

            if (msg.find("norm_pos") != msg.end())
            {
                std::vector<double> norm_pos;
                msg["norm_pos"].convert(norm_pos);
                if (norm_pos.size() == 2)
                {
                    double pupil_ts;
                    float confidence;
                    msg["timestamp"].convert(pupil_ts);
                    msg["confidence"].convert(confidence);

                    glm::vec2 normPos = glm::vec2(static_cast<float>(norm_pos[0]), static_cast<float>(norm_pos[1]));
                    glm::vec2 deg = normToAngle(normPos);

                    std::lock_guard<std::mutex> lock(gaze_mutex_);

                    raw_gaze_log.push_back({pupil_ts, confidence, normPos, deg, TrackerType::Pupil});
                    gaze_history.push_back(deg);
                    if (gaze_history.size() > 10)
                        gaze_history.pop_front();
                }
                samplesThisSecond++;
            }
            auto now = std::chrono::steady_clock::now();

            if (std::chrono::duration_cast<std::chrono::seconds>(now - lastPrint).count() >= 1)
            {
                std::cout << "Gaze frequency: "
                          << samplesThisSecond
                          << " Hz" << std::endl;

                samplesThisSecond = 0;
                lastPrint = now;
            }
        }
    }
    catch (const zmq::error_t &e)
    {
        std::cerr << "Error in listen thread: " << e.what() << std::endl;
    }
}