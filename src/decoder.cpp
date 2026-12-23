#include "decoder.hpp"

#include "dtmf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>

namespace dtmf {
namespace {

constexpr std::size_t BLOCK_SIZE = 205;      // about 26 ms; separates neighbouring DTMF tones
constexpr std::size_t HOP = BLOCK_SIZE / 2;  // consecutive blocks overlap by half

constexpr int PRESS_BLOCKS = 2;    // matching blocks in a row that start a key press
constexpr int RELEASE_BLOCKS = 3;  // non-matching blocks in a row that end it

constexpr double MIN_POWER = 1e-4;      // mean power below this is silence (-40 dBFS)
constexpr double MIN_TONE_SHARE = 0.6;  // share of the energy the two tones must carry
constexpr double MAX_TWIST = 31.6;      // power ratio between the two tones (15 dB)

// Goertzel algorithm: squared magnitude of a single frequency in the block.
double tonePower(std::span<const float> block, double freq) {
    const double coeff = 2.0 * std::cos(2.0 * std::numbers::pi * freq / SAMPLE_RATE);

    double s1 = 0.0;
    double s2 = 0.0;
    for (float sample : block) {
        const double s0 = sample + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    return s1 * s1 + s2 * s2 - coeff * s1 * s2;
}

struct Tone {
    std::size_t index;
    double power;
};

Tone strongestTone(std::span<const float> block, const std::array<double, 4>& freqs) {
    Tone best{0, tonePower(block, freqs[0])};
    for (std::size_t i = 1; i < freqs.size(); i++) {
        const double power = tonePower(block, freqs[i]);
        if (power > best.power) best = {i, power};
    }
    return best;
}

// Returns the key sounding in the block, if there is one.
std::optional<char> detectKey(std::span<const float> block) {
    const auto size = static_cast<double>(block.size());

    double energy = 0.0;
    for (double sample : block) energy += sample * sample;
    if (energy / size < MIN_POWER) return std::nullopt;

    const Tone row = strongestTone(block, ROWS);
    const Tone col = strongestTone(block, COLS);

    // For a clean pair of tones the powers add up to energy * size / 2.
    const double share = (row.power + col.power) / (energy * size / 2.0);
    if (share < MIN_TONE_SHARE) return std::nullopt;

    // Reject a lone tone: a key needs both its row and its column.
    const auto [weaker, stronger] = std::minmax(row.power, col.power);
    if (stronger > weaker * MAX_TWIST) return std::nullopt;

    return KEYS[row.index * COLS.size() + col.index];
}

// Turns per-block detections into key presses, ignoring brief glitches and dropouts.
class KeyTracker {
public:
    // Returns the key if this block starts a new press.
    std::optional<char> update(std::optional<char> key) {
        hits_ = not key ? 0 : key == previous_ ? hits_ + 1 : 1;
        previous_ = key;

        if (held_ and key == held_) {
            misses_ = 0;
            return std::nullopt;
        }
        if (held_ and ++misses_ >= RELEASE_BLOCKS) held_.reset();
        if (hits_ < PRESS_BLOCKS) return std::nullopt;

        held_ = key;
        misses_ = 0;
        return key;
    }

private:
    std::optional<char> held_;
    std::optional<char> previous_;
    int hits_ = 0;
    int misses_ = 0;
};

}  // namespace

std::string decode(std::span<const float> samples) {
    std::string keys;
    KeyTracker tracker;

    for (std::size_t i = 0; i + BLOCK_SIZE <= samples.size(); i += HOP) {
        const auto detected = detectKey(samples.subspan(i, BLOCK_SIZE));
        if (const auto pressed = tracker.update(detected)) keys += *pressed;
    }
    return keys;
}

}  // namespace dtmf
