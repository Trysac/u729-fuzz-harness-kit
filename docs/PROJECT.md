# Project

## Objective

Provide reusable C++20 building blocks for fuzzing C++ libraries: a typed bounded input reader, dictionary encoding/parsing, seed corpus hashing and deduplication, a replay driver for saved inputs, and parser/round-trip/comparison harness templates.

## Scope

- `fuzzkit::Reader` bounded little-endian reads, `read_bytes`, `read_string`, `pick`, `remaining`, and `exhausted`.
- `fuzzkit::round_trip` consistency checks with a failure handler.
- Dictionary token encoding and line parsing with `DictionaryError`.
- Corpus hashing and directory deduplication.
- Replay driver over files and directories without libFuzzer.
- Three harness templates: parser, round trip, and comparison of two versions.

## Out of scope

- A fuzzing engine, crash minimization, and hosted fuzzing services.
- Defining the `FUZZKIT_LIBFUZZER=ON` CMake option in the library build; the repository's build files are outside the library sources, and the README documents the manual Clang/`-fsanitize=fuzzer` step.
- Network access or remote services in the tests and library.
