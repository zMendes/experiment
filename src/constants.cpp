#include "constants.h"
#include <cmath>

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT = 1080;
const unsigned int SAMPLING_RATE = 60;

const unsigned int TEXTURE_WIDTH = 1600;
const unsigned int TEXTURE_HEIGHT = 1400;

unsigned int CONTENT_WIDTH = SCR_WIDTH;
unsigned int CONTENT_HEIGHT = SCR_HEIGHT;

const float DIAGONAL_IN_INCHES = 22.0f;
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
unsigned int N_REPETITIONS_CLIP = 3;

std::vector<float> RADII_VECTOR = {3.0f, 4.0f, 6.0f};
std::vector<float> DROPOFF_PERCENTAGES = {0.20f, 0.60f};

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

float ALPHA = 1.0f;
float BETA = 1.0f;

/*
Pilot
5 radii x 4 movement levels x 2 repetitions  = 40
10–12 participants;
fovdots
4–6 second clips;
hierarchical logistic detectability curve;

Atualizar pergunta: Qual é o clipe que apresenta foveação?

Criar a curva e identificar baseado no threshold de detectabilidade (75%)
Com isso, escolher 2 raios para o main

3
4
5
6
7


Main
2 radii x 2 adaptation ranges  x 3 saccades x 4 repetitions  = 48 
24–30 participants;
primary non-inferiority analysis;
mixed-effects logistic model;
per-saccade estimates even when the primary test aggregates them;
fragment/GPU-cost metrics;
*/