#pragma once

#include <glm/glm.hpp>
#include <cstddef>
#include <random>
#include <vector>

class ParticleFilter
{
public:
    ParticleFilter(unsigned int numParticles,
                   float dt,
                   float processPosStd,
                   float processVelStd,
                   float measurementStd,
                   float initPosStd,
                   float initVelStd);

    void step(const glm::vec2 &measurement, double timestamp);
    void predictOnly(double timestamp);

    glm::vec2 getFilteredGaze() const;
    glm::vec2 getPredictedGaze(float latencySeconds) const;

    bool isInitialized() const { return initialized_; }

private:
    struct Particle
    {
        glm::vec2 position{0.0f, 0.0f};
        glm::vec2 velocity{0.0f, 0.0f};
        float weight{0.0f};
    };

    void reset(const glm::vec2 &firstMeasurement, double timestamp);
    void predict(float dt);
    void applyMeasurement(const glm::vec2 &measurement); // renamed
    void resampleIfNeeded();
    float effectiveSampleSize() const;

    glm::vec2 weightedPositionMean() const;
    glm::vec2 weightedVelocityMean() const;

    float gaussianNoise(float stddev);

private:
    unsigned int N_;
    float defaultDt_;
    float processPosStd_;
    float processVelStd_;
    float measurementStd_;
    float initPosStd_;
    float initVelStd_;
    double lastTime_ = 0.0;

    bool initialized_;
    std::vector<Particle> particles_;

    std::mt19937 rng_;
};