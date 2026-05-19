
#pragma once
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <utility>
#include <string>
#include <vector>

typedef struct
{
    int ts;
    int event;
    double x;
    double y;
    double xT;
    double yT;

} Gaze;

float deg2rad(float deg);
float angleToNormRadius(float deg);
float normToAngle(float norm_x, float norm_y);
float normRadiusToAngle(float norm_radius);
unsigned int loadTexture(char const *path);
std::vector<std::string> getTexturesInDirectory(const std::string &directory);
void createFramebuffers(unsigned int &fbo, unsigned int &texture, unsigned int &rbo, int width, int height);