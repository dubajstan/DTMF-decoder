#include "encoder.hpp"

#include "dtmf.hpp"

#include <cmath>
#include <cstddef>
#include <numbers>

namespace dtmf {
namespace {

constexpr double AMPLITUDE = 0.8;
constexpr std::size_t TONE_SAMPLES = SAMPLE_RATE / 10;   // 100 ms
constexpr std::size_t PAUSE_SAMPLES = SAMPLE_RATE / 10;  // 100 ms

void appendTone(std::vector<float>& signal, double low, double high) {
    constexpr double TAU = 2.0 * std::numbers::pi;

    for (std::size_t i = 0; i < TONE_SAMPLES; i++) {
        const double t = static_cast<double>(i) / SAMPLE_RATE;
        const double value = 0.5 * (std::sin(TAU * low * t) + std::sin(TAU * high * t));
        signal.push_back(static_cast<float>(AMPLITUDE * value));
    }
}

}  // namespace

std::expected<std::vector<float>, char> encode(std::string_view keys) {
    std::vector<float> signal;
    signal.reserve(keys.size() * (TONE_SAMPLES + PAUSE_SAMPLES));

    for (char key : keys) {
        if (key >= 'a' and key <= 'd') key -= 'a' - 'A';

        const auto pos = KEYS.find(key);
        if (pos == std::string_view::npos) return std::unexpected(key);

        appendTone(signal, ROWS[pos / COLS.size()], COLS[pos % COLS.size()]);
        signal.insert(signal.end(), PAUSE_SAMPLES, 0.0f);
    }
    return signal;
}

void addNoise(std::vector<float>& signal, float level, std::mt19937& rng) {
    if (level <= 0.0f) return;

    std::normal_distribution<float> noise(0.0f, level);
    for (float& sample : signal) sample += noise(rng);
}

}  // namespace dtmf
