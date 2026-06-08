#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

enum class FoveationMode
{
    STATIC,
    ADAPTIVE,
    PADDED,
    NO,
};

struct FoveationConfig
{
    FoveationMode mode;
    glm::vec2 innerRadius;
    glm::vec2 outerRadius;
    float minRadiusPercentage;
};