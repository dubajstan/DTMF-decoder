#include <print>
#include <iostream>
#include <vector>
#include <string_view>
#include <optional>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <algorithm>
#include <array>
#include <cstdint>
#include <numbers>
#include <utility>
#include <cstddef>
#include <random>
#include <charconv>
#include <system_error> 


namespace fs = std::filesystem;


constexpr std::uint32_t SAMPLE_RATE = 8000;
constexpr double AMPLITUDE = 0.8;
constexpr std::uint16_t CHANNELS = 1;
constexpr std::uint16_t BITS_PER_SAMPLE = 16;


// na podstawie klawisza generuje odpowiednie czestotliwosci i je zwraca
std::optional<std::pair<double, double>> keyToFreqs(char key) {
    constexpr std::string_view KEYS = "123A456B789C*0#D";
    constexpr std::array<int, 4> ROWS = {697, 770, 852, 941};
    constexpr std::array<int, 4> COLS = {1209, 1336, 1477, 1633};

    const auto pos = KEYS.find(key);
    if (pos == std::string_view::npos) return std::nullopt;

    return std::make_pair(ROWS[pos / 4], COLS[pos % 4]);
}


// na podstawie otrzymanych czestotliwosci zamienia je w znormalizowana sume sinusow dla danego czasu t
double dtmfValue(double low, double high, double t) {
    constexpr double TAU = 2.0 * std::numbers::pi;
    return 0.5 * (std::sin(TAU * low * t) + std::sin(TAU * high * t));
}


// zwraca ciag floatow dla danego key trwajacy seconds
std::vector<float> generateKey(char key, double seconds = 0.1) {
    const auto freqs = keyToFreqs(key);
    if (not freqs) return {};
    const auto [low, high] = *freqs;

    std::vector<float> samples(static_cast<std::size_t>(seconds * SAMPLE_RATE));
    for (std::size_t i = 0; i < samples.size(); i++) {
        const double t = static_cast<double>(i) / SAMPLE_RATE;
        samples[i] = static_cast<float>(AMPLITUDE * dtmfValue(low, high, t));
    }
    return samples;
}

std::optional<float> parseNoise(std::string_view text) {
    float value = 0.0f;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} or end != text.data() + text.size()) return std::nullopt;
    if (not std::isfinite(value) or value < 0.0f) return std::nullopt;
    return value;
}

void addNoise(std::vector<float>& signal, float level) {
    if (level <= 0.0f) return;

    std::mt19937 rng(std::random_device{}());
    std::normal_distribution<float> noise(0.0f, level);
    for (float& sample : signal) {
        sample += noise(rng);
    }
}

// zapisuje bity do pliku
template<typename T>
void writeValue(std::ostream& out, T value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

// konwertuje float z [-1.0, 1.0] do int16
std::int16_t toInt16(float sample) {
    sample = std::clamp(sample, -1.0f, 1.0f);
    return static_cast<std::int16_t>(std::lround(sample * std::numeric_limits<std::int16_t>::max()));
}


// zapisuje ciag floatow do pliku formatu wav, zwraca czy sie udalo
bool writeWav(const fs::path& filepath, const std::vector<float>& signal) {
    std::ofstream out(filepath, std::ios::binary);
    if (not out) return false;

    constexpr std::uint16_t block_align = CHANNELS * BITS_PER_SAMPLE / 8;
    const auto data_size = static_cast<std::uint32_t>(signal.size() * block_align);

    out.write("RIFF", 4);
    writeValue<std::uint32_t>(out, 36 + data_size);
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    writeValue<std::uint32_t>(out, 16);
    writeValue<std::uint16_t>(out, 1);
    writeValue<std::uint16_t>(out, CHANNELS);
    writeValue<std::uint32_t>(out, SAMPLE_RATE);
    writeValue<std::uint32_t>(out, SAMPLE_RATE * block_align);
    writeValue<std::uint16_t>(out, block_align);
    writeValue<std::uint16_t>(out, BITS_PER_SAMPLE);

    out.write("data", 4);
    writeValue<std::uint32_t>(out, data_size);
    for (float sample : signal) {
        writeValue<std::int16_t>(out, toInt16(sample));
    }
    out.flush();
    return not out.fail();
}


// dtmf-generator 1234
int main(int argc, const char* argv[]) {
    if (argc != 3 && argc != 4) {
        std::println(std::cerr, "Usage: {} <keys> <file.wav> [noise]", argv[0]);
        return 1;
    }
 
    float noise = 0.0f;
    if (argc == 4) {
        const auto parsed = parseNoise(argv[3]);
        if (not parsed) {
            std::println(std::cerr, "Invalid noise level: '{}'", argv[3]);
            return 1;
        }
        noise = *parsed;
    }

    // parsing
    const std::string_view keys = argv[1];
    constexpr std::size_t TONE  = static_cast<std::size_t>(0.1 * SAMPLE_RATE);
    constexpr std::size_t PAUSE = static_cast<std::size_t>(0.1 * SAMPLE_RATE);

    std::vector<float> signal;
    signal.reserve(keys.size() * (TONE + PAUSE));

    for (char key : keys) {
        if (key >= 'a' && key <= 'd') key -= 'a' - 'A';
        const auto tone = generateKey(key);
        if (tone.empty()) {
            std::println(std::cerr, "Unknown key: '{}'", key);
            return 1;
        }
        signal.insert(signal.end(), tone.begin(), tone.end());
        signal.insert(signal.end(), PAUSE, 0.0f);
    }
    addNoise(signal, noise);

    const fs::path filepath = argv[2];

    if (not writeWav(filepath, signal)) {
        std::println(std::cerr, "Cannot save file {}", filepath.string());
        return 1;
    }
    std::println("Saved {} samples to {}", signal.size(), filepath.string());
    return 0;
}
