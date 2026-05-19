#pragma once

#include <map>
#include <string>

#include <glm/glm.hpp>
#include <freetype2/ft2build.h>
#include FT_FREETYPE_H

#include "shader.h"

struct Character
{
    unsigned int TextureID;
    glm::ivec2   Size;
    glm::ivec2   Bearing;
    unsigned int Advance;
};

class Text
{
public:
    Text();
    ~Text();

    bool Init(const std::string& fontPath,
              const std::string& vertexShaderPath,
              const std::string& fragmentShaderPath,
              unsigned int fontSize);

    void Render(const std::string& text,
                float x,
                float y,
                float scale,
                const glm::vec3& color,
                int screenWidth,
                int screenHeight);

    void Shutdown();

private:
    Shader* m_shader = nullptr;
    std::map<char, Character> m_characters;
    unsigned int m_VAO = 0;
    unsigned int m_VBO = 0;
};