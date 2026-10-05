// constants.h
#ifndef CONSTANTS_H
#define CONSTANTS_H
#include <vector>
#include <string>

extern const unsigned int SCR_WIDTH;
extern const unsigned int SCR_HEIGHT;
extern const unsigned int SAMPLING_RATE;

extern unsigned int CONTENT_WIDTH;
extern unsigned int CONTENT_HEIGHT;

extern const std::string FONT_PATH;
extern const std::string FOVDOTS_PATH;
extern const float DIST_MM;
extern const float SCR_WIDTH_MM;
extern const float SCR_HEIGHT_MM;
extern const unsigned int TEXTURE_WIDTH;
extern const unsigned int TEXTURE_HEIGHT;

extern const float DIAGONAL_IN_INCHES;
extern const float diag_px;
extern const float diag_mm;

extern float ASPECT_RATIO;
extern float near;
extern float far;

extern std::vector<float> RADII_PILOT;
extern std::vector<float> RADII_PILOT_SACCADES;

extern std::vector<std::pair<float, float>> RADII_FOVEAFLEX;
extern std::vector<float> RADII_FIXED;
extern unsigned int N_REPETITIONS_CLIP;
extern unsigned int FOV_MEDIUM_QUALITY;
extern unsigned int FOV_LOW_QUALITY;

extern float ALPHA;
extern float BETA;
#endif // CONSTANTS_H
