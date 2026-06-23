#include "gaze_predictor.h"
#include <stdexcept>
#include <cmath>

GazePredictor::GazePredictor(const std::string& model_path)
    : env(ORT_LOGGING_LEVEL_WARNING, "saccade_predictor"),
      session_options(),
      session(nullptr),
      memory_info(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)),
      input_shape{1, 10, 2}
{
    session_options.SetIntraOpNumThreads(1);
    try {
        #ifdef _WIN32
        std::wstring wpath(model_path.begin(), model_path.end());
        session = Ort::Session(env, wpath.c_str(), session_options);
        #else
        session = Ort::Session(env, model_path.c_str(), session_options);
        #endif
        input_names[0] = "input";
        output_names[0] = "output";
    }
    catch (const std::exception& e) {
        throw std::runtime_error("Failed to load ONNX model: " + std::string(e.what()));
    }
}

glm::vec2 GazePredictor::predict(const std::deque<glm::vec2> &history)
{

    if (history.size() != 10)
        throw std::runtime_error("History must contain exactly 10 gaze points");

    const glm::vec2 origin = history.front();

    std::vector<float> input_tensor_values;
    for (const auto &pt : history)
    {
        input_tensor_values.push_back(pt[0] - origin[0]);
        input_tensor_values.push_back(pt[1] - origin[1]);
    }

    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        memory_info,
        input_tensor_values.data(),
        input_tensor_values.size(),
        input_shape.data(),
        input_shape.size()
    );

    auto output_tensors = session.Run(
        Ort::RunOptions{nullptr},
        input_names,
        &input_tensor,
        1,
        output_names,
        1
    );

    float* output = output_tensors.front().GetTensorMutableData<float>();
    glm::vec2 pred_rel(output[0], output[1]);

    return origin + pred_rel;
}
