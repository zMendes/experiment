#include "target.h"
#include "shader.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glfw/glfw3.h>
#include "constants.h"
#include "my_random.h"
#include "utils.h"

Target::Target(float size)
    : m_size(size)
{
    init();
}

void Target::init()
{
    float s = m_size;

    // Two lines forming a cross
    float vertices[] = {
        -s, 0.0f,
        s, 0.0f,

        0.0f, -s,
        0.0f, s};

    float arrowVertices[] = {// simple triangle
                             -s / 2, 0.0f,
                             0.0f, s * 2.0f,
                             s / 2, 0};

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glGenVertexArrays(1, &arrowVAO);
    glGenBuffers(1, &arrowVBO);

    // cross
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // arrow
    glBindVertexArray(arrowVAO);
    glBindBuffer(GL_ARRAY_BUFFER, arrowVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(arrowVertices), arrowVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    projection = glm::ortho(
        0.0f, (float)SCR_WIDTH,
        0.0f, (float)SCR_HEIGHT);
}

void Target::setNextClipSaccadeType(SaccadeType type)
{
    nextSaccade = type;
}

void Target::getTwoRandomPositions()
{
    int contentW = TEXTURE_WIDTH;
    int contentH = TEXTURE_HEIGHT;
    int contentX = (SCR_WIDTH - contentW) / 2;
    int contentY = (SCR_HEIGHT - contentH) / 2;

    float minDist, maxDist;
    if (nextSaccade == SaccadeType::SMALL)
    {
        minDist = minSaccadeDistanceDva;
        maxDist = smallSaccadeMaxDva;
    }
    else if (nextSaccade == SaccadeType::MEDIUM)
    {
        minDist = smallSaccadeMaxDva;
        maxDist = mediumSaccadeMaxDva;
    }
    else
    {
        minDist = mediumSaccadeMaxDva;
        maxDist = maxSaccadeDistanceDva;
    }

    float maxFitPx = 0.5f * std::min(contentW, contentH) - 1.0f;
    float maxFitDva = pixelsToAngle(maxFitPx);
    maxDist = std::min(maxDist, maxFitDva);
    if (minDist > maxDist)
    {
        std::cerr << "Saccade range does not fit inside content.\n";
        return;
    }

    float distDva = MyRandom::Float(minDist, maxDist);
    float dist = angleToPixels(distDva);

    float left = contentX + dist;
    float right = contentX + contentW - 1.0f - dist;
    float bottom = contentY + dist;
    float top = contentY + contentH - 1.0f - dist;

    while (left > right || bottom > top)
    {
        distDva = MyRandom::Float(minDist, maxDist);
        dist = angleToPixels(distDva);

        left = contentX + dist;
        right = contentX + contentW - 1.0f - dist;
        bottom = contentY + dist;
        top = contentY + contentH - 1.0f - dist;
    }

    position = glm::vec2(
        MyRandom::Float(left, right),
        MyRandom::Float(bottom, top));

    float angle = MyRandom::Float(0.0f, glm::two_pi<float>());
    nextPosition = position + glm::vec2(
                                  dist * std::cos(angle),
                                  dist * std::sin(angle));

    hasNextPosition = true;
}

void Target::setToCenter()
{
    position = glm::vec2(SCR_WIDTH / 2.0f, SCR_HEIGHT / 2.0f);
}

void Target::setPosition(glm::vec2 pos)
{
    position = pos;
}

void Target::setBlinking(bool enabled)
{
    blinkEnabled = enabled;
    blinkVisible = true;
    blinkTimer = glfwGetTime();
}

void Target::draw(Shader &shader)
{
    if (blinkEnabled)
    {
        float currentTime = glfwGetTime();
        if (currentTime - blinkTimer >= blinkDuration)
        {
            blinkVisible = !blinkVisible;
            blinkTimer = currentTime;
        }

        if (!blinkVisible)
            return;
    }
    shader.use();
    shader.setVec3("color", glm::vec3(1.0f, 0.0f, 0.0f));

    glm::mat4 model = glm::translate(glm::mat4(1.0f),
                                     glm::vec3(position, 0.0f));
    shader.setMat4("model", model);
    shader.setMat4("projection", projection);
    glLineWidth(3.0f);
    glBindVertexArray(VAO);
    glDrawArrays(GL_LINES, 0, 4);
    if (hasNextPosition && showArrow)
    {
        glm::vec2 delta = nextPosition - position;
        float len = glm::length(delta);
        glm::vec2 dir = delta / len;
        glm::vec2 perp(-dir.y, dir.x);

        if (perp.y < 0.0f)
            perp = -perp;

        glm::vec2 arrowPos = position + dir * (m_size * 1.5f) + perp * (m_size * 1.2f);

        glm::vec2 arrowDir = nextPosition - arrowPos;
        float angle = std::atan2(arrowDir.y, arrowDir.x) - glm::half_pi<float>();

        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(arrowPos, 0.0f));
        model = glm::rotate(model, angle, glm::vec3(0.0f, 0.0f, 1.0f));
        float scaleFactor = glm::distance(position / glm::vec2(SCR_WIDTH, SCR_HEIGHT), nextPosition / glm::vec2(SCR_WIDTH, SCR_HEIGHT));
        // normalize scale factor to be between 0.5 and 3.0
        scaleFactor = scaleFactor * 3.0f;
        scaleFactor = std::clamp(scaleFactor, 0.5f, 3.0f);

        model = glm::scale(model, glm::vec3(1.0f, scaleFactor, 1.0f));
        shader.setVec3("color", glm::vec3(0.0f, 1.0f, 0.5f));
        shader.setMat4("model", model);
        glBindVertexArray(arrowVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
}

glm::vec2 Target::getPosition()
{
    return position;
}

glm::vec2 Target::getPositionNormalized()
{
    return position / glm::vec2(SCR_WIDTH, SCR_HEIGHT);
}

glm::vec2 Target::getNextPositionNormalized()
{
    return nextPosition / glm::vec2(SCR_WIDTH, SCR_HEIGHT);
}

void Target::toNextPosition()
{
    position = nextPosition;
    nextPosition = glm::vec2(0.0f, 0.0f);
    hasNextPosition = false;
}

void Target::setShowArrow(bool show)
{
    showArrow = show;
}