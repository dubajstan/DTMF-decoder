#pragma once

#include <span>
#include <string>

namespace dtmf {

// Returns the keys pressed in the signal, one character per press.
// Expects mono samples in [-1, 1] at SAMPLE_RATE.
std::string decode(std::span<const float> samples);

}  // namespace dtmf
