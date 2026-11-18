#pragma once

class SceneContext;

class IScene
{
public:
    virtual ~IScene() = default;

    virtual void OnInit(SceneContext &ctx) = 0;
    virtual void OnUpdate(float deltaTime) = 0;
    virtual void OnRender() = 0;
    virtual void OnShutdown() = 0;
    virtual void OnRenderDebugMonitor() = 0;
    virtual void OnFramePresented(double) {}
    virtual bool IsOfflineReplay() const { return false; }
};