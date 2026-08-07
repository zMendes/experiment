#include "gaze_pipeline.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>

GazePipeline::GazePipeline(IEyeTracker *tracker, bool useRecordedGaze)
    : m_tracker(tracker), useRecordedGaze_(useRecordedGaze)
{
    particleFilter_ = std::make_unique<ParticleFilter>(2000,
                                                       1.0f / 60.0f, // step
                                                       0.02f, //measurementStd
                                                       0.005f, //initPosStd
                                                       0.02f); //initVelStd
}

void GazePipeline::start()
{
    if (useRecordedGaze_)
    {
        readRecordedGazeSamples();
        return;
    }
    if (m_tracker && m_tracker->connect())
        m_tracker->start();
    else
        std::cerr << "Failed to connect to eye tracker." << std::endl;
}

void GazePipeline::stop()
{
    if (m_tracker)
    {
        m_tracker->stop();
    }
}

void GazePipeline::readRecordedGazeSamples()
{
    std::ifstream file(recordedGazeFilePath);
    if (!file.is_open())
    {
        std::cerr << "Failed to open recorded gaze samples file: " << recordedGazeFilePath << std::endl;
        return;
    }

    std::string line;
    // Skip the header
    std::getline(file, line);

    while (std::getline(file, line))
    {
        std::istringstream ss(line);
        std::string token;
        EyeSample sample;

        std::getline(ss, token, ',');
        sample.timestamp = std::stod(token);

        std::getline(ss, token, ',');
        sample.screenNorm.x = std::stof(token);

        std::getline(ss, token, ',');
        sample.screenNorm.y = std::stof(token);

        std::getline(ss, token, ',');
        sample.dva.x = std::stof(token);

        std::getline(ss, token, ',');
        sample.dva.y = std::stof(token);

        recordedGazeSamples.push_back(sample);
    }

    file.close();
}

void GazePipeline::update(float dt)
{
    std::cout << "GazePipe update" << std::endl;

    if (useRecordedGaze_)
    {
        double currentTime = glfwGetTime();
        for (const EyeSample &s : recordedGazeSamples)
        {
            if (s.timestamp <= currentTime)
            {
                particleFilter_->step(s.screenNorm, s.timestamp);
                lastGaze_ = s.screenNorm;
                hasNewGaze = true;
                recordedGazeSamples.erase(recordedGazeSamples.begin());
                break;
            }
        }
        return;
    }
    if (m_tracker)
        m_tracker->update();

    const std::vector<EyeSample> samples = m_tracker->getSamplesSinceLastUpdate();

    for (const EyeSample &s : samples)
    {
        particleFilter_->step(s.screenNorm, s.timestamp);
        lastGaze_ = s.screenNorm;
        hasNewGaze = true;
    }

    if (samples.empty())
        particleFilter_->predictOnly(glfwGetTime());
}

glm::vec2 GazePipeline::getLastGaze() const
{
    return particleFilter_->getFilteredGaze();
}

glm::vec2 GazePipeline::getPredictedGaze(float latencySeconds) const
{
    return particleFilter_->getPredictedGaze(latencySeconds);
}

bool GazePipeline::hasNewSampleSinceLastUpdate()
{
    bool a = hasNewGaze;
    hasNewGaze = false;
    return a;
}