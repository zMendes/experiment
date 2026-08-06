#include "gaze_pipeline.h"
#include <GLFW/glfw3.h>
#include <iostream>

GazePipeline::GazePipeline(IEyeTracker *tracker)
    : m_tracker(tracker)
{
    particleFilter_ = std::make_unique<ParticleFilter>(1000, 1.0f / 60.0f, 0.02f, 0.05f, 0.02f);
}

void GazePipeline::start()
{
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

void GazePipeline::update(float dt)
{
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