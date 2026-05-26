// SponzaScene.cpp
#include <getopt.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>

#include "sponza_scene.h"
#include "constants.h"
#include "utils.h"

SponzaScene::SponzaScene(int argc, char **argv)
    : m_argc(argc),
      m_argv(argv),
      m_camera(glm::vec3(-180.744f, 172.131f, -10.54f),
               glm::vec3(0.0f, 1.0f, 0.0f),
               0.89f,
               -17.04f)
{
}

void SponzaScene::OnInit(SceneContext &ctx)
{
    m_ctx = ctx;
    glfwSetWindowUserPointer(m_ctx.window, this);
    glfwSetCursorPosCallback(m_ctx.window,
                             [](GLFWwindow *window, double xpos, double ypos)
                             {
                                 auto *scene =
                                     static_cast<SponzaScene *>(glfwGetWindowUserPointer(window));

                                 if (scene)
                                     scene->mouse_callback(window, xpos, ypos);
                             });

    glfwSetMouseButtonCallback(m_ctx.window,
                               [](GLFWwindow *window, int button, int action, int mods)
                               {
                                   auto *scene =
                                       static_cast<SponzaScene *>(glfwGetWindowUserPointer(window));

                                   if (scene)
                                       scene->mouse_button_callback(window, button, action, mods);
                               });

    m_shader = new Shader("../shaders/vrs.vs", "../shaders/vrs.fs");
    m_screenShader = new Shader("../shaders/screen.vs", "../shaders/screen.fs");

    m_sponza = new Model("../models/sponza/sponza.obj");

    InitQuad();
    InitFramebuffers();
}

void SponzaScene::OnUpdate(float dt)
{
    m_deltaTime = dt;
    SponzaScene::ProcessInput(m_ctx.window);
}

void SponzaScene::OnRender()
{
    glm::mat4 view = m_camera.GetViewMatrix();
    glm::mat4 projection = glm::perspective(
        glm::radians(m_camera.Zoom),
        (float)SCR_WIDTH / SCR_HEIGHT,
        0.1f,
        10000.0f);

    glm::mat4 model = glm::scale(glm::mat4(1.0f), glm::vec3(0.20f));

    m_shader->use();

    m_shader->setMat4("view", view);
    m_shader->setMat4("model", model);
    m_shader->setVec3("viewPos", m_camera.Position);
    m_shader->setMat4("projection", projection);
    m_shader->setVec3("dirLight.direction", -0.2f, -10.0f, -0.3f);
    m_shader->setVec3("dirLight.ambient", 0.4f, 0.4f, 0.4f);
    m_shader->setVec3("dirLight.diffuse", 0.5f, 0.5f, 0.5f);
    m_shader->setVec3("dirLight.specular", 0.7f, 0.7f, 0.7f);
    m_shader->setBool("showShading", m_showShading);

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

    glClearColor(1.f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    m_shader->use();
    m_sponza->Draw(*m_shader);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

    m_screenShader->use();
    glBindVertexArray(m_quadVAO);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    m_screenShader->setInt("screenTexture", 0);
    m_screenShader->setBool("showShading", m_showShading);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR)
        std::cout << err << std::endl;
}

void SponzaScene::OnShutdown()
{
    delete m_shader;
    delete m_screenShader;
    delete m_sponza;
}

void SponzaScene::InitQuad()
{
    float quadVertices[] = {
        // positions   // texCoords
        -1.0f, 1.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
        1.0f, -1.0f, 1.0f, 0.0f,

        -1.0f, 1.0f, 0.0f, 1.0f,
        1.0f, -1.0f, 1.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 1.0f};
    unsigned int quadVBO;
    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));
    glBindVertexArray(0);
}

void SponzaScene::InitFramebuffers()
{
    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

    glGenTextures(1, &m_texture);
    glBindTexture(GL_TEXTURE_2D, m_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);

    unsigned int rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, SCR_WIDTH, SCR_HEIGHT);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SponzaScene::ProcessInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        m_camera.ProcessKeyboard(FORWARD, m_deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        m_camera.ProcessKeyboard(BACKWARD, m_deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        m_camera.ProcessKeyboard(LEFT, m_deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        m_camera.ProcessKeyboard(RIGHT, m_deltaTime);
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
        m_showShading = !m_showShading;
}

void SponzaScene::mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        isCursorEnabled = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
    {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
        isCursorEnabled = false;

        firstMouse = true;
    }
}

void SponzaScene::mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    const float sensitivity = 0.3f;
    if (!isCursorEnabled)
    {
        float xoffset_fov = ((xpos / SCR_WIDTH) - m_posX) * sensitivity;
        float yoffset_fov = ((1 - ypos / SCR_HEIGHT) - m_posY) * sensitivity;
        m_posX += xoffset_fov;
        m_posY += yoffset_fov;
        m_posX = std::clamp(m_posX, 0.f, 1.f);
        m_posY = std::clamp(m_posY, 0.f, 1.f);
        return;
    }
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    m_camera.ProcessMouseMovement(xoffset, yoffset);
}