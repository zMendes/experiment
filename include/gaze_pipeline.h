#pragma once

#include "particle_filter.h"
#include "eyetracker.h"
#include <glm/glm.hpp>
#include <memory>

class GazePipeline
{
public:
    GazePipeline(IEyeTracker *tracker);

    void start();
    void stop();
    void update(float dt);

    glm::vec2 getLastGaze() const;
    glm::vec2 getPredictedGaze(float latencySeconds) const;
    bool hasNewSampleSinceLastUpdate();

private:
    IEyeTracker *m_tracker;
    std::unique_ptr<ParticleFilter> particleFilter_;

    glm::vec2 lastGaze_{0.0f, 0.0f};
    bool hasNewGaze = false;
};