#include "utils.h"
#include "constants.h"
#include <stb_image.h>
#include <glm/glm.hpp>
#include <cmath>
#include <glad/glad.h>
#include <iostream>
#include <filesystem>

float deg2rad(float deg)
{
    return deg * 3.1415 / 180.0f;
}

float angleToNormRadius(float deg)
{
    float diagPx = std::sqrt(SCR_WIDTH * SCR_WIDTH + SCR_HEIGHT * SCR_HEIGHT);
    float diagMM = DIAGONAL_IN_INCHES * 25.4f;
    float pixelSizeMM = diagMM / diagPx;

    float rad = deg2rad(deg);
    float sizeMM = 2.0f * DIST_MM * std::tan(rad / 2.0f);
    float sizePx = sizeMM / pixelSizeMM;

    float screenSizePx = std::min(SCR_WIDTH, SCR_HEIGHT);
    return (sizePx / screenSizePx) / 2.0f; // radius
}

glm::vec2 angleToNorm(glm::vec2 anglePos)
{
    float dx_mm = DIST_MM * std::tan(glm::radians(anglePos.x));
    float dy_mm = DIST_MM * std::tan(glm::radians(anglePos.y));

    float norm_x = dx_mm / SCR_WIDTH_MM + 0.5f;
    float norm_y = dy_mm / SCR_HEIGHT_MM + 0.5f;

    return glm::vec2(norm_x, norm_y);
}
glm::vec2 normToAngle(glm::vec2 normPos)
{
    float cx = normPos.x - 0.5f;
    float cy = normPos.y - 0.5f;

    float dx_mm = cx * SCR_WIDTH_MM;
    float dy_mm = cy * SCR_HEIGHT_MM;

    float angle_x = atan(dx_mm / DIST_MM) * 180.0f / M_PI;
    float angle_y = atan(dy_mm / DIST_MM) * 180.0f / M_PI;

    return glm::vec2(angle_x, angle_y);
}

float normRadiusToAngle(float norm_radius)
{
    float screenSizePx = std::min(SCR_WIDTH, SCR_HEIGHT);

    float radius_px = norm_radius * screenSizePx;

    float px_per_mm = screenSizePx / SCR_HEIGHT_MM;

    float radius_mm = radius_px / px_per_mm;

    float rad = 2.0f * std::atan(radius_mm / DIST_MM);

    return rad * (180.0f / M_PI);
}

unsigned int loadTexture(char const *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format, format2;
        if (nrComponents == 1)
        {
            format = GL_RED;
            format2 = GL_RED;
        }
        else if (nrComponents == 3)
        {
            format = GL_SRGB;
            format2 = GL_RGB;
        }
        else if (nrComponents == 4)
        {
            format = GL_SRGB_ALPHA;
            format2 = GL_RGBA;
        }

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format2, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

std::vector<std::string> getTexturesInDirectory(const std::string &directory)
{
    std::vector<std::string> texture_files;
    for (const auto &entry : std::filesystem::directory_iterator(directory))
    {
        if (entry.is_regular_file())
        {
            // cpp 17 does not have ends_with :(
            std::string path = entry.path().string();
            if (path.substr(path.size() - 4) == ".png" || path.substr(path.size() - 4) == ".jpg" || path.substr(path.size() - 5) == ".jpeg")
            {
                texture_files.push_back(path);
            }
        }
    }
    return texture_files;
}

void createFramebuffers(unsigned int &fbo, unsigned int &texture, unsigned int &rbo, int width, int height)
{
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}