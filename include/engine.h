#pragma once
#include <memory>

struct GLFWwindow;
class IScene;

class Engine
{
public:
    Engine(int width, int height, const char *title);
    ~Engine();

    void Run(std::unique_ptr<IScene> scene);

private:
    bool InitGLFW();
    bool InitGLAD();
    void MainLoop();
    void Shutdown();
    static void glfwError_callback(int error, const char* description);

private:
    int m_width;
    int m_height;
    const char *m_title;

    GLFWwindow *m_window = nullptr;

    std::unique_ptr<IScene> m_scene;

    double m_deltaTime = 0.0;
    double m_lastTime = 0.0;

    bool showFPS = true;
    double FPS_SHOW_SECONDS = 1.0;
};