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
    float innerRadius;
    float outerRadius;
    float maxRadius;
};

inline const char *toString(FoveationMode mode)
{
    switch (mode)
    {
    case FoveationMode::STATIC:
        return "STATIC";
    case FoveationMode::ADAPTIVE:
        return "FOVEAFLEX";
    case FoveationMode::NO:
        return "NO";
    default:
        return "UNKNOWN";
    }
}