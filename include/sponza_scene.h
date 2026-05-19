#pragma once
#include "scene.h"
#include "scene_context.h"
#include "shader.h"
#include "camera.h"
#include "model.h"
#include "foveation.h"
#include "gaze_predictor.h"

class SponzaScene : public IScene
{
public:
    SponzaScene(int argc, char **argv);

    void OnInit(SceneContext &ctx) override;
    void OnUpdate(float dt) override;
    void OnRender() override;
    void OnShutdown() override;

    void mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
    void mouse_callback(GLFWwindow *window, double xpos, double ypos);

private:
    void InitQuad();
    void InitFramebuffers();
    void ProcessInput(GLFWwindow *window);

private:
    SceneContext m_ctx;

    int m_argc;
    char **m_argv;

    Camera m_camera;
    Shader *m_shader = nullptr;
    Shader *m_screenShader = nullptr;
    Model *m_sponza = nullptr;

    GazePredictor *m_predictor = nullptr;

    GLuint m_fbo = 0;
    GLuint m_texture = 0;
    GLuint m_quadVAO = 0;

    float m_deltaTime = 0.0f;

    float m_posX = 0.5f;
    float m_posY = 0.5f;

    bool m_showShading = false;
    bool isCursorEnabled = false;
    bool firstMouse = true;
    float lastX = 0.0f;
    float lastY = 0.0f;
};