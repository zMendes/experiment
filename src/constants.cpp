#include "constants.h"
#include <cmath>

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT = 1080;

const float DIAGONAL_IN_INCHES = 24.0f;
const float DIST_MM = 600.0f;
const float diag_px = std::sqrt(SCR_WIDTH * SCR_WIDTH + SCR_HEIGHT * SCR_HEIGHT);
const float diag_mm = DIAGONAL_IN_INCHES * 25.4f;

const float SCR_WIDTH_MM = diag_mm * (SCR_WIDTH / diag_px);
const float SCR_HEIGHT_MM = diag_mm * (SCR_HEIGHT / diag_px);
float diagonal_in_inches = 24.0f;
float ASPECT_RATIO = (float)SCR_WIDTH / (float)SCR_HEIGHT;
float near = 0.1f;
float far = 10000.0f;

unsigned int GAZE_HISTORY_SIZE = 10;


const std::string FONT_PATH = "C:\\Users\\loe\\Documents\\liberation_mono\\LiberationMono-Bold.ttf";
const std::string MODEL_PATH = "c:\\Users\\loe\\experiment\\gaze_models\\continuous_gaze_experiment_displacement.onnx";
const std::string FOVDOTS_PATH = "c:\\Users\\loe\\Documents\\fovdots\\content_1_ref";

//----------EXPERIMENT DEFINITIONS----------
std::vector<float> RADII_VECTOR = {12.0f};
std::vector<float> DROPOFF_PERCENTAGES = { 0.4f };
unsigned int N_REPETITIONS_CLIP = 3;

//std::vector<float> RADII_VECTOR = {3.0f, 6.0f, 12.0f};
//std::vector<float> DROPOFF_PERCENTAGES = { 0.2f, 0.4f, 0.8f };

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

float ALPHA = 2.0f;
float BETA = 2.0f;

float GAMMA_SHRINK = 0.09f;