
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
glm::vec2 angleToNormRadius(float deg);
float pixelsToAngle(float pixels);
float angleToPixels(float angle);
glm::vec2 angleToNorm(glm::vec2 angle);
glm::vec2 normToAngle(glm::vec2 normPos);
float normRadiusToAngle(glm::vec2 norm_radius);
unsigned int loadTexture(char const *path);
std::vector<std::string> getTexturesInDirectory(const std::string &directory);
void createFramebuffers(unsigned int &fbo, unsigned int &texture, unsigned int &rbo, int width, int height);
void initQuad(GLuint *quadVAO);
