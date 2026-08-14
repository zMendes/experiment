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
                                                       0.02f,        // measurementStd
                                                       0.005f,       // initPosStd
                                                       0.02f);       // initVelStd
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
        unsigned int bestIndex = currentSampleIndex;
        std::cout << "Current time: " << currentTime << std::endl;
        for (int i = currentSampleIndex + 1; i < recordedGazeSamples.size(); i++)
        {
            const EyeSample &s = recordedGazeSamples[i];
            if (s.timestamp <= currentTime && s.timestamp > recordedGazeSamples[bestIndex].timestamp)
                bestIndex = i;
            if (s.timestamp > currentTime)
                break;
        }
        if (bestIndex == currentSampleIndex)
            return;
        std::cout << "Processing recorded gaze sample at timestamp: " << recordedGazeSamples[bestIndex].timestamp << std::endl;
        particleFilter_->step(recordedGazeSamples[bestIndex].screenNorm, recordedGazeSamples[bestIndex].timestamp);
        lastGaze_ = recordedGazeSamples[bestIndex].screenNorm;
        hasNewGaze = true;
        currentSampleIndex = bestIndex;
        return;
    }
    if (m_tracker)
        m_tracker->update();
    std::cout << "End tracker update" << std::endl;
    const std::vector<EyeSample> samples = m_tracker->getSamplesSinceLastUpdate();
    std::cout << "After getSamplesSinceLastUpdate, samples size: " << samples.size() << std::endl;
    for (const EyeSample &s : samples)
    {
        particleFilter_->step(s.screenNorm, s.timestamp);
        lastGaze_ = s.screenNorm;
        hasNewGaze = true;
    }
    std::cout << "After processing samples, hasNewGaze: " << hasNewGaze << std::endl;

    if (samples.empty())
        particleFilter_->predictOnly(glfwGetTime());
    std::cout << "End of GazePipe update" << std::endl;
}

glm::vec2 GazePipeline::getCurrentFilteredGaze() const
{
    return particleFilter_->getFilteredGaze();
}

glm::vec2 GazePipeline::getCurrentRawGaze() const
{
    return lastGaze_;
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

bool GazePipeline::shouldExperimentStop() const
{
    if (useRecordedGaze_)
    {
        return recordedGazeSamples.empty();
    }
    return false;
}