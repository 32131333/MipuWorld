#pragma once

#include <random>
#include <cstdint>
#include <string>
#include <sstream>
#include <limits>

struct Random {
    std::mt19937_64 gen;
    uint64_t used_seed=0;

    void recreate(uint64_t s) {
        used_seed = s;
        gen.seed(s);
    }

    std::uniform_real_distribution<double> d;
    Random(uint64_t s = 0) : d(0.0, 1.0) {
        static std::random_device rd;
        recreate(s > 0 ? s : (static_cast<uint64_t>(rd()) << 32) | rd());
    }
    Random(const std::string& state) : d(0.0, 1.0) {
        loadState(state);
    }

    void setSeed(uint64_t s) {
        recreate(s);
    }
    void genSeed() {
        // Получает сид аппаратным способом
        // или програмным, если среда не позволяет
        static std::random_device rd;
        recreate((static_cast<uint64_t>(rd()) << 32) | rd());
    }

    double random() {
        // Почему-то немогу инициализировать константов
        return d(gen);
    }

    double normal_random(double mean, double stddev) {
        std::normal_distribution<double> dn(mean, stddev);
        return dn(gen);
    }

    uint64_t range(uint64_t startin = 0, uint64_t endin = std::numeric_limits<uint64_t>::max()) {
        // По умолчанию в endin заложено максимальное значение uint64_t, если что
        std::uniform_int_distribution<uint64_t> di(startin, endin);
        return di(gen);
    }

    uint64_t random_raw() {
        return gen();
    }


    std::string saveState() const {
        std::stringstream ss;
        ss << gen; 
        return ss.str();
    }
    void loadState(const std::string& stateStr) {
        std::stringstream ss(stateStr);
        ss >> gen;
    }
};