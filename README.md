# DTMF generator and decoder

Two command-line tools for working with DTMF, the tones a phone makes when you press its keys:

- `dtmf-gen` writes a sequence of keys to a WAV file
- `dtmf-decode` reads a WAV file and prints the keys it contains

Written in C++23 with no dependencies beyond the standard library. The tests use GoogleTest.

## Building

You need CMake 3.24 or newer and a compiler that supports `<print>`, such as GCC 14.

```sh
cmake -B build
cmake --build build
```

The first configuration downloads GoogleTest unless it is already installed. Add `-DBUILD_TESTING=OFF` to skip the tests.

## Usage

```console
$ ./build/dtmf-gen "123A*0#" keys.wav
Saved 11200 samples to keys.wav

$ ./build/dtmf-decode keys.wav
123A*0#
```

The available keys are `0`-`9`, `A`-`D`, `*` and `#`. Keep the quotes, since `*` and `#` have a special meaning in the shell.

To see how the decoder copes with a poor recording, add noise as the third argument:

```sh
./build/dtmf-gen "5551234" noisy.wav 0.2
```

The value is the standard deviation of the noise, where 1.0 is full scale. Expect errors above roughly 0.25.

### Supported files

`dtmf-decode` accepts 16-bit PCM, mono, 8000 Hz WAV files. Other recordings can be converted with FFmpeg:

```sh
ffmpeg -i input.mp3 -ac 1 -ar 8000 -c:a pcm_s16le output.wav
```

## How it works

Every key is a sum of two sine waves, one for its row and one for its column:

|            | 1209 Hz | 1336 Hz | 1477 Hz | 1633 Hz |
|------------|:-------:|:-------:|:-------:|:-------:|
| **697 Hz** |    1    |    2    |    3    |    A    |
| **770 Hz** |    4    |    5    |    6    |    B    |
| **852 Hz** |    7    |    8    |    9    |    C    |
| **941 Hz** |   `*`   |    0    |   `#`   |    D    |

The generator plays each key for 100 ms and follows it with 100 ms of silence.

The decoder cuts the signal into overlapping 26 ms blocks and uses the [Goertzel algorithm](https://en.wikipedia.org/wiki/Goertzel_algorithm) to measure the eight frequencies in each block. It recognizes a key when one row tone and one column tone are both present and together carry most of the block's energy.

A key has to appear in two consecutive blocks to count as pressed, and be missing from three to count as released. This keeps short glitches from adding or repeating keys.

## Limitations

- Tones and pauses should last at least 40 ms. With shorter pauses, repeated presses of the same key can merge into one.

## Tests

```sh
ctest --test-dir build --output-on-failure
```

## Project structure

```
include/   library headers
src/       library sources and the two command-line programs
tests/     GoogleTest suite
```
