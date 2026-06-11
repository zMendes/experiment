# FovDots

FovDots is an OpenGL-based experimental framework for evaluating dynamic foveated rendering techniques during visual search and saccadic eye movements.

The project supports:

* Fixed foveated rendering
* FoveaFlex adaptive foveated rendering
* Eye-gaze prediction using ONNX Runtime
* Trial generation and experiment logging
* CSV result export
* Real-time OpenGL rendering

---

# Requirements

## Hardware

* Desktop PC
* OpenGL 3.3+ compatible GPU
* Display with known resolution
* Eye tracker (optional)

## Software

The project depends on:

* OpenGL
* GLFW
* GLAD
* GLM
* Assimp
* FreeType
* ONNX Runtime
* ZMQ (For Pupil connection)
* msgpack (For Pupil connection)

The required headers and libraries must be available to the compiler and linker.

### Tested Environments

Linux:

* GCC

Windows:

* MSYS2 UCRT64
* GCC

---

# Project Structure

```text
.
├── build/
├── content/
├── external/
│   ├── include/
│   └── lib/
├── gaze_models/
│   └── predictor.onnx
├── include/
├── shaders/
├── src/
├── results/
└── Makefile
```

---

# External Assets

## FovDots Dataset

Download the dataset:

https://www.repository.cam.ac.uk/items/946f4ec7-ce9e-45fa-bf2d-ae298d5daa06

Update the dataset path in:

```cpp
src/constants.cpp
```

Example:

```cpp
const std::string FOVDOTS_PATH = "/path/to/FovDots/";
```

---

## Gaze Prediction Model

A valid gaze prediction model exported to ONNX format is required.

The model receives the last 10 gaze samples (in degrees of visual angle) and predicts the next gaze position.

Place the model in:

```text
gaze_models/
└── predictor.onnx
```

Default path:

```cpp
gaze_models/predictor.onnx
```

---

# ONNX Runtime

The ONNX Runtime headers, import library, and runtime library must originate from the same ONNX Runtime release.

## Linux

Expected structure:

```text
external/
├── include/
│   └── onnxruntime/
└── lib/
    └── libonnxruntime.so
```

## Windows

Expected structure:

```text
external/
├── include/
│   └── onnxruntime/
└── lib/
    └── onnxruntime/
        ├── onnxruntime.lib
        └── onnxruntime.dll
```

The runtime DLL must be available at execution time. The simplest solution is to place:

```text
onnxruntime.dll
```

next to:

```text
build/experiment.exe
```

---

# Configuration

The main experiment parameters are defined in:

```cpp
src/constants.cpp
```

Important parameters include:

| Parameter             | Description                                  |
| --------------------- | -------------------------------------------- |
| FOVDOTS_PATH          | Dataset location                             |
| FONT_PATH             | Font location                                |
| SCREEN_WIDTH          | Screen width                                 |
| SCREEN_HEIGHT         | Screen height                                |
| ALPHA                 | FoveaFlex proportional gain                  |
| BETA                  | FoveaFlex derivative gain                    |
| MAX_RADIUS            | Maximum foveation radius                     |
| MIN_RADIUS_PERCENTAGE | Minimum allowed radius percentage            |
| GAZE_HISTORY_SIZE     | Number of gaze samples used by the predictor |

Review and adjust these values before running experiments.

---

# Fonts

A valid TrueType font is required.

Example:

```cpp
const std::string FONT_PATH = "assets/fonts/LiberationMono-Bold.ttf";
```

The font path can be configured in:

```cpp
src/constants.cpp
```

---

# Building

## Linux

Build:

```bash
make
```

Executable:

```text
build/experiment
```

Run:

```bash
./build/experiment 0
```

---

## Windows

Open an MSYS2 UCRT64 terminal.

Build:

```bash
make
```

Executable:

```text
build/experiment.exe
```

Run:

```bash
./build/experiment.exe 0
```

---

# Experiment Output

Results are exported as CSV files containing:

* Trial ID
* Radius
* Minimum radius percentage
* Technique (FIXED or FOVEAFLEX)
* User responses
* Timing information

Output files are stored in:

```text
results/
```