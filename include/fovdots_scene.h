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

class FovdotsScene : public IScene
{
public:
    FovdotsScene(int argc, char **argv, std::string texture_path, bool isMultipleTextures = false);

    void OnInit(SceneContext &ctx) override;
    void OnUpdate(float dt) override;
    void OnRender() override;
    void OnShutdown() override;

    void mouse_callback(GLFWwindow *window, double xpos, double ypos);
    void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
    void framebuffer_size_callback(GLFWwindow *window, int width, int height);

private:
    void InitQuad(GLuint *quadVAO);
    void InitFramebuffers();

private:
    SceneContext m_ctx;

    int m_argc;
    char **m_argv;
    std::string m_texture_path;
    bool m_isMultipleTextures;
    Camera m_camera;
    Shader *m_shader = nullptr;
    Shader *m_screenShader = nullptr;
    Shader *m_cross_shader = nullptr;
    Shader *m_compositeShader = nullptr;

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

    float m_deltaTime = 0.0f;
    float m_posX = 0.5f;
    float m_posY = 0.5f;

    bool m_showShading = false;
    bool isCursorEnabled = false;
    bool firstMouse = true;
    float lastX = 0.0f;
    float lastY = 0.0f;

    // experiment
    IExperiment *m_experiment = nullptr;

    //Foveation parameters
    unsigned int m_fboHigh, m_textureHigh, m_rboHigh;
    unsigned int m_fboMedium, m_textureMedium, m_rboMedium;
    unsigned int m_fboLow, m_textureLow, m_rboLow;

    unsigned int m_maxInnerRadius, m_maxMiddleRadius;
    unsigned int fovQualityMedium = 2;
    unsigned int fovQualityLow = 4;

};
