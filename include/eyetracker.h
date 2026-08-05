#pragma once

enum class TrackerType
{
    Pupil,
    Beam,
    Tobii,
    Gazepoint,
    None
};
struct EyeSample
{
    double timestamp;
    glm::vec2 screenNorm;
    glm::vec2 dva;
    float confidence;
    TrackerType tracker;
};
class IEyeTracker
{
public:
    virtual bool connect() = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void update() = 0;
    virtual std::vector<EyeSample> getSamplesSinceLastUpdate() = 0;
};
