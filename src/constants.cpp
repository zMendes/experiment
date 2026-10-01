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

const std::string FONT_PATH = "C:\\Users\\leo\\Documents\\liberation_mono\\LiberationMono-Bold.ttf";
const std::string FOVDOTS_PATH = "c:\\Users\\leo\\Documents\\fovdots\\content_1_ref";

//----------EXPERIMENT DEFINITIONS----------
unsigned int N_REPETITIONS_CLIP = 3;

std::vector<float> RADII_PILOT = {3.0f, 9.0f};
std::vector <float> RADII_PILOT_SACCADES = {4.5f, 6.0f, 7.5f,};


std::vector<float> RADII_VECTOR = {3.0f, 4.0f, 6.0f};
std::vector<float> DROPOFF_PERCENTAGES = {0.20f, 0.60f};

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

float ALPHA = 1.0f;
float BETA = 1.0f;

/*
Main
"Qual o ganho do raio dinâmico em comparação ao raio fixo nas mesmas condições?"

2 raios dinamicos + 2 raios fixos x 2 saccades x 8 repeticoes  = 64 
24–30 participantes;
curva

== Dinamico == 
R_min_agg = r_75% fixation ~ 3.75 ==> 4
R_min_conservative = 60% fixation ~ 5.75 ==> 6

== Fixo ==
R_agg = r_75% saccade ~ 5.4 ==> 5.5
R_conservative = r_60% saccade ~ 7.0

== Sacadas ==
Pequena  = [3, 5] dva
Grande  = [13, 17] dva

*/