#pragma once

#include <expected>
#include <random>
#include <string_view>
#include <vector>

namespace dtmf {

// Synthesizes the key sequence, with a pause after every tone. Samples are in [-1, 1].
// Lowercase a-d are accepted. On failure returns the first unknown key.
std::expected<std::vector<float>, char> encode(std::string_view keys);

// Adds Gaussian noise; `level` is its standard deviation relative to full scale.
void addNoise(std::vector<float>& signal, float level, std::mt19937& rng);

}  // namespace dtmf
