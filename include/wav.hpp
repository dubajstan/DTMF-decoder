#pragma once

#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

// Reads and writes WAV files in the one format this project uses:
// 16-bit PCM, mono, at dtmf::SAMPLE_RATE. Assumes a little-endian host.
namespace wav {

// Returns samples in [-1, 1], or a description of what went wrong.
std::expected<std::vector<float>, std::string> read(const std::filesystem::path& path);

// Samples outside [-1, 1] are clipped. Returns false if the file could not be written.
bool write(const std::filesystem::path& path, std::span<const float> samples);

}  // namespace wav
