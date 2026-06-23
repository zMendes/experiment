#include "constants.h"
#include <cmath>

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT = 1080;

const std::string FONT_PATH = "C:\\Users\\loe\\Documents\\liberation_mono\\LiberationMono-Bold.ttf";
const std::string MODEL_PATH = "c:\\Users\\loe\\experiment\\gaze_models\\continuous_gaze_experiment_displacement.onnx";
const std::string FOVDOTS_PATH = "c:\\Users\\loe\\Documents\\fovdots\\content_1_ref";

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
float INNER_R_DEG = 5.0f;
float MIDDLE_R_DEG = 7.5f;

float AVERAGE_PREDICTION_ERROR = 5.0f;

float ALPHA = 0.2f;
float BETA = 0.5;

unsigned int GAZE_HISTORY_SIZE = 10;

std::vector<float> RADII_VECTOR = {5.0f, 8.0f, 12.0f};
std::vector<float> DROPOFF_PERCENTAGES = {0.2f, 0.4f, 0.8f};

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;
