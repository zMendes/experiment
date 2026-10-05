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

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

//----------EXPERIMENT DEFINITIONS----------
unsigned int N_REPETITIONS_CLIP = 1;

//pilot
std::vector<float> RADII_PILOT = {3.5, 9.0f};
std::vector <float> RADII_PILOT_SACCADES = {4.5f, 6.0f, 7.5f,};

//Main
std::vector<std::pair<float, float>> RADII_FOVEAFLEX = {{3.5f, 7.0f}, {5.5f, 9.0f}};
std::vector<float> RADII_FIXED = {7.0f, 9.0f};

float ALPHA = 1.0f;
float BETA = 1.0f;




/*
Main
"Qual o ganho do raio dinâmico em comparação ao raio fixo nas mesmas condições?"

2 raios dinamicos + 2 raios fixos x 2 saccades x 8 repeticoes  = 64
24–30 participantes;
curva

Perfil	         Dinâmico	    Fixo equivalente
Agressivo	    3,75°–7,0°	        7,0°
Conservador	    5,45°–9,0°	        9,0°

3,75° = fixation \(r_{75}\).
5,45° = saccade \(r_{75}\).
7,0° = fixation ~ r_55
9,0° = fixation ~ better

== Sacadas ==
Pequena  = [3, 5] dva
Grande  = [13, 17] dva

*/