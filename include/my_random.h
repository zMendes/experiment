#pragma once
#include <random>
#include <algorithm>
#include "experiment.h"

class MyRandom
{
public:
    static void Init(unsigned int seed = std::random_device{}())
    {
        engine() = std::mt19937(seed);
    }

    static float Float(float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(engine());
    }

    static int Int(int min, int max)
    {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(engine());
    }

    static ExperimentPhase RandomPhase(int init=0, int end=1)
    {
        std::uniform_int_distribution<int> dist(init, end);
        int phaseIndex = dist(engine());
        return static_cast<ExperimentPhase>(phaseIndex);
    }

    template <typename T>
    static void Shuffle(std::vector<T> &vec)
    {
        std::shuffle(vec.begin(), vec.end(), engine());
    }

private:
    static std::mt19937 &engine()
    {
        static std::mt19937 eng;
        return eng;
    }
};