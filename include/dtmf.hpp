#pragma once

#include <array>
#include <cstdint>
#include <string_view>

// Definitions shared by the encoder and the decoder.
namespace dtmf {

inline constexpr std::uint32_t SAMPLE_RATE = 8000;

// Keypad in row-major order: KEYS[row * 4 + col] sounds ROWS[row] and COLS[col] together.
inline constexpr std::string_view KEYS = "123A456B789C*0#D";
inline constexpr std::array<double, 4> ROWS = {697, 770, 852, 941};
inline constexpr std::array<double, 4> COLS = {1209, 1336, 1477, 1633};

}  // namespace dtmf
