#include "gaze_pipeline.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include "constants.h"

GazePipeline::GazePipeline(IEyeTracker *tracker, bool useRecordedGaze)
    : m_tracker(tracker), useRecordedGaze_(useRecordedGaze)
{
    particleFilter_ = std::make_unique<ParticleFilter>(2000,
                                                       1.0f / 60.0f, // step
                                                       0.02f,        // measurementStd
                                                       0.005f,       // initPosStd
                                                       0.02f);       // initVelStd
}

bool GazePipeline::start()
{
    if (useRecordedGaze_)
    {
        readRecordedGazeSamples();
        return true;
    }
    if (m_tracker && m_tracker->connect())
        m_tracker->start();
    else
    {
        std::cerr << "Failed to connect to eye tracker." << std::endl;
        useMouseFallback = true;
        return false;
    }
    return true;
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
    if (useRecordedGaze_)
    {
        double currentTime = glfwGetTime();
        unsigned int bestIndex = currentSampleIndex;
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
        particleFilter_->step(recordedGazeSamples[bestIndex].screenNorm, recordedGazeSamples[bestIndex].timestamp);
        lastGaze_ = recordedGazeSamples[bestIndex].screenNorm;
        lastSampleTimestamp_ = recordedGazeSamples[bestIndex].timestamp;
        ++sampleSequence_;
        hasNewGaze = true;
        currentSampleIndex = bestIndex;
        return;
    }
    if (m_tracker)
        m_tracker->update();
    if (useMouseFallback)
    {
        double xpos, ypos;
        glfwGetCursorPos(glfwGetCurrentContext(), &xpos, &ypos);
        glm::vec2 mouseNorm = glm::vec2(xpos / (float)SCR_WIDTH, 1.0f - ypos / (float)SCR_HEIGHT);
        particleFilter_->step(mouseNorm, glfwGetTime());
        lastGaze_ = mouseNorm;
        lastSampleTimestamp_ = glfwGetTime();
        ++sampleSequence_;
        hasNewGaze = true;
    }
    const std::vector<EyeSample> samples = m_tracker ? m_tracker->getSamplesSinceLastUpdate() : std::vector<EyeSample>{};
    for (const EyeSample &s : samples)
    {
        particleFilter_->step(s.screenNorm, s.timestamp);
        lastGaze_ = s.screenNorm;
        lastSampleTimestamp_ = s.timestamp;
        ++sampleSequence_;
        hasNewGaze = true;
    }

    if (samples.empty())
        particleFilter_->checkMeasurementTimeout(glfwGetTime());
}

glm::vec2 GazePipeline::getCurrentFilteredGaze() const
{
    return particleFilter_->getFilteredGaze();
}

glm::vec2 GazePipeline::getCurrentRawGaze() const
{
    return lastGaze_;
}

glm::vec2 GazePipeline::getPredictedGaze(float displayHorizon) const
{
    double sampleAge = glfwGetTime() - particleFilter_->getLastMeasurementTime();
    return particleFilter_->getPredictedGaze(static_cast<float>(sampleAge) + displayHorizon);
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