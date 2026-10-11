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

unsigned int FOV_MEDIUM_QUALITY = 2;
unsigned int FOV_LOW_QUALITY = 4;

//----------EXPERIMENT DEFINITIONS----------
unsigned int N_REPETITIONS_CLIP = 8;

//pilot
std::vector<float> RADII_PILOT = {3.5, 9.0f};
std::vector <float> RADII_PILOT_SACCADES = {4.5f, 6.0f, 7.5f,};

//Main
std::vector<std::pair<float, float>> RADII_FOVEAFLEX = {{3.5f, 7.5f}};
std::vector<float> RADII_FIXED = {3.5, 5.5f, 7.5f};

float ALPHA = 1.0f;
float BETA = 1.0f;




/*
Main
Como o trade-off entre custo e detectabilidade do raio dinamico se compara ao
de raios fixos na mesma faixa?

- Onde o custo médio do raio dinamico se posiciona em relação aos raios fixos?
- Para seu custo observado, o raio dinamico é menos detectável que a referência fixa?

Bonus: Isso muda entre sacadas pequenas e grandes?

1  dinamicos + 3 raios fixos x 2 saccades x 8 repeticoes  = 64
24–30 participantes;

Dinâmico: [3.5, 7.5] dva
Fixo: [3.5, 5.5, 7.5] dva

3,45° = fixation ~ r_75
7,5° = fixation ~ r50

== Sacadas ==
Pequena  = [2, 5] dva
Grande  = [10, 15] dva
*/