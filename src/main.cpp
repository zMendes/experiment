#ifndef _WIN32
#include <getopt.h>
#endif
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "camera.h"
#include "stb_image.h"
#include "model.h"
#include "constants.h"
#include "shadingrate.h"
#include "utils.h"
#include "gaze_predictor.h"
#include "stb_image_write.h"

#include <vector>
#include <iostream>
#include <exception>

#include "engine.h"
#include "sponza_scene.h"
#include "fovdots_scene.h"

int main(int argc, char **argv)
{
    try
    {
        Engine engine(SCR_WIDTH, SCR_HEIGHT, "Experiment");

        engine.Run(std::make_unique<FovdotsScene>(
            argc, argv, FOVDOTS_PATH, true
        ));

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "\nERROR: " << error.what() << std::endl;
        return 1;
    }
}