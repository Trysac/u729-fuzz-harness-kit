/// @file
/// @brief Pre-built harness templates for common fuzzing patterns.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "fuzzkit/replay.hpp"
#include "fuzzkit/round_trip.hpp"

namespace fuzzkit {

/// @brief Reports a defect the way a fuzzer sees it: writes the message to stderr and aborts the process.
/// @param message What went wrong.
[[noreturn]] inline void fail(std::string_view message) {
  const std::string line = std::string(message) + '\n';
  (void)std::fputs(line.c_str(), stderr);
  std::abort();
}

/// @brief Creates a parser harness from a callable that parses bytes.
/// @tparam Parser Callable accepting std::span<const std::byte>.
/// @param parser Function to invoke on each input.
/// @return A FuzzCallback suitable for replay_driver or libFuzzer.
template <typename Parser>
[[nodiscard]] FuzzCallback make_parser_harness(Parser parser) {
  return [parser = std::move(parser)](const std::uint8_t* data, std::size_t size) -> int {
    const std::span<const std::byte> bytes = std::as_bytes(std::span<const std::uint8_t>(data, size));
    parser(bytes);
    return 0;
  };
}

/// @brief Creates a round-trip harness: decodes the input, then checks that encoding and decoding the value again
///        gives an equal value. A difference aborts the process with `round trip mismatch`.
/// @tparam Decode Callable accepting std::span<const std::byte> and returning a value.
/// @tparam Encode Callable accepting that value and returning bytes.
/// @param decode Decodes bytes into a value.
/// @param encode Encodes a value back to bytes.
/// @return A FuzzCallback.
template <typename Decode, typename Encode>
[[nodiscard]] FuzzCallback make_round_trip_harness(Decode decode, Encode encode) {
  return [decode = std::move(decode), encode = std::move(encode)](const std::uint8_t* data, std::size_t size) -> int {
    const std::span<const std::byte> bytes = std::as_bytes(std::span<const std::uint8_t>(data, size));
    const auto value = decode(bytes);
    round_trip(value, encode, decode, fail);
    return 0;
  };
}

/// @brief Creates a comparison harness that runs two versions on the same input. Different results abort the process
///        with `the two versions differ`.
/// @tparam OldFunc Callable accepting std::span<const std::byte> and returning a value comparable with ==.
/// @tparam NewFunc Same signature as OldFunc.
/// @param old_func Original implementation.
/// @param new_func New implementation.
/// @return A FuzzCallback.
template <typename OldFunc, typename NewFunc>
[[nodiscard]] FuzzCallback make_comparison_harness(OldFunc old_func, NewFunc new_func) {
  return [old_func = std::move(old_func), new_func = std::move(new_func)](const std::uint8_t* data,
                                                                          std::size_t size) -> int {
    const std::span<const std::byte> bytes = std::as_bytes(std::span<const std::uint8_t>(data, size));
    const auto old_result = old_func(bytes);
    const auto new_result = new_func(bytes);
    if (!(old_result == new_result)) {
      fail("the two versions differ");
    }
    return 0;
  };
}

}  // namespace fuzzkit
