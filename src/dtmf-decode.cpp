#include "decoder.hpp"
#include "wav.hpp"

#include <iostream>
#include <print>

int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::println(std::cerr, "Usage: {} <file.wav>", argv[0]);
        return 1;
    }

    const auto signal = wav::read(argv[1]);
    if (not signal) {
        std::println(std::cerr, "Cannot read file {}: {}", argv[1], signal.error());
        return 1;
    }

    std::println("{}", dtmf::decode(*signal));
    return 0;
}
