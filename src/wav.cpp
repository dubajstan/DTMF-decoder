#include "wav.hpp"

#include "dtmf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <fstream>
#include <limits>
#include <string_view>

namespace wav {
namespace {

constexpr std::uint16_t FORMAT_PCM = 1;
constexpr std::uint16_t CHANNELS = 1;
constexpr std::uint16_t BITS_PER_SAMPLE = 16;
constexpr std::uint16_t BLOCK_ALIGN = CHANNELS * BITS_PER_SAMPLE / 8;
constexpr float SAMPLE_MAX = std::numeric_limits<std::int16_t>::max();

using Tag = std::array<char, 4>;

struct Format {
    std::uint16_t code;
    std::uint16_t channels;
    std::uint32_t sample_rate;
    std::uint32_t byte_rate;
    std::uint16_t block_align;
    std::uint16_t bits_per_sample;
};

constexpr Format SUPPORTED = {
    .code = FORMAT_PCM,
    .channels = CHANNELS,
    .sample_rate = dtmf::SAMPLE_RATE,
    .byte_rate = dtmf::SAMPLE_RATE * BLOCK_ALIGN,
    .block_align = BLOCK_ALIGN,
    .bits_per_sample = BITS_PER_SAMPLE,
};

template <typename T>
bool readValue(std::istream& in, T& value) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&value), sizeof(value)));
}

template <typename T>
void writeValue(std::ostream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

bool matches(const Tag& tag, std::string_view name) {
    return std::string_view(tag.data(), tag.size()) == name;
}

bool isSupported(const Format& format) {
    return format.code == SUPPORTED.code and format.channels == SUPPORTED.channels
        and format.sample_rate == SUPPORTED.sample_rate
        and format.bits_per_sample == SUPPORTED.bits_per_sample;
}

std::vector<float> readSamples(std::istream& in, std::uint32_t data_size) {
    std::vector<float> samples;
    std::int16_t value = 0;
    // The declared size may exceed the file, so stop at whichever ends first.
    for (std::uint32_t i = 0; i < data_size / sizeof(value) and readValue(in, value); i++) {
        samples.push_back(value / SAMPLE_MAX);
    }
    return samples;
}

std::int16_t toInt16(float sample) {
    return static_cast<std::int16_t>(std::lround(std::clamp(sample, -1.0f, 1.0f) * SAMPLE_MAX));
}

}  // namespace

std::expected<std::vector<float>, std::string> read(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (not in) return std::unexpected("cannot open file");

    Tag riff{};
    Tag wave{};
    std::uint32_t size = 0;
    if (not readValue(in, riff) or not readValue(in, size) or not readValue(in, wave)
        or not matches(riff, "RIFF") or not matches(wave, "WAVE")) {
        return std::unexpected("not a WAV file");
    }

    bool has_format = false;
    Tag tag{};
    while (readValue(in, tag) and readValue(in, size)) {
        std::uint32_t consumed = 0;

        if (matches(tag, "data")) {
            if (not has_format) return std::unexpected("missing fmt chunk");
            auto samples = readSamples(in, size);
            if (samples.empty()) return std::unexpected("no samples");
            return samples;
        }
        if (matches(tag, "fmt ")) {
            Format format{};
            if (size < sizeof(format) or not readValue(in, format)) {
                return std::unexpected("invalid fmt chunk");
            }
            if (not isSupported(format)) {
                return std::unexpected(std::format(
                    "unsupported format (code {}, {} channel(s), {} bit, {} Hz), "
                    "expected PCM (code {}), mono, {} bit, {} Hz",
                    format.code, format.channels, format.bits_per_sample, format.sample_rate,
                    SUPPORTED.code, SUPPORTED.bits_per_sample, SUPPORTED.sample_rate));
            }
            has_format = true;
            consumed = sizeof(format);
        }

        // Skip the rest of the chunk; chunks are padded to an even length.
        in.seekg(static_cast<std::streamoff>(size - consumed) + size % 2, std::ios::cur);
    }
    return std::unexpected("missing data chunk");
}

bool write(const std::filesystem::path& path, std::span<const float> samples) {
    std::ofstream out(path, std::ios::binary);
    if (not out) return false;

    const auto data_size = static_cast<std::uint32_t>(samples.size() * BLOCK_ALIGN);

    out.write("RIFF", 4);
    writeValue<std::uint32_t>(out, 36 + data_size);
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    writeValue<std::uint32_t>(out, sizeof(SUPPORTED));
    writeValue(out, SUPPORTED);

    out.write("data", 4);
    writeValue(out, data_size);
    for (float sample : samples) writeValue(out, toInt16(sample));

    out.flush();
    return not out.fail();
}

}  // namespace wav
