# Testing

Tests use Catch2 and live in `tests/`.

- `tests/reader_test.cpp`: little-endian `read<std::uint16_t>()` from `01 02 03 04`; short reads return 0, set `exhausted()`, and leave `remaining()` unchanged; `read_bytes` and `read_string` bounds; `pick` on empty throws `std::invalid_argument("cannot pick from an empty container")`; `pick` selection; a generated-size property test that reads repeatedly and checks remaining bytes never increase.
- `tests/round_trip_test.cpp`: `round_trip` calls the failure handler with `round trip mismatch` on a corrupt decode and does not call it on success.
- `tests/dictionary_test.cpp`: `encode_token` for quoted strings and byte 0x01; `decode_line` for quoted tokens, names, trailing whitespace, and malformed lines; `DictionaryError` line numbers; every byte value written and read back; `parse_dictionary` with comments and blank lines.
- `tests/corpus_test.cpp`: `deduplicate` removes equal-content files and names the survivor by hash; two runs produce the same names; a later duplicate keeps the content; a taken name is not overwritten; `hash_bytes` is deterministic and 16 characters.
- `tests/replay_test.cpp`: `replay_driver` runs `LLVMFuzzerTestOneInput` and a lambda over a directory, prints `ran 3 inputs\n`, and returns 0; a missing path returns 2; separate-process checks run the replay command on a folder and exit 0, and on a missing path and exit 2.
- `tests/templates_test.cpp`: parser, round-trip, and comparison harness templates run through `replay_driver` over seed directories and return 0.
- `tests/build_config_test.cpp`: runs `cmake/fuzzkit.cmake` with `FUZZKIT_LIBFUZZER=ON`; GNU stops with `libFuzzer needs Clang`, Clang is accepted, and the module contains `-fsanitize=fuzzer`.
- `tests/planted_defect_test.cpp`: runs the planted-defect harness `tests/fixtures/planted_defect.cpp` in a separate process; the crash input exits non-zero with `the two versions differ` and the good input exits 0.
- `tests/process.hpp`: helper that runs a program in a separate process and returns its exit status and combined output through a temporary log file.

The tests use temporary directories and in-memory buffers; no network or remote service is used. No real libFuzzer campaign is run.
