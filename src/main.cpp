#include <getopt.h>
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

#include "engine.h"
#include "sponza_scene.h"
#include "fovdots_scene.h"

int main(int argc, char **argv)
{
    Engine engine(SCR_WIDTH, SCR_HEIGHT, "Experiment");

    engine.Run(std::make_unique<FovdotsScene>(argc, argv, "/home/loe/foveaflex/fovdots_reference_rotated/", true));

    return 0;
}