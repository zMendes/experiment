#pragma once

#include <glm/glm.hpp>
#include <cstddef>
#include <random>
#include <vector>

class ParticleFilter
{
public:
    ParticleFilter(std::size_t numParticles,
                   float dt,
                   float processPosStd,
                   float processVelStd,
                   float measurementStd,
                   float initPosStd,
                   float initVelStd);

    void step(const glm::vec2& measurement, float dt);
    void predictOnly(float dt);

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

    void reset(const glm::vec2& firstMeasurement);
    void predict(float dt);
    void update(const glm::vec2& measurement);
    void resampleIfNeeded();
    float effectiveSampleSize() const;

    glm::vec2 weightedPositionMean() const;
    glm::vec2 weightedVelocityMean() const;

    float gaussianNoise(float stddev);

private:
    std::size_t N_;
    float defaultDt_;
    float processPosStd_;
    float processVelStd_;
    float measurementStd_;
    float initPosStd_;
    float initVelStd_;

    bool initialized_;
    std::vector<Particle> particles_;

    std::mt19937 rng_;
};