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

void Target::setTwoPositions(glm::vec2 pos1, glm::vec2 pos2)
{
    //normalize positions to texture coordinates
    position = pos1 * glm::vec2(TEXTURE_WIDTH, TEXTURE_HEIGHT) + glm::vec2((SCR_WIDTH - TEXTURE_WIDTH) / 2.0f, (SCR_HEIGHT - TEXTURE_HEIGHT) / 2.0f);
    nextPosition = pos2 * glm::vec2(TEXTURE_WIDTH, TEXTURE_HEIGHT) + glm::vec2((SCR_WIDTH - TEXTURE_WIDTH) / 2.0f, (SCR_HEIGHT - TEXTURE_HEIGHT) / 2.0f);
    hasNextPosition = true;
}

void Target::getTwoRandomPositions()
{
    int contentW = TEXTURE_WIDTH;
    int contentH = TEXTURE_HEIGHT;
    int contentX = (SCR_WIDTH - contentW) / 2;
    int contentY = (SCR_HEIGHT - contentH) / 2;
    int borderPadding = 20 + m_size; // padding to avoid target being too close to the edge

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
    if (nextSaccade == SaccadeType::NONE)
    {
        position = glm::vec2(
            MyRandom::Float(contentX + borderPadding, contentX + contentW - 1.0f - borderPadding),
            MyRandom::Float(contentY + borderPadding, contentY + contentH - 1.0f - borderPadding));
        hasNextPosition = false;
    }

    else if (nextSaccade != SaccadeType::LARGE)
    {
        float maxFitPx = 0.5 * std::min(contentW, contentH) - 1.0f;
        float maxFitDva = pixelsToAngle(maxFitPx);
        maxDist = std::min(maxDist, maxFitDva);
        if (minDist > maxDist)
        {
            std::cerr << "Saccade range does not fit inside content.\n";
            return;
        }

        float distDva = MyRandom::Float(minDist, maxDist);
        float dist = angleToPixels(distDva);

        float left = contentX + dist + borderPadding;
        float right = contentX + contentW - 1.0f - dist - borderPadding;
        float bottom = contentY + dist + borderPadding;
        float top = contentY + contentH - 1.0f - dist - borderPadding;

        while (left > right || bottom > top)
        {
            distDva = MyRandom::Float(minDist, maxDist);
            dist = angleToPixels(distDva);

            left = contentX + dist + borderPadding;
            right = contentX + contentW - 1.0f - dist - borderPadding;
            bottom = contentY + dist + borderPadding;
            top = contentY + contentH - 1.0f - dist - borderPadding;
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
    else
    {
        int MAX_POSITION_TRIES = 100;
        int MAX_ANGLE_TRIES = 100;

        for (int posTry = 0; posTry < MAX_POSITION_TRIES; posTry++)
        {
            float distDva = MyRandom::Float(minDist, maxDist);
            float dist = angleToPixels(distDva);

            glm::vec2 p(
                MyRandom::Float(contentX + borderPadding, contentX + contentW - 1.0f - borderPadding),
                MyRandom::Float(contentY + borderPadding, contentY + contentH - 1.0f - borderPadding));

            for (int angleTry = 0; angleTry < MAX_ANGLE_TRIES; angleTry++)
            {
                float angle = MyRandom::Float(0.0f, glm::two_pi<float>());

                glm::vec2 q = p + glm::vec2(
                                      dist * cos(angle),
                                      dist * sin(angle));

                if (q.x >= contentX + borderPadding &&
                    q.x < contentX + contentW - borderPadding &&
                    q.y >= contentY + borderPadding &&
                    q.y < contentY + contentH - borderPadding)
                {
                    position = p;
                    nextPosition = q;
                    hasNextPosition = true;
                    std::cout << "Found valid positions for large saccade after " << angleTry * MAX_POSITION_TRIES + posTry + 1 << " tries. Distance of " << distDva << " dva (" << dist << " px)." << std::endl;
                    return;
                }
            }
        }
        std::cout << "Failed to find valid positions for large saccade after " << MAX_POSITION_TRIES << " tries." << std::endl;
    }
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
        glm::vec2 arrowPos = position + dir * (m_size * 1.5f);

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