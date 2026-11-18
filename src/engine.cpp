#include "engine.h"
#include "scene.h"
#include "scene_context.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <chrono>
#include <thread>

Engine::Engine(int width, int height, const char *title)
    : m_width(width), m_height(height), m_title(title)
{
    if (!InitGLFW())
        throw std::runtime_error("Failed to initialize GLFW");

    if (!InitGLAD())
        throw std::runtime_error("Failed to initialize GLAD");
}

Engine::~Engine()
{
    Shutdown();
}

bool Engine::InitGLFW()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwSetErrorCallback(Engine::glfwError_callback);

    m_window = glfwCreateWindow(m_width, m_height, m_title, nullptr, nullptr);
    if (!m_window)
    {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(0); // uncapped FPS

    return true;
}

void Engine::glfwError_callback(int error, const char *description)
{
    std::cerr << "GLFW Error (" << error << "): " << description << std::endl;
}

bool Engine::InitGLAD()
{
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD\n";
        return false;
    }

    glViewport(0, 0, m_width, m_height);
    return true;
}

void Engine::Run(std::unique_ptr<IScene> scene)
{
    if (!m_window)
    {
        std::cerr << "Window not initialized!\n";
        return;
    }
    m_scene = std::move(scene);

    SceneContext ctx{};
    ctx.window = m_window;

    m_scene->OnInit(ctx);

    MainLoop();

    m_scene->OnShutdown();
}

void Engine::MainLoop()
{
    using Clock = std::chrono::steady_clock;

    const auto framePeriod = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(1.0 / 120.0));

    auto nextFrame = Clock::now();

    int frameCount = 0;
    float currentTime = 0.0f;

    while (!glfwWindowShouldClose(m_window))
    {
        glfwMakeContextCurrent(m_window);

        frameCount++;
        const float now = static_cast<float>(glfwGetTime());
        m_deltaTime = now - currentTime;
        currentTime = now;
        if (showFPS && currentTime - m_lastTime >= FPS_SHOW_SECONDS)
        {
            std::cout << "FPS: " << frameCount << std::endl;
            m_lastTime = currentTime;
            frameCount = 0;
        }

        m_scene->OnUpdate(m_deltaTime);
        if (glfwWindowShouldClose(m_window))
            break;

        m_scene->OnRender();
        glfwSwapBuffers(m_window);
        m_scene->OnFramePresented(glfwGetTime());
        m_scene->OnRenderDebugMonitor();

        glfwPollEvents();
        if (m_scene->IsOfflineReplay()) continue;

        nextFrame += framePeriod;
        std::this_thread::sleep_until(nextFrame);

        const auto afterWait = Clock::now();
        if (afterWait > nextFrame)
            nextFrame = afterWait;
    }
}

void Engine::Shutdown()
{
    m_scene.reset();

    if (m_window)
    {
        glfwDestroyWindow(m_window);
        m_window = nullptr;
    }

    glfwTerminate();
}