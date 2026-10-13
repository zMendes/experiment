#pragma once

#include <glm/glm.hpp>
#include <cstddef>
#include <random>
#include <vector>
#include <array>

class ParticleFilter
{
public:
    ParticleFilter(unsigned int numParticles,
                   float dt,
                   float measurementStd,
                   float initPosStd,
                   float initVelStd);

    void step(const glm::vec2 &measurement, double timestamp);
    void predictOnly(double timestamp);
    void checkMeasurementTimeout(double timestamp);

    glm::vec2 getFilteredGaze() const;
    glm::vec2 getPredictedGaze(float latencySeconds) const;
    double getLastMeasurementTime() const;

    bool isInitialized() const { return initialized_; }

private:
    struct Particle
    {
        glm::vec2 position{0.0f, 0.0f};
        glm::vec2 velocity{0.0f, 0.0f};
        int mode; // 0 fixation 1 saccademe
        float weight{0.0f};
    };
    struct NoiseParams
    {
        float posStd;
        float velStd;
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
    float measurementStd_;
    float initPosStd_;
    float initVelStd_;
    double lastTime_ = 0.0;

    bool initialized_;
    std::vector<Particle> particles_;

    double noMeasurementTime_ = 0.0;
    double resetAfterNoMeasurement_ = 0.5; // seconds

    std::mt19937 rng_;

    std::array<std::array<float, 2>, 2> pChange = {{
        {0.99f, 0.01f}, // fixation -> fixation / saccade
        {0.20f, 0.80f}  // saccade   -> fixation / saccade
    }};

    NoiseParams modeNoise_[2] = {
        {0.005f, 0.0003f}, // fixation
        {0.29f, 0.29f}     // saccade
    };
};