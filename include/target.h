#pragma once
#include <glm/glm.hpp>
#include <random>

class Shader;

enum class SaccadeType
{
    NONE,
    SMALL,
    MEDIUM,
    LARGE,
};

inline const char *saccadeTypeToString(SaccadeType type)
{
    switch (type)
    {
    case SaccadeType::NONE:
        return "Fixation";
    case SaccadeType::SMALL:
        return "Small";
    case SaccadeType::MEDIUM:
        return "Medium";
    case SaccadeType::LARGE:
        return "Large";
    default:
        return "Unknown";
    }
}

class Target
{
public:
    struct RenderState
    {
        glm::vec2 position{0}, nextPosition{0};
        bool hasNextPosition = false, showArrow = false, visible = true;
    };
    RenderState getRenderState() const;
    void setReplayState(const RenderState &state);
    Target(float size);
    void draw(Shader &shader);
    void setNextClipSaccadeType(SaccadeType type);
    void getTwoRandomPositions();
    void setTwoPositions(glm::vec2 pos1, glm::vec2 pos2);
    void setToCenter();
    void setPosition(glm::vec2 pos);
    glm::vec2 getPosition();
    glm::vec2 getPositionNormalized();
    glm::vec2 getNextPositionNormalized();
    void setShowArrow(bool show);
    void setBlinking(bool enabled);
    void toNextPosition();
    void getNextForSecondClip();

private:
    void init();
    void getNextPositionByDist(float distDva);

private:
    unsigned int VAO, VBO;
    unsigned int arrowVAO, arrowVBO;
    bool replayStateActive = false;
    bool replayVisible = true;
    bool lastDrawVisible = true;
    float m_size;
    glm::vec2 position, nextPosition;
    bool hasNextPosition = false;
    glm::mat4 projection;
    bool showArrow = false;
    bool blinkEnabled = true;
    bool blinkVisible = true;
    float blinkTimer = 0.0f;
    float blinkDuration = 0.15f;
    float lastSaccadeDist = 0.0f;
    SaccadeType nextSaccade;

    float minSaccadeDistanceDva = 2.0f;
    float maxSaccadeDistanceDva = 15.0f;

    float smallSaccadeMaxDva = 5.0f;
    float mediumSaccadeMinDva = 7.0f;
    float mediumSaccadeMaxDva = 10.0f;
};