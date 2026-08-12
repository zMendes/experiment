#include "constants.h"
#include <cmath>

const unsigned int SCR_WIDTH = 2560;
const unsigned int SCR_HEIGHT = 1440;
const unsigned int SAMPLING_RATE = 60;

<<<<<<< Updated upstream
const unsigned int TEXTURE_WIDTH = 1600;
const unsigned int TEXTURE_HEIGHT = 1400;
=======
const unsigned int TEXTURE_WIDTH = 1920 / 1.3f;
const unsigned int TEXTURE_HEIGHT = 1080 / 1.3f;
>>>>>>> Stashed changes

const float DIAGONAL_IN_INCHES = 27.0f;
const float DIST_MM = 600.0f;
const float diag_px = std::sqrt(SCR_WIDTH * SCR_WIDTH + SCR_HEIGHT * SCR_HEIGHT);
const float diag_mm = DIAGONAL_IN_INCHES * 25.4f;

const float SCR_WIDTH_MM = diag_mm * (SCR_WIDTH / diag_px);
const float SCR_HEIGHT_MM = diag_mm * (SCR_HEIGHT / diag_px);
float ASPECT_RATIO = (float)SCR_WIDTH / (float)SCR_HEIGHT;
float near = 0.1f;
float far = 10000.0f;

const std::string FONT_PATH = "C:\\Users\\loe\\Documents\\liberation_mono\\LiberationMono-Bold.ttf";
const std::string FOVDOTS_PATH = "c:\\Users\\loe\\Documents\\fovdots\\content_1_ref";

//----------EXPERIMENT DEFINITIONS----------
unsigned int N_REPETITIONS_CLIP = 1;

std::vector<float> RADII_VECTOR = {6.0f};
std::vector<float> DROPOFF_PERCENTAGES = {0.20f};

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

float ALPHA = 1.0f;
float BETA = 1.0f;