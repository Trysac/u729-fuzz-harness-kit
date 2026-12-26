/// @file
/// @brief LibFuzzer dictionary writer and reader.
#pragma once

#include <cstddef>
#include <istream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fuzzkit {

/// @brief Thrown when a dictionary line is invalid.
class DictionaryError : public std::invalid_argument {
 public:
  /// @brief Constructs an error with a line number and message.
  /// @param line Zero-based line number.
  /// @param message Description of the problem.
  DictionaryError(std::size_t line, const std::string& message);

  /// @brief The line number that caused the error.
  /// @return Zero-based line number.
  [[nodiscard]] std::size_t line_number() const noexcept;

 private:
  std::size_t line_;
};

/// @brief Escapes a token into a dictionary line.
/// @param token Arbitrary bytes.
/// @return A double-quoted string, as libFuzzer requires: printable ASCII as it is, a quote or backslash after a
///         backslash, and every other byte as backslash-x followed by two hexadecimal digits.
[[nodiscard]] std::string encode_token(std::string_view token);

/// @brief Parses one dictionary line: a quoted token, after an optional `name=` that is ignored.
/// @param line The raw line (without trailing newline).
/// @param line_number Zero-based line number for error reporting.
/// @return The token bytes.
/// @throws DictionaryError on invalid syntax.
[[nodiscard]] std::vector<std::byte> decode_line(std::string_view line, std::size_t line_number);

/// @brief Reads all lines from an input stream and returns their tokens; blank lines and `#` comments are skipped.
/// @param input Stream containing dictionary lines.
/// @return Vector of tokens.
/// @throws DictionaryError on the first invalid line.
[[nodiscard]] std::vector<std::vector<std::byte>> parse_dictionary(std::istream& input);

}  // namespace fuzzkit
