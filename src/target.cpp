#include "target.h"
#include "shader.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include "constants.h"
#include "my_random.h"
#include "utils.h"

Target::Target(float size)
    : m_size(size)
{
    Init();
}

void Target::Init()
{
    float s = m_size;

    // Two lines forming a cross
    float vertices[] = {
        -s, 0.0f,
        s, 0.0f,

        0.0f, -s,
        0.0f, s};

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          2 * sizeof(float), (void *)0);

    glBindVertexArray(0);

    projection = glm::ortho(
        0.0f, (float)SCR_WIDTH,
        0.0f, (float)SCR_HEIGHT);
}

void Target::RandomizePosition()
{
    glm::vec2 newPos = glm::vec2(MyRandom::Int(0, SCR_WIDTH - 1), MyRandom::Int(0, SCR_HEIGHT - 1));
    float minDistPx = angleToNormRadius(2.0f) * std::min(SCR_WIDTH, SCR_HEIGHT);
    while (glm::distance(newPos, position) < minDistPx)
    {
        newPos = glm::vec2(MyRandom::Int(0, SCR_WIDTH - 1), MyRandom::Int(0, SCR_HEIGHT - 1));
    }
    position = newPos;
}

void Target::SetToCenter()
{
    position = glm::vec2(SCR_WIDTH / 2.0f, SCR_HEIGHT / 2.0f);
}

void Target::Draw(Shader &shader)
{
    shader.use();
    shader.setVec3("color", glm::vec3(1.0f, 0.0f, 0.0f));

    glm::mat4 model = glm::translate(glm::mat4(1.0f),
                                     glm::vec3(position, 0.0f));
    shader.setMat4("model", model);
    shader.setMat4("projection", projection);
    glLineWidth(3.0f);
    glBindVertexArray(VAO);
    glDrawArrays(GL_LINES, 0, 4);
}

glm::vec2 Target::getPosition()
{
    return position;
}

glm::vec2 Target::getPositionNormalized()
{
    return position / glm::vec2(SCR_WIDTH, SCR_HEIGHT);
}