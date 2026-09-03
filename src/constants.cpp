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
Pilot

Como a detectabilidade de foveação varia em função do raio?

5 raios x 4 movimentos x 2 repeticoes  = 40
8-10 participantes (Tursun et al.)
fovdots

Atualizar pergunta: Qual é o clipe que apresenta foveação?

Criar a curva e identificar baseado no threshold de detectabilidade (75%)
Com isso, escolher 2 raios para o main

3 - Fixo (1) => 3 repeticoes ------------- 3
4.5  - sacada (4) => 3 repeticoes ---- |
6 - sacada (4) => 3 repeticoes ---------- 36 ======= 42
7.5 - sacada (4) => 3 repeticoeS ------\
9 - Fixo (1) => 3 Repeticoes ------------ 3

Main
O FoveaFlex é não-inferior à foveação de raio fixo em nitidez para os raios escolhidos?

2 raios x 2 dropoffs  x 3 saccades x 4 repeticoes  = 48 
24–30 participantes;
primary non-inferiority analysis;
mixed-effects logistic model;
per-saccade estimates even when the primary test aggregates them;
fragment/GPU-cost metrics;
*/