#include "decoder.hpp"
#include "dtmf.hpp"
#include "encoder.hpp"
#include "wav.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace {

std::vector<float> sine(double freq, std::size_t count) {
    std::vector<float> samples(count);
    for (std::size_t i = 0; i < count; i++) {
        const double t = static_cast<double>(i) / dtmf::SAMPLE_RATE;
        samples[i] = static_cast<float>(0.4 * std::sin(2.0 * std::numbers::pi * freq * t));
    }
    return samples;
}

// Encoder

TEST(Encoder, ReportsUnknownKey) {
    const auto signal = dtmf::encode("12x4");
    ASSERT_FALSE(signal.has_value());
    EXPECT_EQ(signal.error(), 'x');
}

TEST(Encoder, AcceptsLowercaseKeys) {
    const auto signal = dtmf::encode("abcd");
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(dtmf::decode(*signal), "ABCD");
}

// Decoder

class RoundTrip : public testing::TestWithParam<std::string_view> {};

TEST_P(RoundTrip, DecodesEncodedKeys) {
    const auto signal = dtmf::encode(GetParam());
    ASSERT_TRUE(signal.has_value());
    EXPECT_EQ(dtmf::decode(*signal), GetParam());
}

INSTANTIATE_TEST_SUITE_P(Decoder, RoundTrip, testing::Values(dtmf::KEYS, "1155", "0000"));

class Noise : public testing::TestWithParam<float> {};

TEST_P(Noise, DoesNotAffectDecoding) {
    auto signal = dtmf::encode(dtmf::KEYS);
    ASSERT_TRUE(signal.has_value());

    std::mt19937 rng(1234);  // fixed seed keeps the test repeatable
    dtmf::addNoise(*signal, GetParam(), rng);
    EXPECT_EQ(dtmf::decode(*signal), dtmf::KEYS);
}

INSTANTIATE_TEST_SUITE_P(Decoder, Noise, testing::Values(0.05f, 0.1f, 0.2f));

TEST(Decoder, FindsNoKeysInEmptySignal) {
    EXPECT_EQ(dtmf::decode({}), "");
}

TEST(Decoder, FindsNoKeysInSilence) {
    EXPECT_EQ(dtmf::decode(std::vector<float>(dtmf::SAMPLE_RATE)), "");
}

TEST(Decoder, IgnoresSingleTones) {
    for (int freq = 600; freq < 1750; freq += 10) {
        EXPECT_EQ(dtmf::decode(sine(freq, 2050)), "") << "at " << freq << " Hz";
    }
}

// 40 ms tones separated by 40 ms gaps, at different offsets from the block grid.
TEST(Decoder, SeparatesShortRepeatedTones) {
    constexpr std::size_t LENGTH = dtmf::SAMPLE_RATE * 40 / 1000;
    const auto low = sine(dtmf::ROWS[0], LENGTH);
    const auto high = sine(dtmf::COLS[0], LENGTH);

    for (std::size_t offset = 0; offset < 205; offset += 5) {
        std::vector<float> signal(offset);
        for (int press = 0; press < 2; press++) {
            for (std::size_t i = 0; i < LENGTH; i++) signal.push_back(low[i] + high[i]);
            signal.insert(signal.end(), LENGTH, 0.0f);
        }
        EXPECT_EQ(dtmf::decode(signal), "11") << "at offset " << offset;
    }
}

// WAV files

class Wav : public testing::Test {
protected:
    // Each test runs in its own process under CTest, so the file name must be unique.
    void SetUp() override {
        const std::string name = testing::UnitTest::GetInstance()->current_test_info()->name();
        path_ = std::filesystem::path(testing::TempDir()) / ("dtmf-" + name + ".wav");
        std::filesystem::remove(path_);
    }

    void TearDown() override { std::filesystem::remove(path_); }

    std::filesystem::path path_;
};

TEST_F(Wav, KeepsSignal) {
    const auto signal = dtmf::encode("159");
    ASSERT_TRUE(signal.has_value());
    ASSERT_TRUE(wav::write(path_, *signal));

    const auto loaded = wav::read(path_);
    ASSERT_TRUE(loaded.has_value()) << loaded.error();
    EXPECT_EQ(loaded->size(), signal->size());
    EXPECT_EQ(dtmf::decode(*loaded), "159");
}

TEST_F(Wav, RejectsOtherFiles) {
    std::ofstream(path_) << "this is not audio";

    const auto loaded = wav::read(path_);
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), "not a WAV file");
}

TEST_F(Wav, RejectsMissingFile) {
    const auto loaded = wav::read(path_);
    ASSERT_FALSE(loaded.has_value());
    EXPECT_EQ(loaded.error(), "cannot open file");
}

}  // namespace
