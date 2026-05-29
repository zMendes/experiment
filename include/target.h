#pragma once
#include <glm/glm.hpp>
#include <random>

class Shader;

class Target
{
public:
    Target(float size);
    void Draw(Shader &shader);
    void RandomizePosition();
    void SetToCenter();
    glm::vec2 getPosition();
    glm::vec2 getPositionNormalized();

private:
    void Init();

private:
    unsigned int VAO, VBO;
    float m_size;
    glm::vec2 position;
    glm::mat4 projection;
};