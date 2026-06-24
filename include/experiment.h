#pragma once

#include <glm/glm.hpp>

class IExperiment
{
public:
    virtual ~IExperiment() = default;
    virtual void Update(float dt) = 0;
    virtual int GetCurrentTrial() { return -1; }
    virtual int GetTotalTrials() { return -1; }
    virtual void NextTrial(int chosenConfig) {}
    virtual void SaveResultsCsv() const {}
    virtual bool ShouldDrawScene() { return false; }
    virtual bool ShouldDrawTarget() { return false; }
    virtual bool IsResponse() { return false; }
    virtual bool IsCompleted() { return false; }
    virtual bool IsStart() { return false; }
    virtual glm::vec2 getCurrentRadius() { return {0.0f, 0.0f}; }
    virtual glm::vec2 getTrueGazePosition() { return {0.0f, 0.0f}; }
};

enum class ExperimentPhase
{
    START,
    FIXED,
    FOVEAFLEX,
    PAUSE,
    RESPONSE
};

inline const char* toString(ExperimentPhase phase)
{
    switch (phase)
    {
        case ExperimentPhase::START:    return "Start";
        case ExperimentPhase::FIXED:     return "Fixed";
        case ExperimentPhase::FOVEAFLEX: return "FoveaFlex";
        case ExperimentPhase::PAUSE:     return "Pause";
        case ExperimentPhase::RESPONSE:  return "Response";
        default:                         return "Unknown";
    }
}