// A harness with a planted defect: the "new" parser drops the last byte of any input that starts with "BUG".
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "fuzzkit/templates.hpp"

namespace {

std::string old_parser(std::span<const std::byte> input) {
  std::string text;
  for (const std::byte byte : input) {
    text += static_cast<char>(std::to_integer<unsigned char>(byte));
  }
  return text;
}

std::string new_parser(std::span<const std::byte> input) {
  std::string text = old_parser(input);
  if (text.starts_with("BUG")) {
    text.pop_back();
  }
  return text;
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  static const auto harness = fuzzkit::make_comparison_harness(old_parser, new_parser);
  return harness(data, size);
}
