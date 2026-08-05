#pragma once

#include "particle_filter.h"
#include "eye_tracker.h"   // your base tracker interface
#include <glm/glm.hpp>
#include <memory>

class GazePipeline
{
public:
    GazePipeline(std::unique_ptr<IEyeTracker> tracker,
                 std::unique_ptr<ParticleFilter> particleFilter);

    void start();
    void stop();
    void update(double dt);

    glm::vec2 getLastGaze() const;
    glm::vec2 getPredictedGaze(double latencySeconds) const;

private:
    std::unique_ptr<IEyeTracker> tracker_;
    std::unique_ptr<ParticleFilter> particleFilter_;

    glm::vec2 lastGaze_{0.0f, 0.0f};
    bool hasLastGaze_{false};
};