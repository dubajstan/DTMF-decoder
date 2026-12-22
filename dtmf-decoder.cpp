#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <vector>
#include <iostream>
#include <print>
#include <cmath>
#include <span>
#include <numbers>
#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>


namespace fs = std::filesystem;

constexpr std::uint32_t SAMPLE_RATE = 8000;
constexpr double AMPLITUDE = 0.8;
constexpr std::uint16_t CHANNELS = 1;
constexpr std::uint16_t BITS_PER_SAMPLE = 16;
constexpr std::size_t BLOCK_SIZE = 205;


double goertzel(std::span<const float> block, double freq) {
    const double omega = 2.0 * std::numbers::pi * freq / SAMPLE_RATE;
    const double coeff = 2.0 * std::cos(omega);

    double s1 = 0.0;
    double s2 = 0.0;
    for (float sample : block) {
        const double s0 = sample + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return s1 * s1 + s2 * s2 - coeff * s1 * s2;
}


std::optional<char> detectKey(std::span<const float> block) {
    constexpr std::string_view KEYS = "123A456B789C*0#D";
    constexpr std::array<double, 4> ROWS = {697, 770, 852, 941};
    constexpr std::array<double, 4> COLS = {1209, 1336, 1477, 1633};

    double energy = 0.0;
    for (double sample : block) {
        energy += sample * sample;
    }
    
    if (energy / block.size() < 1e-4) {
        return std::nullopt;
    }

    std::array<double, 4> rows{};
    std::array<double, 4> cols{};
    for (std::size_t i = 0; i < 4; i++) {
        rows[i] = goertzel(block, ROWS[i]);
        cols[i] = goertzel(block, COLS[i]);
    }
    const auto row = std::ranges::max_element(rows) - rows.begin();
    const auto col = std::ranges::max_element(cols) - cols.begin();

    const double share = (rows[row] + cols[col]) / (energy * block.size() / 2.0);
    if (share < 0.6) return std::nullopt;

    return KEYS[row * 4 + col];
}


// wczytuje probki z pliku wav (mono, 16 bitow, naglowek 44 bajty)
std::optional<std::vector<float>> readWav(const fs::path& filepath) {
    constexpr float MAX = std::numeric_limits<std::int16_t>::max();

    std::ifstream in(filepath, std::ios::binary);
    if (not in) return std::nullopt;
    in.seekg(44); // skip header

    std::vector<float> signal;
    std::int16_t value;
    while (in.read(reinterpret_cast<char*>(&value), sizeof(value))) {
        signal.push_back(value / MAX);
    }
    if (signal.empty()) return std::nullopt;
    return signal;
}



int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::println(std::cerr, "Usage: {} <file.wav>", argv[0]);
        return 1;
    }

    const auto signal = readWav(argv[1]);
    if (not signal) {
        std::println(std::cerr, "Cannot read file {}", argv[1]);
        return 1;
    }

    const std::span<const float> samples(*signal);
    for (std::size_t i = 0; i + BLOCK_SIZE <= samples.size(); i += BLOCK_SIZE) {
        const auto key = detectKey(samples.subspan(i, BLOCK_SIZE));
        std::print("{}", key.value_or('.'));
    }
    std::println("");
}
