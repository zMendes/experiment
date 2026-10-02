#pragma once

#include "particle_filter.h"
#include "eyetracker.h"
#include <glm/glm.hpp>
#include <memory>

class GazePipeline
{
public:
    GazePipeline(IEyeTracker *tracker, bool useRecordedGaze = false);

    bool start();
    void stop();
    void update(float dt);

    glm::vec2 getCurrentRawGaze() const;
    glm::vec2 getCurrentFilteredGaze() const;
    glm::vec2 getPredictedGaze(float latencySeconds) const;
    bool hasNewSampleSinceLastUpdate();
    bool shouldExperimentStop() const;

private:
    void readRecordedGazeSamples();
    IEyeTracker *m_tracker;
    std::unique_ptr<ParticleFilter> particleFilter_;
    bool hasNewGaze = false;
    glm::vec2 lastGaze_{0.0f, 0.0f};

    bool useRecordedGaze_, useMouseFallback = false;
    std::vector<EyeSample> recordedGazeSamples;
    unsigned int currentSampleIndex = 0;
    std::string recordedGazeFilePath = "results/raw_gaze.csv";
};