#include "fuzzkit/dictionary.hpp"

#include <cstddef>
#include <istream>
#include <string>
#include <string_view>
#include <vector>

namespace fuzzkit {

DictionaryError::DictionaryError(std::size_t line, const std::string& message)
    : std::invalid_argument(message), line_(line) {}

std::size_t DictionaryError::line_number() const noexcept { return line_; }

namespace {

char hex_digit(unsigned int nibble) {
  return nibble < 10U ? static_cast<char>('0' + nibble) : static_cast<char>('A' + nibble - 10U);
}

int hex_value(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

[[nodiscard]] bool is_printable_ascii(char ch) {
  const auto value = static_cast<unsigned char>(ch);
  return value >= 32 && value <= 126;
}

[[nodiscard]] std::string_view trim_right(std::string_view line) {
  const auto last = line.find_last_not_of(" \t\r");
  return last == std::string_view::npos ? std::string_view{} : line.substr(0, last + 1);
}

/// Returns the quoted part of a line, without the optional `name=` that libFuzzer accepts and ignores.
[[nodiscard]] std::string_view quoted_part(std::string_view line, std::size_t line_number) {
  const auto quote = line.find('"');
  if (quote == std::string_view::npos) {
    throw DictionaryError(line_number, "missing quotes");
  }
  if (quote > 0 && line.at(quote - 1) != '=') {
    throw DictionaryError(line_number, "unexpected text before the quote");
  }
  return line.substr(quote);
}

}  // namespace

std::string encode_token(std::string_view token) {
  std::string out = "\"";
  for (const char raw : token) {
    if (raw == '"' || raw == '\\') {
      out += '\\';
      out += raw;
    } else if (is_printable_ascii(raw)) {
      out += raw;
    } else {
      const auto value = static_cast<unsigned int>(static_cast<unsigned char>(raw));
      out += "\\x";
      out += hex_digit(value >> 4U);
      out += hex_digit(value & 0xFU);
    }
  }
  out += '"';
  return out;
}

std::vector<std::byte> decode_line(std::string_view line, std::size_t line_number) {
  const std::string_view trimmed = trim_right(line);
  if (trimmed.empty()) {
    throw DictionaryError(line_number, "empty line");
  }
  const std::string_view quoted = quoted_part(trimmed, line_number);
  if (quoted.size() < 2 || quoted.back() != '"') {
    throw DictionaryError(line_number, "missing closing quote");
  }

  const std::string_view body = quoted.substr(1, quoted.size() - 2);
  std::vector<std::byte> bytes;
  std::size_t pos = 0;
  while (pos < body.size()) {
    const char c = body.at(pos++);
    if (c == '"') {
      throw DictionaryError(line_number, "quote inside the token is not escaped");
    }
    if (c != '\\') {
      bytes.push_back(static_cast<std::byte>(c));
      continue;
    }
    if (pos == body.size()) {
      throw DictionaryError(line_number, "dangling backslash");
    }
    const char escaped = body.at(pos++);
    if (escaped == '"' || escaped == '\\') {
      bytes.push_back(static_cast<std::byte>(escaped));
      continue;
    }
    if (escaped != 'x') {
      throw DictionaryError(line_number, "unknown escape");
    }
    if (body.size() - pos < 2) {
      throw DictionaryError(line_number, "incomplete hex escape");
    }
    const int high = hex_value(body.at(pos));
    const int low = hex_value(body.at(pos + 1));
    if (high < 0 || low < 0) {
      throw DictionaryError(line_number, "invalid hex escape");
    }
    bytes.push_back(static_cast<std::byte>((static_cast<unsigned int>(high) << 4U) | static_cast<unsigned int>(low)));
    pos += 2;
  }
  return bytes;
}

std::vector<std::vector<std::byte>> parse_dictionary(std::istream& input) {
  std::vector<std::vector<std::byte>> result;
  std::string line;
  std::size_t line_number = 0;
  while (std::getline(input, line)) {
    const auto first = line.find_first_not_of(" \t\r");
    if (first != std::string::npos && line.at(first) != '#') {
      result.push_back(decode_line(line, line_number));
    }
    ++line_number;
  }
  return result;
}

}  // namespace fuzzkit
