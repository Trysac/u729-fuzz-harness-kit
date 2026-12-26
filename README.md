# fuzz-harness-kit

Building blocks for libFuzzer in C++20: a typed input reader, harness templates, seed corpus and dictionary tools, and a replay driver that runs saved inputs without libFuzzer.

## Installation

The package is not published yet. Build from the repository:

```bash
git clone https://github.com/Trysac/u729-fuzz-harness-kit
cd u729-fuzz-harness-kit
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Usage

```cpp
#include <cstdint>
#include <iostream>
#include <string_view>
#include "fuzzkit/reader.hpp"

int main() {
  const char input[] = {1, 2};
  fuzzkit::Reader reader(std::string_view(input, 2));
  std::cout << reader.read<std::uint16_t>() << '\n'; // 513
}
```

The example prints 513 (0x0201) for the bytes 0x01, 0x02.

### Components

- **Reader**: bounded, little-endian reads from an input buffer.
- **round_trip**: calls a failure handler when encode/decode changes a value.
- **Dictionary**: writes and parses the quoted token lines of a libFuzzer dictionary.
- **Corpus**: hashes files with FNV-1a and deduplicates a directory by hash.
- **Replay driver**: runs a callback over files and directories without libFuzzer.
- **Harness templates**: parser, round-trip, and comparison wrappers that return callbacks for the replay driver.

## Public API

- `fuzzkit::Reader` constructs from `std::span<const std::byte>` or `std::string_view`. `read<T>()` returns a little-endian value; if fewer than `sizeof(T)` bytes remain it returns 0, sets `exhausted()`, and does not advance. `read_bytes(max)` and `read_string(max)` return at most `max` bytes and at most the available bytes; an empty result at the end sets `exhausted()`. `pick(container)` chooses an element using remaining input and throws `std::invalid_argument("cannot pick from an empty container")` for an empty container. `remaining()` and `exhausted()` report state.
- `fuzzkit::round_trip(input, encode, decode, on_failure)` calls `on_failure` with `round trip mismatch` when the decoded value differs from `input`; it does not call the handler on success.
- `fuzzkit::encode_token`, `fuzzkit::decode_line`, and `fuzzkit::parse_dictionary` handle dictionary lines. `encode_token` always returns a quoted string: printable ASCII (32..126) as it is, quote and backslash after a backslash, any other byte as uppercase `\xHH`. `decode_line` accepts a quoted token with those escapes, after an optional `name=` that it ignores; anything else, a line without quotes included, throws `fuzzkit::DictionaryError` with the zero-based `line_number()`. `parse_dictionary` skips blank lines and lines that start with `#`, but counts them for line numbers.
- `fuzzkit::hash_bytes` returns a 16-character lowercase hexadecimal FNV-1a 64-bit hash. `hash_file` reads the whole file and throws `std::runtime_error("cannot open file for hashing: ...")` if it cannot open. `deduplicate(directory)` renames each immediate regular file to `<directory>/<hash>` and deletes a file whose hash is already there, so it can run again after new inputs arrive; it does not recurse. It throws `std::runtime_error` when the path is not a directory or when different content already uses the name.
- `fuzzkit::replay_driver(callback, paths, out)` checks that every path exists first; a missing path writes `path not found: <path>` to `std::cerr` and returns 2. For each existing path it runs regular files directly and, for a directory, recursively runs regular files. It ignores the callback return value, writes `ran N inputs\n` to `out`, and returns 0.
- `fuzzkit::make_parser_harness`, `fuzzkit::make_round_trip_harness`, and `fuzzkit::make_comparison_harness` return callbacks accepted by `replay_driver`. The round-trip harness decodes the input and aborts with `round trip mismatch` if encoding and decoding that value again changes it; the comparison harness aborts with `the two versions differ` if the two results are not equal. Both call `fuzzkit::fail(message)`, which you can use in your own harness.
- Limits and options: there are no runtime options. The dictionary parser has no explicit size or depth cap; `hash_file` and `replay_driver` load complete files into memory; replay directory traversal is recursive with no depth cap; FNV-1a is not cryptographic and `deduplicate` compares hashes only.

## How to verify

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The Catch2 tests under `tests/` are listed in `docs/TESTING.md`.

## Fuzzing with libFuzzer

Define `LLVMFuzzerTestOneInput` in your own source file. The library sources do not define a CMake libFuzzer option; compile the harness with Clang and `-fsanitize=fuzzer`, and compile the code under test with `-fsanitize=fuzzer-no-link` so libFuzzer gets coverage. Without that flag, `fuzzkit::replay_driver` runs saved files and directories with any compiler. `tests/build_config_test.cpp` invokes `cmake/fuzzkit.cmake` with `FUZZKIT_LIBFUZZER=ON` and expects GNU to stop with `libFuzzer needs Clang` and Clang to be accepted; `tests/planted_defect_test.cpp` runs a planted-defect harness through the replay program. A real libFuzzer campaign was not run.

## Why not libFuzzer

libFuzzer is a fuzzing engine and requires Clang. This kit supplies the reusable harness, dictionary, corpus, and replay pieces and builds with any compiler; it does not replace libFuzzer and is intended to complement it.

## License

MIT
