#include <print>
#include <iostream>
#include <vector>
#include <string_view>
#include <optional>
#include <cmath>


constexpr double SAMPLE_RATE = 8000.0;
constexpr double AMPLITUDE = 0.8;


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
        samples[i] = static_cast<float>(AMPLITUDE * dtmfValue(low, high, i / SAMPLE_RATE));
    }
    return samples;
}


// dtmf-generator 1234
int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::println(std::cerr, "Cannot parse arguments, given {}, but wanted 2", argc);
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
            std::println(std::cerr, "Nieznany klawisz: '{}'", key);
            return 1;
        }
        signal.insert(signal.end(), tone.begin(), tone.end());
        signal.insert(signal.end(), PAUSE, 0.0f);
    }

    for (float sample : signal) {
        std::println("{}", sample);
    }
    std::println(std::cerr, "Wygenerowano {} próbek ({} s)", signal.size(), signal.size() / SAMPLE_RATE);
}