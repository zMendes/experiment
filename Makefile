# Compiler and flags
CXX = g++
CXXFLAGS = -Wall -Iinclude -Iexternal/include/

# Source files
INCLUDE_PUPIL = 0

SRCS = $(wildcard src/*.cpp) external/glad.c external/stb_image.cpp
ifeq ($(INCLUDE_PUPIL),0)
SRCS := $(filter-out src/pupil.cpp,$(SRCS))
else
LIBS += -lonnxruntime -lmpi -lzmq
endif

# Output executable
ifeq ($(OS),Windows_NT)
OUT = build/experiment.exe
LIBS = -lglfw3 -lassimp -lfreetype -lopengl32 -lgdi32
CXXFLAGS += -I/ucrt64/include/freetype2
LIBS += -Lexternal/lib/onnxruntime -l:onnxruntime.lib
else
OUT = build/experiment
CXXFLAGS += -I/usr/include/freetype2
LIBS = -lglfw -lassimp -lonnxruntime -lfreetype -lGL -ldl -lpthread
endif

# Rules
all: $(OUT)

$(OUT): $(SRCS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRCS) $(LIBS) -o $(OUT)

clean:
	rm -f $(OUT)