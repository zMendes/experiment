#include "particle_filter.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <iostream>

ParticleFilter::ParticleFilter(unsigned int numParticles,
                               float dt,
                               float measurementStd,
                               float initPosStd,
                               float initVelStd)
    : N_(numParticles),
      defaultDt_(dt),
      measurementStd_(measurementStd),
      initPosStd_(initPosStd),
      initVelStd_(initVelStd),
      initialized_(false),
      particles_(numParticles),
      rng_(std::random_device{}())
{

}

float ParticleFilter::gaussianNoise(float stddev)
{
    if (stddev <= 0.0f)
        return 0.0f;

    std::normal_distribution<float> dist(0.0f, stddev);
    return dist(rng_);
}

void ParticleFilter::reset(const glm::vec2 &firstMeasurement, double timestamp)
{
    std::normal_distribution<float> posNoise(0.0f, initPosStd_);
    std::normal_distribution<float> velNoise(0.0f, initVelStd_);

    const float uniformW = 1.0f / static_cast<float>(N_);

    for (auto &p : particles_)
    {
        p.position.x = firstMeasurement.x + posNoise(rng_);
        p.position.y = firstMeasurement.y + posNoise(rng_);
        p.velocity.x = velNoise(rng_);
        p.velocity.y = velNoise(rng_);
        p.mode = 0; // start in fixation mode
        p.weight = uniformW;
    }

    initialized_ = true;
    lastTime_ = timestamp;
    noMeasurementTime_ = 0.0;
}

void ParticleFilter::predict(float dt)
{
    if (!initialized_)
        return;

    const float stepDt = (dt > 0.0f) ? dt : defaultDt_;

    std::uniform_real_distribution<float> uni(0.0f, 1.0f);

    for (auto &p : particles_)
    {
        int currentMode = p.mode;
        float r = uni(rng_);
        if (r < pChange[currentMode][1])
            p.mode = 1; 
        else
            p.mode = 0; // fixation
        if (p.mode == 0 && currentMode == 1) // if transitioning from saccade to fixation
            p.velocity *= 0.2f; // reduce velocity in fixation mode
        else if (p.mode == 1 && currentMode == 0) // if transitioning from fixation to saccade
            p.velocity *= 5.0f; // increase velocity in saccade mode 
        p.position += p.velocity * stepDt;

        float posStd = modeNoise_[p.mode].posStd;
        float velStd = modeNoise_[p.mode].velStd;

        p.position.x += gaussianNoise(posStd);
        p.position.y += gaussianNoise(posStd);

        p.velocity.x += gaussianNoise(velStd);
        p.velocity.y += gaussianNoise(velStd);
    }
}

void ParticleFilter::applyMeasurement(const glm::vec2 &measurement)
{
    const float sigma2 = measurementStd_ * measurementStd_;
    if (sigma2 <= 0.0f)
        return;

    float sumW = 0.0f;

    for (auto &p : particles_)
    {
        const glm::vec2 d = p.position - measurement;
        const float dist2 = glm::dot(d, d);

        p.weight *= std::exp(-0.5f * dist2 / sigma2);
        p.weight += 1e-12f;
        sumW += p.weight;
    }

    if (sumW <= 0.0f)
    {
        const float uniformW = 1.0f / static_cast<float>(N_);
        for (auto &p : particles_)
        {
            p.weight = uniformW;
        }
        return;
    }

    for (auto &p : particles_)
    {
        p.weight /= sumW;
    }

    resampleIfNeeded();
}

void ParticleFilter::step(const glm::vec2 &measurement, double timestamp)
{
    if (!initialized_)
    {
        reset(measurement, timestamp);
        return;
    }

    float dt = static_cast<float>(timestamp - lastTime_);
    lastTime_ = timestamp;

    noMeasurementTime_ = 0.0;

    predict(dt);
    applyMeasurement(measurement);
}

void ParticleFilter::predictOnly(double timestamp)
{
    if (!initialized_)
        return;

    float dt = static_cast<float>(timestamp - lastTime_);
    lastTime_ = timestamp;

    noMeasurementTime_ += dt;

    if (noMeasurementTime_ >= resetAfterNoMeasurement_)
    {
        std::cout << "Resetting particle filter due to no measurement for " << resetAfterNoMeasurement_ << " seconds." << std::endl;
        initialized_ = false;
        return;
    }

    predict(dt);
}

void ParticleFilter::checkMeasurementTimeout(double timestamp)
{
    if (!initialized_)
        return;

    noMeasurementTime_ = timestamp - lastTime_;

    if (noMeasurementTime_ >= resetAfterNoMeasurement_)
    {
        std::cout << "Resetting particle filter due to no measurement for "
                  << resetAfterNoMeasurement_ << " seconds." << std::endl;

        initialized_ = false;
    }
}

glm::vec2 ParticleFilter::weightedPositionMean() const
{
    glm::vec2 mean(0.0f, 0.0f);
    for (const auto &p : particles_)
    {
        mean += p.weight * p.position;
    }
    return mean;
}

glm::vec2 ParticleFilter::weightedVelocityMean() const
{
    glm::vec2 mean(0.0f, 0.0f);
    for (const auto &p : particles_)
    {
        mean += p.weight * p.velocity;
    }
    return mean;
}

glm::vec2 ParticleFilter::getFilteredGaze() const
{
    if (!initialized_ || particles_.empty())
        return {0.0f, 0.0f};

    return weightedPositionMean();
}

glm::vec2 ParticleFilter::getPredictedGaze(float latencySeconds) const
{
    if (!initialized_ || particles_.empty())
        return {0.0f, 0.0f};

    const glm::vec2 pos = weightedPositionMean();
    const glm::vec2 vel = weightedVelocityMean();
    return pos + vel * latencySeconds;
}

float ParticleFilter::effectiveSampleSize() const
{
    float sumSq = 0.0f;
    for (const auto &p : particles_)
    {
        sumSq += p.weight * p.weight;
    }

    if (sumSq <= 0.0f)
        return 0.0f;

    return 1.0f / sumSq;
}

void ParticleFilter::resampleIfNeeded()
{
    const float nEff = effectiveSampleSize();
    if (nEff >= static_cast<float>(N_) * 0.5f)
        return;

    std::vector<Particle> newParticles(N_);

    std::vector<float> cdf(N_);
    cdf[0] = particles_[0].weight;
    for (std::size_t i = 1; i < N_; ++i)
    {
        cdf[i] = cdf[i - 1] + particles_[i].weight;
    }
    cdf.back() = 1.0f;

    std::uniform_real_distribution<float> uni(0.0f, 1.0f / static_cast<float>(N_));
    const float start = uni(rng_);

    std::size_t i = 0;
    for (std::size_t m = 0; m < N_; ++m)
    {
        const float u = start + static_cast<float>(m) / static_cast<float>(N_);
        while (i + 1 < N_ && u > cdf[i])
        {
            ++i;
        }
        newParticles[m] = particles_[i];
        newParticles[m].weight = 1.0f / static_cast<float>(N_);
    }

    particles_.swap(newParticles);
}

double ParticleFilter::getLastMeasurementTime() const
{
    return lastTime_;
}