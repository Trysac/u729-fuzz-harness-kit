# Architecture

`fuzz-harness-kit` is a C++20 library with public headers under `fuzzkit/` and implementations under `src/fuzzkit/`.

- `fuzzkit::Reader` (`reader.hpp`/`reader.cpp`) provides bounded reads from a `std::span<const std::byte>` or `std::string_view`. Non-template methods such as `read_bytes`, `read_string`, `remaining`, and `exhausted` are implemented in `src/fuzzkit/reader.cpp`; `read<T>()` and `pick` are used through the public header.
- Dictionary handling (`dictionary.hpp`/`dictionary.cpp`) provides `encode_token`, `decode_line`, `parse_dictionary`, and `DictionaryError`. `DictionaryError` derives from `std::invalid_argument` and stores a line number.
- Corpus handling (`corpus.hpp`/`corpus.cpp`) provides FNV-1a 64-bit hashing (`hash_bytes`, `hash_file`) and directory deduplication (`deduplicate`).
- Replay (`replay.hpp`/`replay.cpp`) provides `replay_driver`, which is independent of any fuzzer engine and calls a `FuzzCallback` over files or directories.
- Harness templates (`templates.hpp`) provide `make_parser_harness`, `make_round_trip_harness`, and `make_comparison_harness`; they return callbacks accepted by `replay_driver`. A round-trip or comparison difference aborts the process, which is how a fuzzer detects a defect.
- `cmake/fuzzkit.cmake` is exercised by `tests/build_config_test.cpp`: `FUZZKIT_LIBFUZZER=ON` stops with `libFuzzer needs Clang` for a non-Clang compiler and contains `-fsanitize=fuzzer` for Clang. The library sources themselves do not include build files.

The parser and corpus routines validate the cases listed in the README; they do not impose explicit size or recursion-depth limits. Corpus deduplication uses immediate directory entries and compares FNV-1a hashes, not full file contents after hashing.
