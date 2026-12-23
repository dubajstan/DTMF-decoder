#include "encoder.hpp"
#include "wav.hpp"

#include <charconv>
#include <cmath>
#include <iostream>
#include <optional>
#include <print>
#include <random>
#include <string_view>
#include <system_error>

namespace {

std::optional<float> parseNoise(std::string_view text) {
    float value = 0.0f;
    const char* const last = text.data() + text.size();
    const auto [end, error] = std::from_chars(text.data(), last, value);
    if (error != std::errc{} or end != last) return std::nullopt;
    if (not std::isfinite(value) or value < 0.0f) return std::nullopt;
    return value;
}

}  // namespace

int main(int argc, const char* argv[]) {
    if (argc != 3 and argc != 4) {
        std::println(std::cerr, "Usage: {} <keys> <file.wav> [noise]", argv[0]);
        return 1;
    }

    const auto noise = argc == 4 ? parseNoise(argv[3]) : 0.0f;
    if (not noise) {
        std::println(std::cerr, "Invalid noise level: '{}'", argv[3]);
        return 1;
    }

    auto signal = dtmf::encode(argv[1]);
    if (not signal) {
        std::println(std::cerr, "Unknown key: '{}'", signal.error());
        return 1;
    }

    std::mt19937 rng(std::random_device{}());
    dtmf::addNoise(*signal, *noise, rng);

    if (not wav::write(argv[2], *signal)) {
        std::println(std::cerr, "Cannot save file {}", argv[2]);
        return 1;
    }
    std::println("Saved {} samples to {}", signal->size(), argv[2]);
    return 0;
}
