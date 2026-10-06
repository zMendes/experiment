#pragma once

#include <glm/glm.hpp>


enum class ExperimentType {
    Pilot,
    Saccade,
    Freestyle,
    TrackingError
};

enum class ExperimentPhase
{
    FOVEAFLEX,
    FIXED,
    NOT_FOVEATED,
    PAUSE,
    RESPONSE,
    START
};

class IExperiment
{
public:
    virtual ~IExperiment() = default;

    virtual void Update(float dt) = 0;

    virtual int GetCurrentTrial() const { return -1; }
    virtual int GetTotalTrials() const { return -1; }
    virtual void NextTrial(int chosenConfig) {}
    virtual void SaveResultsCsv() const {}

    virtual bool IsResponse() const { return false; }
    virtual bool IsCompleted() const { return false; }
    virtual bool IsStart() const { return false; }

    virtual bool ShouldDrawScene() const { return false; }
    virtual bool ShouldDrawTarget() const { return false; }

    virtual glm::vec2 getCurrentRadius() const { return {0.0f, 0.0f}; }
    virtual glm::vec2 getTrueGazePosition() const { return {0.0f, 0.0f}; }
    virtual ExperimentPhase getPhase() const { return ExperimentPhase::START; }
};

inline const char *toString(ExperimentPhase phase)
{
    switch (phase)
    {
    case ExperimentPhase::START:
        return "Start";
    case ExperimentPhase::FIXED:
        return "Fixed";
    case ExperimentPhase::FOVEAFLEX:
        return "FoveaFlex";
    case ExperimentPhase::PAUSE:
        return "Pause";
    case ExperimentPhase::RESPONSE:
        return "Response";
    case ExperimentPhase::NOT_FOVEATED:
        return "Not Foveated";
    default:
        return "Unknown";
    }
}