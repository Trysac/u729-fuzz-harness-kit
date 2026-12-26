/// @file
/// @brief Round-trip verification helper.
#pragma once

#include <string_view>
#include <utility>

namespace fuzzkit {

/// @brief Checks that decoding an encoded value yields the original value.
/// @tparam T Type of the value.
/// @tparam Encode Callable accepting const T& and returning bytes (e.g. std::vector<std::byte>).
/// @tparam Decode Callable accepting the encoded bytes and returning T.
/// @tparam FailureHandler Callable accepting a std::string_view error message.
/// @param value The original value.
/// @param encode Encodes @p value to bytes.
/// @param decode Decodes bytes back to T.
/// @param on_failure Invoked with "round trip mismatch" if the decoded value differs.
template <typename T, typename Encode, typename Decode, typename FailureHandler>
void round_trip(const T& value, Encode&& encode, Decode&& decode, FailureHandler&& on_failure) {
  const auto encoded = std::forward<Encode>(encode)(value);
  const T decoded = std::forward<Decode>(decode)(encoded);
  if (decoded != value) {
    std::forward<FailureHandler>(on_failure)("round trip mismatch");
  }
}

}  // namespace fuzzkit
