#include "target.h"
#include "shader.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <GLFW/glfw3.h>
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

    float thickness = 3.0f;
    float length = s * 1.2f;

    float arrowVertices[] = {
        // Triangle 1
        0.0f, -thickness / 2,
        length, -thickness / 2,
        length, thickness / 2,

        // Triangle 2
        0.0f, -thickness / 2,
        length, thickness / 2,
        0.0f, thickness / 2};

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

void Target::setTwoPositions(glm::vec2 pos1, glm::vec2 pos2)
{
    // normalize positions to texture coordinates
    position = pos1 * glm::vec2(CONTENT_WIDTH, CONTENT_HEIGHT);
    nextPosition = pos2 * glm::vec2(CONTENT_WIDTH, CONTENT_HEIGHT);
    hasNextPosition = true;
}

void Target::getTwoRandomPositions()
{
    setToCenter();

    float minDist, maxDist;
    if (nextSaccade == SaccadeType::SMALL)
    {
        minDist = minSaccadeDistanceDva;
        maxDist = smallSaccadeMaxDva;
    }
    else if (nextSaccade == SaccadeType::MEDIUM)
    {
        minDist = mediumSaccadeMinDva;
        maxDist = mediumSaccadeMaxDva;
    }
    else
    {
        minDist = mediumSaccadeMaxDva;
        maxDist = maxSaccadeDistanceDva;
    }
    if (nextSaccade == SaccadeType::NONE)
    {
        nextPosition = position;
        hasNextPosition = false;
        return;
    }

    float distDva = MyRandom::Float(minDist, maxDist);
    getNextPositionByDist(distDva);
}
void Target::getNextPositionByDist(float distDva)
{
    if (nextSaccade == SaccadeType::NONE)
    {
        nextPosition = position;
        hasNextPosition = false;
        return;
    }
    float dist = angleToPixels(distDva);

    int contentX = (SCR_WIDTH - CONTENT_WIDTH) / 2;
    int contentY = (SCR_HEIGHT - CONTENT_HEIGHT) / 2;
    int borderPadding = 20 + m_size; // padding to avoid target being too close to the edge

    const int minX = contentX + borderPadding;
    const int maxX = contentX + CONTENT_WIDTH - 1 - borderPadding;
    const int minY = contentY + borderPadding;
    const int maxY = contentY + CONTENT_HEIGHT - 1 - borderPadding;

    constexpr int MAX_TRIES = 1000;
    bool found = false;

    for (int attempt = 0; attempt < MAX_TRIES; ++attempt)
    {
        float angle = MyRandom::Float(
            0.0f,
            glm::two_pi<float>());

        glm::vec2 candidate = position + glm::vec2(
                                             dist * std::cos(angle),
                                             dist * std::sin(angle));

        if (candidate.x >= minX &&
            candidate.x <= maxX &&
            candidate.y >= minY &&
            candidate.y <= maxY)
        {
            nextPosition = candidate;
            hasNextPosition = true;
            found = true;
            std::cout << "Found position: " << distDva << " DVA, " << dist << " px, " << "attempt " << attempt + 1 << std::endl;
            break;
        }
    }

    if (!found)
    {
        std::cerr << "Could not find valid target position for " << distDva << " DVA after " << MAX_TRIES << " attempts." << std::endl;

        hasNextPosition = false;
    }
    lastSaccadeDist = distDva;
}

void Target::getNextForSecondClip()
{
    setToCenter();
    getNextPositionByDist(lastSaccadeDist);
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
    lastDrawVisible = true;
    if (replayStateActive)
    {
        lastDrawVisible = replayVisible;
        if (!replayVisible)
            return;
    }
    else if (blinkEnabled)
    {
        float currentTime = glfwGetTime();
        if (currentTime - blinkTimer >= blinkDuration)
        {
            blinkVisible = !blinkVisible;
            blinkTimer = currentTime;
        }

        lastDrawVisible = blinkVisible;
        if (!blinkVisible)
            return;
    }
    shader.use();
    shader.setVec2("center", glm::vec2(0.0f, 0.0f));
    shader.setVec2("radius", glm::vec2(2.5f));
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
        glm::vec2 arrowPos = position; // + dir * (m_size * 1.5f);

        glm::vec2 arrowDir = nextPosition - arrowPos;
        float angle = std::atan2(arrowDir.y, arrowDir.x); //- glm::half_pi<float>();

        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(arrowPos, 0.0f));
        model = glm::rotate(model, angle, glm::vec3(0.0f, 0.0f, 1.0f));
        float scaleFactor = glm::distance(position / glm::vec2(SCR_WIDTH, SCR_HEIGHT), nextPosition / glm::vec2(SCR_WIDTH, SCR_HEIGHT));
        // normalize scale factor to be between 0.5 and 3.0
        scaleFactor = scaleFactor * 3.0f;
        scaleFactor = std::clamp(scaleFactor, 0.5f, 3.0f);

        model = glm::scale(model, glm::vec3(scaleFactor, 1.0f, 1.0f));
        shader.setVec3("color", glm::vec3(0.0f, 0.0f, 1.0f));
        shader.setMat4("model", model);
        glBindVertexArray(arrowVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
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
    if (!hasNextPosition)
        return;
    position = nextPosition;
    nextPosition = glm::vec2(0.0f, 0.0f);
    hasNextPosition = false;
}

void Target::setShowArrow(bool show)
{
    showArrow = show;
}
Target::RenderState Target::getRenderState() const
{
    return {position, nextPosition, hasNextPosition, showArrow, lastDrawVisible};
}
void Target::setReplayState(const RenderState &s)
{
    replayStateActive = true;
    position = s.position;
    nextPosition = s.nextPosition;
    hasNextPosition = s.hasNextPosition;
    showArrow = s.showArrow;
    replayVisible = s.visible;
}
