// gaze_predictor.h
#pragma once

#include <vector>
#include <string>
#include <onnxruntime/onnxruntime_cxx_api.h>
#include <deque>
#include <glm/glm.hpp>

class GazePredictor
{
public:
    GazePredictor(const std::string &model_path);
    glm::vec2 predict(const std::deque<glm::vec2> &history);

private:
    Ort::Env env;
    Ort::SessionOptions session_options;
    Ort::Session session;
    Ort::MemoryInfo memory_info;

    std::array<int64_t, 3> input_shape;
    const char *input_names[1];
    const char *output_names[1];
};
