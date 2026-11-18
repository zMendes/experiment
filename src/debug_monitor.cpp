#include "debug_monitor.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include "constants.h"
#include "utils.h"
#include "saccade_experiment.h"

#include <iomanip>
#include <sstream>

static std::string formatFloat(float value, int decimals = 2)
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    return ss.str();
}

static std::string formatVec2(const glm::vec2 &v, int decimals = 3)
{
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals)
       << "(" << v.x << ", " << v.y << ")";
    return ss.str();
}

void DebugMonitor::Init(GLFWwindow *experimentWindow)
{
    std::cout << "Initializing Debug Monitor..." << std::endl;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_DECORATED, GLFW_TRUE);

    int monitorCount = 0;
    GLFWmonitor **monitors = glfwGetMonitors(&monitorCount);

    if (monitorCount > 1)
    {
        int x, y;
        glfwGetMonitorPos(monitors[1], &x, &y);
        const GLFWvidmode *mode = glfwGetVideoMode(monitors[1]);
        m_windowWidth = mode->width;
        m_windowHeight = mode->height;
        m_window = glfwCreateWindow(m_windowWidth, m_windowHeight, "Debug Monitor", nullptr, nullptr);
        glfwSetWindowPos(m_window, x, y);
    }
    if (!m_window)
    {
        m_experimentWindow = experimentWindow;
        return;
    }
    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(0);
    m_experimentWindow = experimentWindow;

    int width, height;
    glfwGetFramebufferSize(m_window, &width, &height);
    glViewport(0, 0, width, height);

    m_shader = new Shader("shaders/cross.vs", "shaders/cross.fs");
    m_gaze_shader = new Shader("shaders/gaze.vs", "shaders/gaze.fs");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    m_projection = glm::ortho(
        0.0f, (float)m_windowWidth,
        0.0f, (float)m_windowHeight);

    float s = 10.0f;

    float vertices[] = {
        -s, 0.0f,
        s, 0.0f,

        0.0f, -s,
        0.0f, s};

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    initQuad(&m_contentVAO);

    m_text = new Text();
    m_text->Init(FONT_PATH, "shaders/text.vs", "shaders/text.fs", 48);
    glfwMakeContextCurrent(experimentWindow);
}

DebugMonitor::~DebugMonitor()
{
    Shutdown();
}

void DebugMonitor::Shutdown()
{
    if (m_window)
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }
}

void DebugMonitor::DrawCross(const DebugState &state)
{
    if (!m_shader)
        return;

    glm::mat4 model = glm::translate(glm::mat4(1.0f),
                                     glm::vec3(state.target.x * m_windowWidth, state.target.y * m_windowHeight, 0.0f));

    m_shader->use();
    m_shader->setMat4("model", model);
    m_shader->setMat4("projection", m_projection);
    m_shader->setVec3("color", glm::vec3(1.0f, 0.0f, 0.0f));
    m_shader->setVec2("center", glm::vec2(100.0f, 100.0f));
    m_shader->setVec2("radius", glm::vec2(1.0f, 1.0f));

    glBindVertexArray(m_vao);
    glDrawArrays(GL_LINES, 0, 4);

    glBindVertexArray(0);
}

void DebugMonitor::Render(const DebugState &state)
{
    if (!m_window)
        return;

    double now = glfwGetTime();

    if (radiusCount == 0)
        averageRadius = state.radiusDva;
    else
        averageRadius = (averageRadius * radiusCount + state.radiusDva) / (radiusCount + 1);
    radiusCount++;

    if (state.phase != ExperimentPhase::FIXED && state.phase != ExperimentPhase::FOVEAFLEX)
    {
        averageRadius = 0.0f;
        radiusCount = 0;
    }

    GLFWwindow *previousContext = glfwGetCurrentContext();

    glfwMakeContextCurrent(m_window);

    int width, height;
    glfwGetFramebufferSize(m_window, &width, &height);
    glViewport(0, 0, width, height);
    glDisable(GL_DEPTH_TEST);

    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    DrawCross(state);

    m_gaze_shader->use();
    m_gaze_shader->setVec2("gaze", state.trueGaze * glm::vec2(m_windowWidth, m_windowHeight));
    m_gaze_shader->setFloat("radius", angleToPixels(0.15f));
    m_gaze_shader->setVec4("color", glm::vec4(0.0, 1.0, 0.0, 1.0));
    glBindVertexArray(m_contentVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    m_gaze_shader->setVec2("gaze", state.filteredGaze * glm::vec2(m_windowWidth, m_windowHeight));
    m_gaze_shader->setFloat("radius", angleToPixels(0.06f));
    m_gaze_shader->setVec4("color", glm::vec4(0.0, 1.0, 1.0, 0.4));
    glDrawArrays(GL_TRIANGLES, 0, 6);
    m_gaze_shader->setVec2("gaze", state.rawGaze * glm::vec2(m_windowWidth, m_windowHeight));
    m_gaze_shader->setFloat("radius", angleToPixels(0.1f));
    m_gaze_shader->setVec4("color", glm::vec4(0.0, 0.0, 1.0, 0.2));
    glDrawArrays(GL_TRIANGLES, 0, 6);

    float x = 20.0f;
    float y = height - 40.0f;

    const float lineHeight = 34.0f;
    const float scale = 0.55f;

    const glm::vec3 white(0.85f, 0.85f, 0.85f);
    const glm::vec3 green(0.2f, 1.0f, 0.2f);
    const glm::vec3 yellow(1.0f, 0.85f, 0.2f);
    const glm::vec3 red(1.0f, 0.2f, 0.2f);
    const glm::vec3 cyan(0.2f, 0.9f, 1.0f);

    auto drawText =
        [&](const std::string &text,
            const glm::vec3 &color = glm::vec3(0.85f))
    {
        m_text->Render(text, x, y, scale, color, width, height);
        y -= lineHeight;
    };

    drawText("Trial: " +
                 std::to_string(state.currentTrial + 1) +
                 " / " +
                 std::to_string(state.totalTrials),
             white);

    std::string phase = "PAUSE";
    phase = toString(state.phase);
    drawText("Phase: " + phase, cyan);
    y -= 10.0f;

    drawText("Filtered target error: " + formatFloat(state.filteredTargetErrorDva), green);
    y -= 10.0f;

    drawText("Avg Radius: " + formatFloat(averageRadius), yellow);
    y -= 10.0f;

    constexpr float GOOD_ERROR_DVA = 2.0f;
    constexpr float WARNING_ERROR_DVA = 4.0f;

    if (state.filteredTargetErrorDva <= GOOD_ERROR_DVA)
        drawText("TARGET OK", green);
    else if (state.filteredTargetErrorDva <= WARNING_ERROR_DVA)
        drawText("TARGET WARNING", yellow);
    else
        drawText("OFF TARGET", red);

    glfwSwapBuffers(m_window);

    m_lastRender = now;

    glfwMakeContextCurrent(previousContext);
}

bool DebugMonitor::ShouldRender(double currentTime)
{
    return (currentTime - m_lastRender) >= m_renderInterval;
}