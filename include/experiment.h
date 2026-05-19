#pragma once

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
    virtual float getCurrentRadius() { return 0.0f; }
};

enum class ExperimentPhase
{
    FIRST_CLIP,
    PAUSE,
    SECOND_CLIP,
    RESPONSE
};