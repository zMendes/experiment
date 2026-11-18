#pragma once
#include "scene.h"
#include "scene_context.h"
#include "shader.h"
#include "camera.h"
#include "model.h"
#include "gaze_predictor.h"
#include "target.h"
#include "constants.h"
#include "text.h"
#include "experiment.h"
#include <cmath>
#include "eyetracker.h"
#include "saccade_experiment.h"
#include "debug_state.h"
#include "debug_monitor.h"
#include "replay_io.h"
#include "replay_experiment.h"

class FovdotsScene : public IScene
{
public:
    FovdotsScene(int argc, char **argv, std::string texture_path, bool isMultipleTextures = false);

    void OnInit(SceneContext &ctx) override;
    void OnUpdate(float dt) override;
    void OnRender() override;
    void OnRenderSaccadeExperiment();
    void OnRenderTrackingErrorExperiment();
    void OnShutdown() override;
    void OnFramePresented(double timestamp) override;
    bool IsOfflineReplay() const override { return m_replay; }
    void OnRenderDebugMonitor()
    {
        if (m_replay)
            return;
        DebugState debugState = GetDebugState();
        if (m_debugMonitor)
            m_debugMonitor->Render(debugState);
    }

    void mouse_callback(GLFWwindow *window, double xpos, double ypos);
    void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
    void framebuffer_size_callback(GLFWwindow *window, int width, int height);

private:
    void InitFramebuffers();
    std::unique_ptr<IEyeTracker> createTracker();
    bool createSubjectFolder(int &subjectNumber);
    DebugState GetDebugState() const;
    void CaptureRenderState();
    void LoadLegacyReplay();
    void ApplyReplayState();
    void ExportReplayFrame();
    void SaveFramebuffer(const std::string &path);
    void WriteAssetManifest();

private:
    SceneContext m_ctx;
    bool m_replay = false;
    bool m_replayLegacy = false;
    bool m_legacyHideTarget = false;
    size_t m_legacyTextureOffset = 0;
    bool m_replayReady = false;
    int m_replayTrial = -1;
    size_t m_replayCursor = 0;
    unsigned long long m_frameId = 0;
    double m_updateTime = 0;
    std::string m_replaySession, m_replayOutput;
    std::vector<replay::Row> m_replayRows;
    replay::Row m_pendingRecord;
    std::ofstream m_renderLog, m_exportIndex, m_trialEvents;
    bool m_logHeaderWritten = false, m_exportHeaderWritten = false;
    std::vector<std::string> m_textureFiles;
    int m_loggedTrial = -1, m_loggedClip = 0;
    ExperimentPhase m_loggedPhase = ExperimentPhase::START;

    int m_argc;
    char **m_argv;
    std::string m_texture_path;
    bool m_isMultipleTextures;
    Camera m_camera;
    Shader *m_shader = nullptr;
    Shader *m_screenShader = nullptr;
    Shader *m_cross_shader = nullptr;
    Shader *m_compositeShader = nullptr;
    Shader *m_gaze = nullptr;

    GazePredictor *m_predictor = nullptr;
    Target *m_target = nullptr;
    Text *text = nullptr;

    GLuint m_fbo = 0;
    GLuint m_fovdots_texture = 0;
    GLuint m_texture = 0;
    GLuint m_quadVAO = 0;
    GLuint m_contentVAO = 0;
    std::vector<GLuint> m_textures;
    int m_currentTextureIndex = 0;
    GLuint m_currentTexture = 0;

    int m_screenWidth = SCR_WIDTH;
    int m_screenHeight = SCR_HEIGHT;
    int m_contentWidth;
    int m_contentHeight;
    float cropMinX, cropMaxX, cropMinY, cropMaxY;
    float m_deltaTime = 0.0f;
    float m_posX = 0.5f;
    float m_posY = 0.5f;

    bool m_showShading = false;
    float lastX = 0.0f;
    float lastY = 0.0f;

    // tracker
    std::unique_ptr<IEyeTracker> tracker;
    std::unique_ptr<GazePipeline> gazePipeline;
    std::vector<EyeSample> raw_gaze_log;
    std::vector<FrameLog> frame_logs;

    // experiment
    int experimentCount = 0;
    ExperimentType m_experimentType;
    IExperiment *m_experiment = nullptr;
    ExperimentType main_experimentType;
    std::string subjectPath;

    // Foveation parameters
    unsigned int m_fboHigh, m_textureHigh, m_rboHigh;
    unsigned int m_fboMedium, m_textureMedium, m_rboMedium;
    unsigned int m_fboLow, m_textureLow, m_rboLow;

    unsigned int fovQualityMedium;
    unsigned int fovQualityLow;

    // Debug monitor
    DebugMonitor *m_debugMonitor = nullptr;
};
