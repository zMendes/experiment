#pragma once

#include <deque>
#include <glm/glm.hpp>

#include "debug_state.h"
#include "shader.h"
#include "text.h"
#include "target.h"

struct GLFWwindow;

class DebugMonitor
{
public:
    DebugMonitor() = default;
    ~DebugMonitor();

    void Init(GLFWwindow *experimentWindow);
    void Render(const DebugState &state);
    void Shutdown();

private:
    bool ShouldRender(double currentTime);
    void DrawCross(const DebugState &state);

    GLFWwindow *m_window = nullptr;
    GLFWwindow *m_experimentWindow = nullptr;

    Shader *m_shader = nullptr;
    Shader *m_gaze_shader = nullptr;
    Text *m_text = nullptr;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_contentVAO = 0;
    glm::mat4 m_projection = glm::mat4(1.0f);

    double m_lastRender = 0.0;
    double m_renderInterval = 0.1;

    std::deque<glm::vec2> m_gazeTrail;
};