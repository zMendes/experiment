#pragma once

class Renderer;
struct GLFWwindow;
class AssetManager;

struct SceneContext
{
    Renderer *renderer;
    GLFWwindow *window;
    AssetManager *assets;
};